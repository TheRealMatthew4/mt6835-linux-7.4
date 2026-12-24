// SPDX-License-Identifier: GPL-2.0
// Copyright (c) 2026 TheRealMatthew4
/*
 * vegas_cpuoc - experimental CPU clock override for MT6835 (Moto G Power 2026).
 *
 * MCUPM firmware owns CPU DVFS; Linux only picks levels from its table. This
 * module reads the CPU PLLs directly and can re-program a PLL above the table
 * while cpufreq is pinned at the top level, and raise the CPU rails within
 * user-approved ceilings (big 900 mV, little 875 mV; SRAM kept core + 100 mV,
 * at most 1000 mV). SRAM goes up before the core rail and down after it.
 *
 * /sys/kernel/vegas_cpuoc/{ll,bl,cci}_mhz   read: rate decoded from the PLL registers
 *                                          write: new rate (MHz), bounded by MAX_MHZ
 * /sys/kernel/vegas_cpuoc/{bl,ll}_uv        read/write core rail microvolts
 */
#include <linux/cpufreq.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>
#include <linux/sysfs.h>

#define APMIXED_BASE	0x1000c000
#define FIN_MHZ		26

struct pll { const char *name; u32 con1; unsigned int max_mhz, stock_mhz; int cpu; };
static const struct pll plls[] = {
	{ "ll",  0x20c, 2400, 2000, 0 },		/* little A55, stock max 2000 */
	{ "bl",  0x21c, 3400, 2400, 6 },		/* big A76, stock max 2400 */
	{ "cci", 0x23c, 1800, 1540, -1 },
};

static void __iomem *apm;
static void __iomem *mcu;		/* mcusys 0x0c53a000: CPU clock muxes (as MT8186) */
#define MCUSYS_BASE	0x0c53a000
static const u32 mux_off[] = { 0x2a0, 0x2a4, 0x2e0 };	/* ll, bl, bus(cci) */
#define MUX_SHIFT	9		/* bits 10:9: 0 clk26m, 1 own PLL, 2 MAINPLL (2184 MHz), 3 univpll_d2 */
#define MUX_PLL		1
#define MUX_MAINPLL	2

/*
 * safe=1: glitch-free retune. The cluster runs from MAINPLL while its PLL relocks,
 * the way mainline mediatek-cpufreq uses its "intermediate" clock. Re-programming a
 * PLL the CPU is running from crashed the phone under load. Only used at or above
 * the factory top level, where the rail is high enough for 2184 MHz.
 */
static int safe;	/* default 0: direct 50 MHz steps, the most-tested path */
module_param(safe, int, 0644);

static void mux_sel(int idx, u32 sel)
{
	u32 v = readl(mcu + mux_off[idx]);

	writel((v & ~(3U << MUX_SHIFT)) | (sel << MUX_SHIFT), mcu + mux_off[idx]);
	udelay(5);
}

struct rail { const char *name, *core, *sram; unsigned int max_uv; struct regulator *c, *s; };
static struct rail rails[] = {
	{ "bl", "mt6377_vbuck1", "mt6377_vsram_proc1", 900000 },	/* big A76: stock 800 mV max */
	{ "ll", "mt6377_vbuck4", "mt6377_vsram_proc2", 875000 },	/* little A55: stock 775 mV max */
};
#define SRAM_GAP_UV	100000
#define SRAM_MAX_UV	1000000

static struct rail *find_rail(const char *attr)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(rails); i++)
		if (!strncmp(attr, rails[i].name, 2))
			return &rails[i];
	return NULL;
}

static int rail_set(struct rail *r, unsigned int uv)
{
	int cur = regulator_get_voltage(r->c), ret;
	unsigned int sram = min(max(uv + SRAM_GAP_UV, 750000U), (unsigned int)SRAM_MAX_UV);

	if (uv < 550000 || uv > r->max_uv)
		return -EINVAL;
	if (uv >= cur) {	/* up: SRAM first */
		ret = regulator_set_voltage(r->s, sram, sram);
		if (!ret)
			ret = regulator_set_voltage(r->c, uv, uv);
	} else {		/* down: core first */
		ret = regulator_set_voltage(r->c, uv, uv);
		if (!ret)
			ret = regulator_set_voltage(r->s, sram, sram);
	}
	udelay(100);
	return ret;
}

static ssize_t uv_show(struct kobject *k, struct kobj_attribute *a, char *buf)
{
	struct rail *r = find_rail(a->attr.name);

	return sysfs_emit(buf, "%d sram=%d\n", regulator_get_voltage(r->c), regulator_get_voltage(r->s));
}

static ssize_t uv_store(struct kobject *k, struct kobj_attribute *a, const char *buf, size_t n)
{
	unsigned int uv;
	int ret = kstrtouint(buf, 10, &uv);

	if (ret)
		return ret;
	ret = rail_set(find_rail(a->attr.name), uv);
	return ret ? ret : n;
}
static struct kobject *kobj;

static unsigned int pll_mhz(const struct pll *p)
{
	u32 v = readl(apm + p->con1);
	u32 pcw = v & GENMASK(21, 0);
	u32 postdiv = 1U << ((v >> 24) & 7);

	/* Fout = 26 MHz * pcw / 2^14 / postdiv */
	return (u32)(((u64)FIN_MHZ * pcw) >> 14) / postdiv;
}

static int pll_write(const struct pll *p, unsigned int mhz)
{
	u32 v = readl(apm + p->con1);
	u32 postdiv_sh = (v >> 24) & 7;
	u64 pcw;

	if (mhz < 500 || mhz > p->max_mhz)
		return -EINVAL;
	pcw = ((u64)mhz << postdiv_sh << 14) / FIN_MHZ;
	if (pcw > GENMASK(21, 0))
		return -ERANGE;
	/* PCW_CHG (bit 31) latches the new value; PLL relocks within ~20 us */
	writel((v & ~GENMASK(21, 0)) | (u32)pcw | BIT(31), apm + p->con1);
	udelay(30);
	return 0;
}

/* walk in 50 MHz steps: a large single PCW jump can glitch the CPU clock */
static int pll_set(const struct pll *p, unsigned int mhz)
{
	unsigned int cur = pll_mhz(p);
	int ret = 0;

	if (mhz < 500 || mhz > p->max_mhz)
		return -EINVAL;
	/*
	 * Only overclock from MCUPM's top level: below it the rail sits at a lower
	 * voltage, and raising the PLL there undervolts the cluster.
	 */
	if (mhz > p->stock_mhz && cur + 10 < p->stock_mhz)
		return -EBUSY;
	/*
	 * Never raise the PLL from below MCUPM's top level: the rail is at that
	 * lower level's voltage (a restore write of "2400" while the governor had
	 * already dropped the cluster to 700 MHz/550 mV hung the phone, 2026-12-18).
	 */
	if (mhz > cur && cur + 10 < p->stock_mhz)
		return -EBUSY;
	/* The PLL register alone can mislead (MCUPM divides elsewhere at low levels). */
	if (mhz > cur && p->cpu >= 0 &&
	    cpufreq_quick_get(p->cpu) + 10000 < p->stock_mhz * 1000)
		return -EBUSY;
	if (safe) {
		int idx = p - plls;

		mux_sel(idx, MUX_MAINPLL);
		ret = pll_write(p, mhz);
		udelay(50);			/* PLL lock */
		mux_sel(idx, MUX_PLL);
		return ret;
	}
	while (!ret && cur != mhz) {
		cur = mhz > cur ? min(cur + 50, mhz) : max(cur - 50, mhz);
		ret = pll_write(p, cur);
		udelay(50);
	}
	return ret;
}

static const struct pll *find(const char *name)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(plls); i++)
		if (!strncmp(name, plls[i].name, strlen(plls[i].name)) && name[strlen(plls[i].name)] == '_')
			return &plls[i];
	return NULL;
}

static ssize_t mhz_show(struct kobject *k, struct kobj_attribute *a, char *buf)
{
	const struct pll *p = find(a->attr.name);

	return sysfs_emit(buf, "%u raw=0x%08x\n", pll_mhz(p), readl(apm + p->con1));
}

static ssize_t mhz_store(struct kobject *k, struct kobj_attribute *a, const char *buf, size_t n)
{
	const struct pll *p = find(a->attr.name);
	unsigned int mhz;
	int ret = kstrtouint(buf, 10, &mhz);

	if (ret)
		return ret;
	ret = pll_set(p, mhz);
	return ret ? ret : n;
}

static struct kobj_attribute a_ll = __ATTR(ll_mhz, 0644, mhz_show, mhz_store);
static struct kobj_attribute a_bl = __ATTR(bl_mhz, 0644, mhz_show, mhz_store);
static struct kobj_attribute a_cci = __ATTR(cci_mhz, 0644, mhz_show, mhz_store);
static ssize_t mux_show(struct kobject *k, struct kobj_attribute *a, char *buf)
{
	return sysfs_emit(buf, "ll=0x%08x bl=0x%08x bus=0x%08x\n",
			  readl(mcu + mux_off[0]), readl(mcu + mux_off[1]), readl(mcu + mux_off[2]));
}
static struct kobj_attribute a_mux = __ATTR(mux, 0444, mux_show, NULL);
static struct kobj_attribute a_bluv = __ATTR(bl_uv, 0644, uv_show, uv_store);
static struct kobj_attribute a_lluv = __ATTR(ll_uv, 0644, uv_show, uv_store);
static struct attribute *attrs[] = { &a_ll.attr, &a_bl.attr, &a_cci.attr, &a_bluv.attr, &a_lluv.attr, &a_mux.attr, NULL };
static const struct attribute_group grp = { .attrs = attrs };

static int __init cpuoc_init(void)
{
	int ret;

	int i;

	for (i = 0; i < ARRAY_SIZE(rails); i++) {
		rails[i].c = regulator_get(NULL, rails[i].core);
		rails[i].s = regulator_get(NULL, rails[i].sram);
		if (IS_ERR(rails[i].c) || IS_ERR(rails[i].s))
			return -EPROBE_DEFER;
	}
	apm = ioremap(APMIXED_BASE, 0x1000);
	if (!apm)
		return -ENOMEM;
	mcu = ioremap(MCUSYS_BASE, 0x1000);
	if (!mcu) {
		iounmap(apm);
		return -ENOMEM;
	}
	kobj = kobject_create_and_add("vegas_cpuoc", kernel_kobj);
	if (!kobj) {
		iounmap(mcu);
		iounmap(apm);
		return -ENOMEM;
	}
	ret = sysfs_create_group(kobj, &grp);
	if (ret) {
		kobject_put(kobj);
		iounmap(mcu);
		iounmap(apm);
	}
	return ret;
}

static void __exit cpuoc_exit(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(rails); i++) {
		regulator_put(rails[i].c);
		regulator_put(rails[i].s);
	}
	kobject_put(kobj);
	if (mcu)
		iounmap(mcu);
	iounmap(apm);
}

module_init(cpuoc_init);
module_exit(cpuoc_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Experimental MT6835 CPU PLL override");
