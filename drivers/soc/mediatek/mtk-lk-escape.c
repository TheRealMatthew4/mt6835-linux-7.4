// SPDX-License-Identifier: GPL-2.0
/*
 * Bring-up safety net for MediaTek devices booted by LK, for when the only
 * bootable slot holds an experimental kernel and the bootloader offers no
 * way to boot a kernel from RAM.
 *
 * The TOPRGU watchdog keeps a "non-reset" register (NONRST_REG2, offset 0x24)
 * that survives a SoC reset. Its low nibble is a reboot mode that the
 * preloader and LK honour after a reset: 3 makes LK stay in fastboot. They
 * only honour it after a boot they judge to have ended normally, which on
 * MT6835 was observed to need all of:
 *   - a software restart rather than a watchdog bite;
 *   - the other CPUs stopped before the PSCI SYSTEM_RESET call (the generic
 *     machine_restart() path does this; a reset with CPUs still running is
 *     recorded as a secure-firmware crash);
 *   - bit 11 clear: the vendor kernel sets it while running and clears it on
 *     an orderly reboot, so a set bit marks a crash;
 *   - the boot-stage field (bits 31:29) set to "kernel" (3), as the vendor
 *     kernel does.
 *
 * This driver therefore, as early as possible:
 *   1. kicks the watchdog (LK leaves it running; the watchdog driver takes
 *      over later) and writes reboot mode 3 / stage kernel / bit 11 clear, so
 *      any later restart, including the one that follows a panic, lands in
 *      fastboot;
 *   2. writes the final value from a top-priority restart handler: an
 *      orderly restart (reboot(2), which runs the reboot notifiers first)
 *      gets reboot mode 0 and boots normally again, unless its command is
 *      "bootloader"; a panic or emergency_restart() (sysrq-b included)
 *      keeps mode 3 and still lands in fastboot;
 *   3. restarts immediately if LK booted in recovery mode. On an A/B device
 *      with the experimental kernel in the active slot, recovery runs that
 *      same kernel, so Power + Volume Up + Volume Down (or LK falling back to
 *      recovery after the slot runs out of retries) becomes a way back to
 *      fastboot.
 *
 * Kernel parameter "mtk_lk_escape=" takes a comma-separated list:
 *   off          do nothing at all
 *   norecovery   keep the reboot-mode handling but boot normally in recovery
 */

#define pr_fmt(fmt) "mtk-lk-escape: " fmt

#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/panic.h>
#include <linux/reboot.h>
#include <linux/string.h>
#include <linux/swab.h>

#define WDT_RST			0x08
#define WDT_RST_RELOAD		0x1971
#define WDT_NONRST_REG2		0x24

#define NONRST2_STAGE		GENMASK(31, 29)
#define NONRST2_STAGE_KERNEL	3
#define NONRST2_VENDOR_FLAG	BIT(11)
#define NONRST2_REBOOT_MODE	GENMASK(3, 0)
#define NONRST2_MODE_NORMAL	0
#define NONRST2_MODE_BOOTLOADER	3

/* LK's boot mode in the third word of /chosen/atag,boot. */
#define LK_BOOT_MODE_RECOVERY	2

static void __iomem *wdt_base;
static bool escape_orderly;
static bool escape_off;
static bool escape_norecovery;

static int __init escape_param(char *str)
{
	char *opt;

	while ((opt = strsep(&str, ",")) != NULL) {
		if (!strcmp(opt, "off"))
			escape_off = true;
		else if (!strcmp(opt, "norecovery"))
			escape_norecovery = true;
		else
			pr_warn("unknown option '%s'\n", opt);
	}
	return 0;
}
early_param("mtk_lk_escape", escape_param);

static u32 escape_arm(u32 mode)
{
	u32 val = readl(wdt_base + WDT_NONRST_REG2);

	val &= ~(NONRST2_STAGE | NONRST2_VENDOR_FLAG | NONRST2_REBOOT_MODE);
	val |= FIELD_PREP(NONRST2_STAGE, NONRST2_STAGE_KERNEL) |
	       FIELD_PREP(NONRST2_REBOOT_MODE, mode);
	writel(val, wdt_base + WDT_NONRST_REG2);

	return readl(wdt_base + WDT_NONRST_REG2);
}

/*
 * Only an orderly restart runs the reboot notifiers; emergency_restart()
 * (from a panic, sysrq-b or the recovery escape below) goes straight to
 * the restart handlers. system_state cannot tell them apart, as
 * emergency_restart() sets SYSTEM_RESTART too.
 */
static int escape_reboot(struct notifier_block *nb, unsigned long action,
			 void *data)
{
	if (action == SYS_RESTART)
		escape_orderly = true;
	return NOTIFY_DONE;
}

static struct notifier_block escape_reboot_nb = {
	.notifier_call = escape_reboot,
};

static int escape_restart(struct notifier_block *nb, unsigned long action,
			  void *data)
{
	const char *cmd = data;
	u32 mode = NONRST2_MODE_BOOTLOADER;

	/* A panic during an orderly restart still goes back to fastboot. */
	if (escape_orderly && !panic_in_progress() &&
	    !(cmd && !strcmp(cmd, "bootloader")))
		mode = NONRST2_MODE_NORMAL;

	pr_emerg("restart (%s%s%s): reboot mode %u\n",
		 cmd ? "\"" : "", cmd ?: "no command", cmd ? "\"" : "", mode);
	escape_arm(mode);
	return NOTIFY_DONE;
}

/* Must run before every other restart handler, in particular PSCI's. */
static struct notifier_block escape_restart_nb = {
	.notifier_call = escape_restart,
	.priority = 255,
};

static bool escape_lk_booted_recovery(void)
{
	struct device_node *np;
	const char *mode;
	u32 word;
	bool recovery = false;

	/* LK fills in /firmware/android/mode itself: "normal" or "recovery". */
	np = of_find_node_by_path("/firmware/android");
	if (np) {
		if (!of_property_read_string(np, "mode", &mode)) {
			recovery = !strcmp(mode, "recovery");
			of_node_put(np);
			return recovery;
		}
		of_node_put(np);
	}

	/* Fallback: atag,boot is a little-endian structure stored as cells. */
	np = of_find_node_by_path("/chosen");
	if (np) {
		if (!of_property_read_u32_index(np, "atag,boot", 2, &word))
			recovery = swab32(word) == LK_BOOT_MODE_RECOVERY;
		of_node_put(np);
	}
	return recovery;
}

static int __init escape_init(void)
{
	struct device_node *np;
	u32 before, after;
	int ret;

	if (escape_off) {
		pr_info("disabled on the command line\n");
		return 0;
	}

	np = of_find_compatible_node(NULL, NULL, "mediatek,mt6835-wdt");
	if (!np) {
		pr_err("no TOPRGU watchdog node, not armed\n");
		return 0;
	}
	wdt_base = of_iomap(np, 0);
	of_node_put(np);
	if (!wdt_base) {
		pr_err("cannot map the TOPRGU watchdog, not armed\n");
		return 0;
	}

	writel(WDT_RST_RELOAD, wdt_base + WDT_RST);

	before = readl(wdt_base + WDT_NONRST_REG2);
	after = escape_arm(NONRST2_MODE_BOOTLOADER);
	pr_info("NONRST_REG2 %#010x -> %#010x: panics and emergency restarts now enter fastboot\n",
		before, after);

	ret = register_restart_handler(&escape_restart_nb);
	if (ret)
		pr_err("cannot register restart handler: %d\n", ret);
	ret = register_reboot_notifier(&escape_reboot_nb);
	if (ret)
		pr_err("cannot register reboot notifier: %d\n", ret);

	if (escape_lk_booted_recovery()) {
		if (escape_norecovery) {
			pr_info("recovery boot, staying up as requested\n");
		} else {
			pr_emerg("recovery boot: restarting into fastboot\n");
			emergency_restart();
		}
	}

	return 0;
}
early_initcall(escape_init);
