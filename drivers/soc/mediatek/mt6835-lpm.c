// SPDX-License-Identifier: GPL-2.0
/*
 * MT6835 system-wide low power control (bring-up).
 *
 * TF-A drives the System Power Manager (SPM), but only once the kernel has
 * enabled it and names a PSCI state deeper than cluster-off. The SiP calls and
 * their arguments are those of the vendor's GPL mtk-lpm modules and of the
 * stock device tree (idle-states, mtk_lpm).
 *
 * Copyright (c) 2026 TheRealMatthew4
 */

#include <linux/arm-smccc.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/debugfs.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/irq.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/smp.h>
#include <linux/suspend.h>
#include <linux/soc/mediatek/mt6835-lpm.h>

/* The stock device tree's "s2idle" idle state: everything the SPM can stop */
#define LPM_PSCI_S2IDLE		0x010180ff

#define MTK_SIP_LPM		0xc2000507

#define LPM_ENABLE		0xda000005
/* Power control settings of the idle path, which s2idle goes through */
#define LPM_IDLE_PWR_CTRL	0xda010002
#define LPM_SPM_COUNT		0xda010003
#define LPM_SPM_WAKE		0xda010004
#define LPM_RESOURCE		0xda010011
#define LPM_CONSTRAINT		0xda010012
#define LPM_SPM_IRQ		0xda020005
#define LPM_S2IDLE		0xda030006

/* First and last of the modem's resource request masks (reg_md_*_req_mask_b) */
#define LPM_PWR_MD_FIRST	119
#define LPM_PWR_MD_LAST		125

#define LPM_ACT_SET		1
#define LPM_ACT_CLR		2
#define LPM_ACT_GET		4

/* PSCI state for suspend-to-idle; 0 leaves the device tree's deepest state. */
u32 mt6835_lpm_s2idle_state __read_mostly;
static bool lpm_enabled;

/* Resource request status, as the last CPU saw it on the way down, and the SPM's own record */
#define SPM_PHYS		0x1c001000
#define SPM_REQ_STA0		0x838
#define SPM_REQ_STA_NR		7
static const u16 lpm_after_offs[] = { 0x634, 0x804, 0x818, 0x960, 0x964, 0x968, 0x96c, 0x970, 0x974, 0x978 };
static void __iomem *lpm_spm;
static u32 lpm_req[SPM_REQ_STA_NR], lpm_after[ARRAY_SIZE(lpm_after_offs)];

static __always_inline unsigned long lpm_smc(u32 id, u32 act, unsigned long a, unsigned long b)
{
	struct arm_smccc_res res;

	arm_smccc_smc(MTK_SIP_LPM, id, act, a, b, 0, 0, 0, &res);
	return res.a0;
}

/*
 * The modem's request masks as TF-A left them, and a switch for them. A running
 * modem needs its 26 MHz, bus and DRAM requests honoured: write 1 to
 * /sys/module/mt6835_lpm/parameters/modem_requests before starting it.
 */
static unsigned long lpm_md_boot[LPM_PWR_MD_LAST - LPM_PWR_MD_FIRST + 1];
static bool lpm_md_requests;

static void lpm_md_apply(bool honour)
{
	int i;

	for (i = LPM_PWR_MD_FIRST; i <= LPM_PWR_MD_LAST; i++)
		lpm_smc(LPM_IDLE_PWR_CTRL, LPM_ACT_SET, i,
			honour ? lpm_md_boot[i - LPM_PWR_MD_FIRST] : 0);
	lpm_md_requests = honour;
}

static int lpm_md_set(const char *val, const struct kernel_param *kp)
{
	bool on;
	int ret = kstrtobool(val, &on);

	if (ret)
		return ret;
	if (!lpm_enabled)
		return -ENODEV;
	lpm_md_apply(on);
	return 0;
}

static const struct kernel_param_ops lpm_md_ops = {
	.set = lpm_md_set,
	.get = param_get_bool,
};
module_param_cb(modem_requests, &lpm_md_ops, &lpm_md_requests, 0644);

void noinstr mt6835_lpm_s2idle_enter(void)
{
	int i;

	for (i = 0; lpm_spm && i < SPM_REQ_STA_NR; i++)
		lpm_req[i] = __raw_readl(lpm_spm + SPM_REQ_STA0 + 4 * i);
	lpm_smc(LPM_S2IDLE, LPM_ACT_SET, raw_smp_processor_id(), 0);
}

void noinstr mt6835_lpm_s2idle_exit(void)
{
	int i;

	for (i = 0; lpm_spm && !raw_smp_processor_id() && i < ARRAY_SIZE(lpm_after); i++)
		lpm_after[i] = __raw_readl(lpm_spm + lpm_after_offs[i]);
	lpm_smc(LPM_S2IDLE, LPM_ACT_CLR, raw_smp_processor_id(), 0);
}

/*
 * The SPM keeps the 26 MHz bus and VCORE up while UNIVPLL runs. The EMI mux is
 * a critical clock fed by UNIVPLL, so park it on 26 MHz for the time asleep.
 */
static struct clk *lpm_emi, *lpm_emi_parent;

static int lpm_pm_notify(struct notifier_block *nb, unsigned long event, void *data)
{
	struct clk_hw *slow;
	int ret;

	if (!lpm_enabled || IS_ERR_OR_NULL(lpm_emi))
		return NOTIFY_DONE;

	switch (event) {
	case PM_SUSPEND_PREPARE:
		slow = clk_hw_get_parent_by_index(__clk_get_hw(lpm_emi), 0);
		if (!slow)
			break;
		lpm_emi_parent = clk_get_parent(lpm_emi);
		ret = clk_set_parent(lpm_emi, slow->clk);
		if (ret)
			pr_warn("mt6835-lpm: cannot park the EMI clock: %d\n", ret);
		break;
	case PM_POST_SUSPEND:
		if (lpm_emi_parent)
			clk_set_parent(lpm_emi, lpm_emi_parent);
		lpm_emi_parent = NULL;
		break;
	}
	return NOTIFY_DONE;
}

static struct notifier_block lpm_pm_nb = { .notifier_call = lpm_pm_notify };

static irqreturn_t lpm_spm_irq(int irq, void *data)
{
	return IRQ_HANDLED;
}

static int __init lpm_enable(void)
{
	struct device_node *np;
	unsigned long r;
	int irq, ret, i;

	np = of_find_compatible_node(NULL, NULL, "mediatek,mt6835-spm-irq");
	if (!np)
		return -ENODEV;
	irq = irq_of_parse_and_map(np, 0);
	lpm_emi = of_clk_get(np, 0);
	of_node_put(np);
	if (!irq)
		return -EINVAL;

	ret = request_irq(irq, lpm_spm_irq, IRQF_NO_SUSPEND, "mt6835-spm", &lpm_enabled);
	if (ret)
		return ret;
	enable_irq_wake(irq);

	/* bus26m, infra, syspll, dram_s0, dram_s1: no standing request */
	for (i = 0; i < 5; i++) {
		r = lpm_smc(LPM_RESOURCE, LPM_ACT_SET, i, 0);
		pr_info("mt6835-lpm: resource %d -> %#lx\n", i, r);
	}
	/* bus26m, syspll, dram, cpu-buck-ldo: allowed */
	for (i = 0; i < 4; i++) {
		r = lpm_smc(LPM_CONSTRAINT, LPM_ACT_SET, i, 0);
		pr_info("mt6835-lpm: constraint %d -> %#lx\n", i, r);
	}
	/*
	 * Without a modem driver the modem is powered off, but its request lines
	 * stay asserted and would keep 26 MHz, the bus and DRAM on.
	 */
	for (i = LPM_PWR_MD_FIRST; i <= LPM_PWR_MD_LAST; i++) {
		lpm_md_boot[i - LPM_PWR_MD_FIRST] = lpm_smc(LPM_IDLE_PWR_CTRL, LPM_ACT_GET, i, 0);
		pr_info("mt6835-lpm: modem request mask %d was %#lx\n", i,
			lpm_md_boot[i - LPM_PWR_MD_FIRST]);
	}
	lpm_md_apply(false);
	r = lpm_smc(LPM_SPM_IRQ, LPM_ACT_SET, irq_get_irq_data(irq)->hwirq, 0);
	pr_info("mt6835-lpm: spm irq %lu -> %#lx\n", irq_get_irq_data(irq)->hwirq, r);
	r = lpm_smc(LPM_ENABLE, LPM_ACT_SET, 0, 0);
	pr_info("mt6835-lpm: enable -> %#lx\n", r);
	if (IS_ERR(lpm_emi))
		pr_warn("mt6835-lpm: no EMI clock: %ld\n", PTR_ERR(lpm_emi));
	register_pm_notifier(&lpm_pm_nb);
	lpm_enabled = true;
	return 0;
}

static int lpm_stat_show(struct seq_file *m, void *unused)
{
	int i;

	seq_printf(m, "count %#lx wake %#lx flag %#lx\n",
		   lpm_smc(LPM_SPM_COUNT, LPM_ACT_GET, 0, 0),
		   lpm_smc(LPM_SPM_WAKE, LPM_ACT_GET, 0, 0),
		   lpm_smc(LPM_SPM_WAKE, LPM_ACT_GET, 9, 0));
	seq_puts(m, "req");
	for (i = 0; i < SPM_REQ_STA_NR; i++)
		seq_printf(m, " %x", lpm_req[i]);
	seq_puts(m, " after");
	for (i = 0; i < ARRAY_SIZE(lpm_after); i++)
		seq_printf(m, " %x", lpm_after[i]);
	seq_putc(m, '\n');
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(lpm_stat);

static int __init mt6835_lpm_init(void)
{
	struct dentry *dir;
	int ret;

	if (!of_machine_is_compatible("motorola,vegas"))
		return 0;
	lpm_spm = ioremap(SPM_PHYS, 0x1000);
	ret = lpm_enable();
	if (ret)
		pr_err("mt6835-lpm: system sleep stays shallow: %d\n", ret);
	else
		mt6835_lpm_s2idle_state = LPM_PSCI_S2IDLE;
	dir = debugfs_create_dir("mt6835-lpm", NULL);
	debugfs_create_x32("s2idle_state", 0600, dir, &mt6835_lpm_s2idle_state);
	debugfs_create_file("stat", 0400, dir, NULL, &lpm_stat_fops);
	return 0;
}
late_initcall(mt6835_lpm_init);
