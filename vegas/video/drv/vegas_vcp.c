// SPDX-License-Identifier: GPL-2.0
/*
 * MT6835 video coprocessor (VCP): load nothing (LK already did), start it, talk to it.
 * Start sequence and mailbox layout follow Motorola/MediaTek's GPL driver
 * (drivers/misc/mediatek/vcp), Copyright (c) MediaTek Inc.
 * Copyright (c) 2026 TheRealMatthew4
 */
#include <linux/arm-smccc.h>
#include <linux/clk.h>
#include <linux/completion.h>
#include <linux/dma-mapping.h>
#include <linux/debugfs.h>
#include <linux/uaccess.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/bitmap.h>
#include <linux/iommu.h>
#include <linux/mutex.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/vmalloc.h>
#include <linux/soc/mediatek/mtk-mbox.h>
#include <linux/soc/mediatek/mtk_tinysys_ipi.h>

#define SIP(n) ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL, ARM_SMCCC_SMC_64, ARM_SMCCC_OWNER_SIP, n)
#define SIP_VCP		SIP(0x52C)
#define SIP_DAPC_MMUP	SIP(0x52E)
#define VCP_OP_RESET_SET	2
#define VCP_OP_RESET_RELEASE	3

/* Firmware as LK left it, and the address it expects it at */
#define FW_IOVA		0x106c00000ULL
#define FW_PHYS		0xbeb00000ULL
#define FW_SIZE		0x800000
/* Shared memory: at the start of a protected window listed in Motorola's mtk_iommu.c */
#define SHM_IOVA	0x1e0000000ULL
#define SHM_SIZE	0x400000

#define CFG_VCP_TO_SPM	0x94
#define CORE_WDT_IRQ	0x30
#define CORE_GPR1	0x44
#define CORE_GPR2	0x48

#define IPI_IN_READY_0	5
#define IPI_COUNT	26
#define MBOX_COUNT	5

static const struct { u32 id, mbox, size; } send_tbl[] = {
	{0, 0, 18}, {2, 1, 2}, {3, 1, 1}, {12, 2, 18}, {14, 2, 4},
	{16, 3, 2}, {17, 3, 1}, {18, 3, 6}, {19, 3, 2}, {24, 4, 4},
};
static const struct { u32 id, mbox, size, opt; } recv_tbl[] = {
	{1, 0, 18, 0}, {2, 1, 1, 1}, {4, 1, 10, 0}, {5, 1, 1, 0}, {6, 1, 2, 0},
	{13, 2, 18, 0}, {15, 2, 4, 0}, {16, 3, 1, 1}, {20, 3, 10, 0}, {21, 3, 6, 0},
	{22, 3, 1, 0}, {23, 3, 2, 0}, {25, 4, 4, 0},
};

static struct mtk_mbox_info minfo[MBOX_COUNT];
static struct mtk_mbox_pin_send pins_send[ARRAY_SIZE(send_tbl)];
static struct mtk_mbox_pin_recv pins_recv[ARRAY_SIZE(recv_tbl)];
static void __iomem *sram, *cfg, *core0;
static void *shm;
static struct debugfs_blob_wrapper shm_blob;
static DECLARE_COMPLETION(ready);
static bool vcp_up;	/* the completion is consumed by probe, so keep a flag too */
static u32 ready_msg[2];
/* room for the largest message on any receive channel until its user registers */
static u32 other_msg[ARRAY_SIZE(recv_tbl)][18];

static int vegas_vcp_post_irq(void *unused)
{
	writel(1, cfg + CFG_VCP_TO_SPM);	/* clear the VCP's wake-the-power-manager bit */
	return 0;
}

static struct mtk_mbox_device mboxdev = {
	.name = "vcp_mboxdev",
	.info_table = minfo,
	.pin_send_table = pins_send,
	.pin_recv_table = pins_recv,
	.count = MBOX_COUNT,
	.send_count = ARRAY_SIZE(send_tbl),
	.recv_count = ARRAY_SIZE(recv_tbl),
	.post_cb = vegas_vcp_post_irq,
};

struct mtk_ipi_device vcp_ipidev = {
	.name = "vcp_ipidev",
	.mbdev = &mboxdev,
};
EXPORT_SYMBOL_GPL(vcp_ipidev);

/* Message slots: send pins then receive pins of one mailbox, 64-bit aligned */
static void setup_pins(unsigned int mbox)
{
	unsigned int i, slot = 0, idx = 0;

	for (i = 0; i < ARRAY_SIZE(send_tbl); i++) {
		if (send_tbl[i].mbox != mbox)
			continue;
		pins_send[i].offset = slot;
		pins_send[i].pin_index = idx;
		idx += DIV_ROUND_UP(send_tbl[i].size, 2);
		slot = idx * 2;
	}
	for (i = 0; i < ARRAY_SIZE(recv_tbl); i++) {
		if (recv_tbl[i].mbox != mbox)
			continue;
		pins_recv[i].offset = slot;
		pins_recv[i].pin_index = idx;
		idx += DIV_ROUND_UP(recv_tbl[i].size, 2);
		slot = idx * 2;
	}
}

static struct device *vcp_dev;

/*
 * The vendor codec driver asks for these. Power and clock stay on once the
 * processor runs, so features need no counting; buffers it must reach are
 * allocated against its own translation domain.
 */
int vcp_register_feature(int id)
{
	return READ_ONCE(vcp_up) ? 0 : -ENODEV;
}
EXPORT_SYMBOL_GPL(vcp_register_feature);

int vcp_deregister_feature(int id)
{
	return 0;
}
EXPORT_SYMBOL_GPL(vcp_deregister_feature);

struct device *vcp_get_io_device(int io_num)
{
	return vcp_dev;
}
EXPORT_SYMBOL_GPL(vcp_get_io_device);

/*
 * Slices of the shared memory, in the order and sizes of the vendor tree's
 * vcp-mem-tbl (ids from its vcp.h). "phys" is the address the processor sees.
 */
static const u32 mem_size[] = {
	0x78000,	/* VDEC */
	0x8000,		/* VENC */
	0x180000,	/* logger */
	0x1000, 0x1000,	/* VDEC, VENC properties */
	0x1000, 0x1000,	/* VDEC, VENC log settings */
	0x100000,	/* GCE */
};

static u32 mem_offset(unsigned int id)
{
	u32 off = 0;
	unsigned int i;

	for (i = 0; i < id; i++)
		off += mem_size[i];
	return off;
}

phys_addr_t vcp_get_reserve_mem_phys(int id)
{
	return (unsigned int)id < ARRAY_SIZE(mem_size) ? SHM_IOVA + mem_offset(id) : 0;
}
EXPORT_SYMBOL_GPL(vcp_get_reserve_mem_phys);

phys_addr_t vcp_get_reserve_mem_virt(int id)
{
	return (unsigned int)id < ARRAY_SIZE(mem_size) && shm ?
		(phys_addr_t)(unsigned long)shm + mem_offset(id) : 0;
}
EXPORT_SYMBOL_GPL(vcp_get_reserve_mem_virt);

phys_addr_t vcp_get_reserve_mem_size(int id)
{
	return (unsigned int)id < ARRAY_SIZE(mem_size) ? mem_size[id] : 0;
}
EXPORT_SYMBOL_GPL(vcp_get_reserve_mem_size);

/* The processor cannot be reset yet; a halt request only ends the sessions. */
static unsigned int generation = 1;

unsigned int get_vcp_generation(void)
{
	return generation;
}
EXPORT_SYMBOL_GPL(get_vcp_generation);

unsigned int is_vcp_ready(int id)
{
	return READ_ONCE(vcp_up);
}
EXPORT_SYMBOL_GPL(is_vcp_ready);

void trigger_vcp_halt(int id)
{
	pr_err("vegas_vcp: the codec driver asked for a reset; not supported\n");
	generation++;
}
EXPORT_SYMBOL_GPL(trigger_vcp_halt);

void vcp_A_register_notify(struct notifier_block *nb)
{
	/* reset events are never sent */
}
EXPORT_SYMBOL_GPL(vcp_A_register_notify);

/* layout of the vendor's struct vcp_feature_tb; only .enable is read */
struct { u32 feature, freq, enable, sys_id; } feature_table[32];
EXPORT_SYMBOL_GPL(feature_table);

static int ready_cb(unsigned int id, void *prdata, void *data, unsigned int len)
{
	pr_info("vegas_vcp: ready message %u, firmware size %#x\n", id, *(u32 *)data);
	WRITE_ONCE(vcp_up, true);
	complete(&ready);
	return 0;
}

static int other_cb(unsigned int id, void *prdata, void *data, unsigned int len)
{
	u32 *w = data;

	pr_info_ratelimited("vegas_vcp: message %u (%u bytes) %08x %08x %08x\n",
			    id, len, w[0], len > 4 ? w[1] : 0, len > 8 ? w[2] : 0);
	return 0;
}

static irqreturn_t wdt_irq(int irq, void *dev)
{
	disable_irq_nosync(irq);
	pr_err("vegas_vcp: firmware watchdog fired\n");
	return IRQ_HANDLED;
}

/*
 * The reserved block at the same address the processor uses (see the board
 * file). The processor is not cache coherent, so the CPU uses an uncached view.
 */
static phys_addr_t map_shm(struct device *dev)
{
	unsigned int i, n = SHM_SIZE >> PAGE_SHIFT;
	struct page *first = pfn_to_page(PHYS_PFN(SHM_IOVA)), **pages;
	dma_addr_t flush;

	pages = kmalloc_array(n, sizeof(*pages), GFP_KERNEL);
	if (!pages)
		return 0;
	/* clear it and push that out of the cache before the uncached view is used */
	memset(page_address(first), 0, SHM_SIZE);
	flush = dma_map_page(dev, first, 0, SHM_SIZE, DMA_BIDIRECTIONAL);
	if (dma_mapping_error(dev, flush))
		return 0;
	dma_unmap_page(dev, flush, SHM_SIZE, DMA_BIDIRECTIONAL);
	for (i = 0; i < n; i++)
		pages[i] = first + i;
	shm = vmap(pages, n, VM_MAP, pgprot_writecombine(PAGE_KERNEL));
	kfree(pages);
	return shm ? SHM_IOVA : 0;
}

/* the processor's memory as it is now, for its log; only readable while it runs */
static void __iomem *live_sram;

static ssize_t sram_read(struct file *f, char __user *ubuf, size_t len, loff_t *pos)
{
	static u8 copy[0x20000];

	if (*pos == 0)
		memcpy_fromio(copy, live_sram, sizeof(copy));
	return simple_read_from_buffer(ubuf, len, pos, copy, sizeof(copy));
}

static const struct file_operations sram_fops = {
	.owner = THIS_MODULE,
	.read = sram_read,
};

/*
 * Working memory for the firmware, in one
 * of the protected windows (0x1a0000000, 512 MB). The processor never reads it.
 */
#define BUF_IOVA	0x1a0000000ULL
#define BUF_PAGES	(SZ_64M >> PAGE_SHIFT)
static DECLARE_BITMAP(buf_map, BUF_PAGES);
static DEFINE_MUTEX(buf_lock);
static struct device *buf_dev;

void *vegas_vcp_alloc(size_t size, dma_addr_t *iova)
{
	struct iommu_domain *dom;
	unsigned long n, at, i;
	dma_addr_t flush;
	void *va;

	size = PAGE_ALIGN(size);
	n = size >> PAGE_SHIFT;
	if (!buf_dev)
		return NULL;
	dom = iommu_get_domain_for_dev(buf_dev);
	va = vzalloc(size);	/* some requests exceed the largest contiguous block */
	if (!va)
		return NULL;

	mutex_lock(&buf_lock);
	at = bitmap_find_next_zero_area(buf_map, BUF_PAGES, 0, n, 0);
	if (at >= BUF_PAGES)
		goto unlock;
	for (i = 0; i < n; i++) {
		struct page *page = vmalloc_to_page(va + (i << PAGE_SHIFT));

		/* push the zeroes out of the processor cache */
		flush = dma_map_page(buf_dev, page, 0, PAGE_SIZE, DMA_BIDIRECTIONAL);
		if (dma_mapping_error(buf_dev, flush))
			goto unmap;
		dma_unmap_page(buf_dev, flush, PAGE_SIZE, DMA_BIDIRECTIONAL);
		if (iommu_map(dom, BUF_IOVA + ((at + i) << PAGE_SHIFT), page_to_phys(page),
			      PAGE_SIZE, IOMMU_READ | IOMMU_WRITE, GFP_KERNEL))
			goto unmap;
	}
	bitmap_set(buf_map, at, n);
	mutex_unlock(&buf_lock);
	*iova = BUF_IOVA + (at << PAGE_SHIFT);
	return va;
unmap:
	if (i)
		iommu_unmap(dom, BUF_IOVA + (at << PAGE_SHIFT), i << PAGE_SHIFT);
unlock:
	mutex_unlock(&buf_lock);
	vfree(va);
	return NULL;
}
EXPORT_SYMBOL_GPL(vegas_vcp_alloc);

void vegas_vcp_free(size_t size, void *va, dma_addr_t iova)
{
	size = PAGE_ALIGN(size);
	mutex_lock(&buf_lock);
	iommu_unmap(iommu_get_domain_for_dev(buf_dev), iova, size);
	bitmap_clear(buf_map, (iova - BUF_IOVA) >> PAGE_SHIFT, size >> PAGE_SHIFT);
	mutex_unlock(&buf_lock);
	vfree(va);
}
EXPORT_SYMBOL_GPL(vegas_vcp_free);

static int vcp_probe(struct platform_device *pdev)
{
	phys_addr_t shm_phys;
	struct device *dev = &pdev->dev;
	struct iommu_domain *dom = iommu_get_domain_for_dev(dev);
	struct arm_smccc_res res;
	struct clk *sel, *pll;
	unsigned int i;
	int ret, irq;

	if (!dom)
		return dev_err_probe(dev, -ENODEV, "no translation unit\n");
	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(34));
	if (ret)
		return ret;
	/*
	 * Buffers the firmware reads must sit where it has set up its view:
	 * below 0x1f0000000. Allocation is top-down from this limit.
	 */
	dev->bus_dma_limit = 0x1efffffffULL;
	sram = devm_ioremap(dev, 0x1ea00000, 0x20000);
	cfg = devm_ioremap(dev, 0x1ec24000, 0x1000);
	core0 = devm_ioremap(dev, 0x1ec30000, 0x1000);
	if (!sram || !cfg || !core0)
		return -ENOMEM;

	ret = iommu_map(dom, FW_IOVA, FW_PHYS, FW_SIZE, IOMMU_READ | IOMMU_WRITE, GFP_KERNEL);
	if (ret)
		return ret;
	shm_phys = map_shm(dev);
	if (!shm_phys)
		return -ENOMEM;
	ret = iommu_map(dom, SHM_IOVA, shm_phys, SHM_SIZE,
			IOMMU_READ | IOMMU_WRITE, GFP_KERNEL);
	if (ret)
		return ret;

	pm_runtime_enable(dev);
	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return ret;
	sel = devm_clk_get_enabled(dev, "sel");
	pll = devm_clk_get(dev, "pll");
	if (IS_ERR(sel) || IS_ERR(pll))
		return -ENODEV;
	ret = clk_set_parent(sel, pll);
	if (ret)
		return ret;

	for (i = 0; i < ARRAY_SIZE(send_tbl); i++) {
		pins_send[i].chan_id = send_tbl[i].id;
		pins_send[i].mbox = send_tbl[i].mbox;
		pins_send[i].msg_size = send_tbl[i].size;
	}
	for (i = 0; i < ARRAY_SIZE(recv_tbl); i++) {
		pins_recv[i].chan_id = recv_tbl[i].id;
		pins_recv[i].mbox = recv_tbl[i].mbox;
		pins_recv[i].msg_size = recv_tbl[i].size;
		pins_recv[i].recv_opt = recv_tbl[i].opt;
	}
	for (i = 0; i < MBOX_COUNT; i++) {
		minfo[i].id = i;
		minfo[i].is64d = true;
		minfo[i].mbdev = &mboxdev;
		setup_pins(i);
		/* the mailbox library maps registers and takes the interrupt */
		if (mtk_mbox_probe(pdev, &mboxdev, i))
			return dev_err_probe(dev, -ENODEV, "mailbox %u\n", i);
		minfo[i].is64d = true;
	}
	ret = mtk_ipi_device_register(&vcp_ipidev, pdev, &mboxdev, IPI_COUNT);
	if (ret)
		return dev_err_probe(dev, -EIO, "messaging %d\n", ret);
	ret = mtk_ipi_register(&vcp_ipidev, IPI_IN_READY_0, ready_cb, NULL, ready_msg);
	if (ret)
		return dev_err_probe(dev, -EIO, "ready handler %d\n", ret);
	/* every other channel: log what arrives, so no message goes unhandled */
	for (i = 0; i < ARRAY_SIZE(recv_tbl); i++)
		if (!recv_tbl[i].opt && recv_tbl[i].id != IPI_IN_READY_0 &&
		    /* 1 and 13: registered by the decoder and encoder drivers */
		    recv_tbl[i].id != 1 && recv_tbl[i].id != 13 &&
		    mtk_ipi_register(&vcp_ipidev, recv_tbl[i].id, other_cb, NULL, other_msg[i]))
			return dev_err_probe(dev, -EIO, "handler %u\n", recv_tbl[i].id);
	irq = platform_get_irq_byname(pdev, "wdt");
	if (irq > 0 && devm_request_irq(dev, irq, wdt_irq, 0, "vcp-wdt", dev))
		dev_warn(dev, "no watchdog interrupt\n");

	arm_smccc_smc(SIP_DAPC_MMUP, 1, 0, 0, 0, 0, 0, 0, &res);
	writel((u32)SHM_IOVA | upper_32_bits(SHM_IOVA), core0 + CORE_GPR1);
	writel(SHM_SIZE, core0 + CORE_GPR2);
	arm_smccc_smc(SIP_VCP, VCP_OP_RESET_RELEASE, 1, 0, 0, 0, 0, 0, &res);
	dev_info(dev, "released from reset (%ld)\n", (long)res.a0);

	vcp_dev = dev;
	buf_dev = dev;
	if (!wait_for_completion_timeout(&ready, msecs_to_jiffies(2000)))
		dev_err(dev, "no ready message\n");
	else
		dev_info(dev, "video processor is ready\n");

	live_sram = sram;
	debugfs_create_file("vegas_vcp_sram", 0400, NULL, NULL, &sram_fops);
	shm_blob.data = shm;
	shm_blob.size = SHM_SIZE;
	debugfs_create_blob("vegas_vcp_shm", 0400, NULL, &shm_blob);
	return 0;
}

static const struct of_device_id ids[] = { { .compatible = "vegas,vcp-try" }, {} };
MODULE_DEVICE_TABLE(of, ids);
/*
 * A power cut during system sleep loses state that only the boot loader can
 * set up, so ask for the processor's power domain to stay on.
 */
static int __maybe_unused vcp_suspend(struct device *dev)
{
	device_set_awake_path(dev);
	return 0;
}

static SIMPLE_DEV_PM_OPS(vcp_pm, vcp_suspend, NULL);

static struct platform_driver drv = {
	.probe = vcp_probe,
	.driver = { .name = "vegas-vcp", .of_match_table = ids, .suppress_bind_attrs = true,
		    .pm = &vcp_pm },
};
/* no exit: the firmware cannot be stopped and started again in one boot */
static int __init vcp_init(void) { return platform_driver_register(&drv); }
module_init(vcp_init);
MODULE_DESCRIPTION("MT6835 video coprocessor");
MODULE_LICENSE("GPL");
