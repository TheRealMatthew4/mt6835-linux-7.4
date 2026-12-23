// SPDX-License-Identifier: GPL-2.0
/*
 * MediaTek MT6377 SPMI PMIC core
 *
 * The MT6377 is the main PMIC of MT6835 based devices. Its registers are
 * eight bits wide at 16-bit addresses on the SPMI bus. This core sets up
 * the register map, checks the chip ID and populates the function blocks
 * described as child nodes, which find the register map through their
 * parent device.
 */

#include <linux/debugfs.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/interrupt.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/regmap.h>
#include <linux/seq_file.h>
#include <linux/spmi.h>

#define MT6377_HWCID_L		0x08
#define MT6377_HWCID_H		0x09
#define MT6377_SWCID_L		0x0a
#define MT6377_SWCID_H		0x0b

#define MT6377_CHIP_ID		0x77

#define MT6377_RCS_INT_DONE		0x41b

/*
 * Interrupt groups, in the PMIC's own order. Each has num_regs enable
 * registers 3 apart (the register and its set/clear aliases) and as many
 * write-1-to-clear status registers 1 apart. The interrupt numbers follow
 * the PMIC's numbering: eight per register, counting the registers of all
 * groups in this order, so PSC starts at 56, SCK at 96 and AUD at 128.
 *
 * Register 0x55 summarises which group has a pending interrupt, but
 * regmap-irq can only use such a summary when every summary bit covers a
 * single status register, which is not the case here (BUCK, LDO, MISC, HK
 * and BM span several), so all status registers are read instead.
 */
static const struct {
	u16 con0;
	u16 status0;
	u8 num_regs;
} mt6377_irq_groups[] = {
	{ 0x1411, 0x1419, 2 },	/* BUCK */
	{ 0x1b11, 0x1b2f, 5 },	/* LDO */
	{ 0x090f, 0x0915, 1 },	/* PSC */
	{ 0x003e, 0x004a, 2 },	/* MISC */
	{ 0x0f92, 0x0f9e, 2 },	/* HK */
	{ 0x0528, 0x0534, 1 },	/* SCK */
	{ 0x0c24, 0x0c36, 3 },	/* BM */
	{ 0x231d, 0x2323, 1 },	/* AUD */
};

/* The num_regs of all groups added up */
#define MT6377_NUM_IRQ_REGS	17

/*
 * Placeholder bases handed to regmap-irq; mt6377_get_irq_reg() turns them
 * and a register index into the real enable or status register.
 */
#define MT6377_IRQ_STATUS_BASE	1
#define MT6377_IRQ_UNMASK_BASE	2

#define MT6377_IRQ(n)	[n] = { .reg_offset = (n) / 8, .mask = BIT((n) % 8) }

static const struct regmap_irq mt6377_irqs[] = {
	/* PSC */
	MT6377_IRQ(56),		/* PWRKEY */
	MT6377_IRQ(57),		/* HOMEKEY */
	MT6377_IRQ(58),		/* PWRKEY_R */
	MT6377_IRQ(59),		/* HOMEKEY_R */
	MT6377_IRQ(60),		/* LBAT */
	MT6377_IRQ(61),		/* CHRDET */
	MT6377_IRQ(62),		/* CHRDET_EDGE */
	MT6377_IRQ(63),		/* VCDT_HV_DET */
	/* SCK */
	MT6377_IRQ(96),		/* RTC */
	/* AUD */
	MT6377_IRQ(128),	/* AUDIO */
	MT6377_IRQ(129),	/* ACCDET */
	MT6377_IRQ(130),	/* ACCDET_EINT0 */
	MT6377_IRQ(131),	/* ACCDET_EINT1 */
};

static unsigned int mt6377_get_irq_reg(struct regmap_irq_chip_data *data,
				       unsigned int base, int index)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(mt6377_irq_groups); i++) {
		if (index < mt6377_irq_groups[i].num_regs)
			break;
		index -= mt6377_irq_groups[i].num_regs;
	}
	if (WARN_ON(i == ARRAY_SIZE(mt6377_irq_groups)))
		return 0;

	if (base == MT6377_IRQ_UNMASK_BASE)
		return mt6377_irq_groups[i].con0 + 3 * index;
	return mt6377_irq_groups[i].status0 + index;
}

/* Tell the PMIC that its interrupt request has been serviced. */
static int mt6377_irq_done(void *data)
{
	return regmap_write(data, MT6377_RCS_INT_DONE, 1);
}

static const struct regmap_irq_chip mt6377_irq_chip_template = {
	.name = "mt6377",
	.irqs = mt6377_irqs,
	.num_irqs = ARRAY_SIZE(mt6377_irqs),
	.num_regs = MT6377_NUM_IRQ_REGS,
	.status_base = MT6377_IRQ_STATUS_BASE,
	.ack_base = MT6377_IRQ_STATUS_BASE,
	.unmask_base = MT6377_IRQ_UNMASK_BASE,
	.get_irq_reg = mt6377_get_irq_reg,
	.init_ack_masked = true,
	.handle_post_irq = mt6377_irq_done,
};

static int mt6377_irq_init(struct device *dev, struct regmap *regmap)
{
	struct regmap_irq_chip_data *irq_data;
	struct regmap_irq_chip *chip;
	unsigned int i, j;
	int irq, ret;

	if (!of_property_present(dev->of_node, "interrupts"))
		return 0;

	irq = of_irq_get(dev->of_node, 0);
	if (irq < 0)
		return dev_err_probe(dev, irq, "cannot get the interrupt\n");

	/*
	 * Start from a quiet PMIC: whatever the bootloader enabled is
	 * disabled and every pending status cleared, or a source nothing
	 * handles would keep requesting service.
	 */
	for (i = 0; i < ARRAY_SIZE(mt6377_irq_groups); i++) {
		for (j = 0; j < mt6377_irq_groups[i].num_regs; j++) {
			ret = regmap_write(regmap, mt6377_irq_groups[i].con0 + 3 * j, 0);
			if (!ret)
				ret = regmap_write(regmap,
						   mt6377_irq_groups[i].status0 + j, 0xff);
			if (ret)
				return ret;
		}
	}
	ret = mt6377_irq_done(regmap);
	if (ret)
		return ret;

	chip = devm_kmemdup(dev, &mt6377_irq_chip_template, sizeof(*chip), GFP_KERNEL);
	if (!chip)
		return -ENOMEM;
	chip->irq_drv_data = regmap;

	return devm_regmap_add_irq_chip_fwnode(dev, dev_fwnode(dev), regmap, irq,
					       IRQF_ONESHOT, 0, chip, &irq_data);
}

static const struct regmap_config mt6377_regmap_config = {
	.reg_bits = 16,
	.val_bits = 8,
	.max_register = 0xffff,
	.fast_io = true,
};

/*
 * HACK (bring-up only): /sys/kernel/debug/mt6377/{addr,value} reads one
 * PMIC register at a time (write the address to addr, read value), without
 * regmap debugfs's full-map dump, which would also read the
 * read-to-clear interrupt status registers.
 */
static u32 mt6377_peek_addr;

static int mt6377_peek_get(void *data, u64 *val)
{
	unsigned int v;
	int ret;

	ret = regmap_read(data, mt6377_peek_addr & 0xffff, &v);
	if (ret)
		return ret;
	*val = v;
	return 0;
}
DEFINE_DEBUGFS_ATTRIBUTE(mt6377_peek_fops, mt6377_peek_get, NULL, "0x%02llx\n");

/*
 * HACK (bring-up only): /sys/kernel/debug/mt6377/gauge prints the raw fuel
 * gauge charge counter and current. The gauge has to latch them before they
 * can be read; the sequence is the vendor gauge driver's.
 */
#define MT6377_FGADC_CON2		0xd09
#define MT6377_FGADC_LATCHED		BIT(7)
#define MT6377_FGADC_CON3		0xd0a
#define MT6377_FGADC_READ_PRE		BIT(0)
#define MT6377_FGADC_SW_CLEAR		BIT(3)
#define MT6377_FGADC_CAR_CON0		0xd12
#define MT6377_FGADC_CAR_CON1		0xd14
#define MT6377_FGADC_CUR_CON0		0xd89

static int mt6377_gauge_show(struct seq_file *m, void *unused)
{
	struct regmap *regmap = m->private;
	__le16 lo = 0, hi = 0, cur = 0;
	unsigned int v;
	int ret, err;

	ret = regmap_update_bits(regmap, MT6377_FGADC_CON3,
				 MT6377_FGADC_READ_PRE, MT6377_FGADC_READ_PRE);
	if (ret)
		return ret;
	ret = regmap_read_poll_timeout(regmap, MT6377_FGADC_CON2, v,
				       v & MT6377_FGADC_LATCHED, 100, 100000);
	if (!ret)
		ret = regmap_bulk_read(regmap, MT6377_FGADC_CAR_CON0, &lo, 2);
	if (!ret)
		ret = regmap_bulk_read(regmap, MT6377_FGADC_CAR_CON1, &hi, 2);
	if (!ret)
		ret = regmap_bulk_read(regmap, MT6377_FGADC_CUR_CON0, &cur, 2);

	/* Always release the latch, or the counter reads stay frozen. */
	err = regmap_update_bits(regmap, MT6377_FGADC_CON3,
				 MT6377_FGADC_SW_CLEAR | MT6377_FGADC_READ_PRE,
				 MT6377_FGADC_SW_CLEAR);
	if (!err)
		err = regmap_read_poll_timeout(regmap, MT6377_FGADC_CON2, v,
					       !(v & MT6377_FGADC_LATCHED), 100, 100000);
	regmap_update_bits(regmap, MT6377_FGADC_CON3, MT6377_FGADC_SW_CLEAR, 0);
	if (ret || err)
		return ret ?: err;

	seq_printf(m, "%d %d\n",
		   (s32)((u32)le16_to_cpu(hi) << 16 | le16_to_cpu(lo)),
		   (s16)le16_to_cpu(cur));
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(mt6377_gauge);

static void mt6377_peek_init(struct regmap *regmap)
{
	struct dentry *dir = debugfs_create_dir("mt6377", NULL);

	debugfs_create_x32("addr", 0600, dir, &mt6377_peek_addr);
	debugfs_create_file_unsafe("value", 0400, dir, regmap, &mt6377_peek_fops);
	debugfs_create_file("gauge", 0400, dir, regmap, &mt6377_gauge_fops);
}

static int mt6377_probe(struct spmi_device *sdev)
{
	struct device *dev = &sdev->dev;
	unsigned int hw_l, hw_h, sw_l, sw_h;
	struct regmap *regmap;
	int ret;

	regmap = devm_regmap_init_spmi_ext(sdev, &mt6377_regmap_config);
	if (IS_ERR(regmap))
		return dev_err_probe(dev, PTR_ERR(regmap), "cannot create regmap\n");

	ret = regmap_read(regmap, MT6377_HWCID_L, &hw_l);
	if (!ret)
		ret = regmap_read(regmap, MT6377_HWCID_H, &hw_h);
	if (!ret)
		ret = regmap_read(regmap, MT6377_SWCID_L, &sw_l);
	if (!ret)
		ret = regmap_read(regmap, MT6377_SWCID_H, &sw_h);
	if (ret)
		return dev_err_probe(dev, ret, "cannot read the chip ID\n");

	if (sw_h != MT6377_CHIP_ID)
		return dev_err_probe(dev, -ENODEV, "unexpected chip ID 0x%02x%02x\n",
				     sw_h, sw_l);
	dev_info(dev, "MT6377 HWCID 0x%02x%02x, SWCID 0x%02x%02x\n", hw_h, hw_l, sw_h, sw_l);

	ret = mt6377_irq_init(dev, regmap);
	if (ret)
		return ret;

	mt6377_peek_init(regmap);

	return devm_of_platform_populate(dev);
}

static const struct of_device_id mt6377_of_match[] = {
	{ .compatible = "mediatek,mt6377" },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6377_of_match);

static struct spmi_driver mt6377_driver = {
	.probe = mt6377_probe,
	.driver = {
		.name = "mt6377",
		.of_match_table = mt6377_of_match,
	},
};
module_spmi_driver(mt6377_driver);

MODULE_DESCRIPTION("MediaTek MT6377 SPMI PMIC core");
MODULE_LICENSE("GPL");
