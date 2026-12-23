// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6835 multimedia infrastructure (mminfra_config) clock gates:
 * the SMI common in front of the multimedia IOMMU, and the GCE.
 */
#include <dt-bindings/clock/mediatek,mt6835-clock.h>

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "clk-gate.h"
#include "clk-mtk.h"

static const struct mtk_gate_regs mminfra0_cg_regs = {
	.set_ofs = 0x104,
	.clr_ofs = 0x108,
	.sta_ofs = 0x100,
};

static const struct mtk_gate_regs mminfra1_cg_regs = {
	.set_ofs = 0x114,
	.clr_ofs = 0x118,
	.sta_ofs = 0x110,
};

#define GATE_MMINFRA0(_id, _name, _parent, _shift)			\
	GATE_MTK(_id, _name, _parent, &mminfra0_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

#define GATE_MMINFRA1(_id, _name, _parent, _shift)			\
	GATE_MTK(_id, _name, _parent, &mminfra1_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

static const struct mtk_gate mminfra_clks[] = {
	GATE_MMINFRA0(CLK_MMINFRA_GCE_D, "mminfra_gce_d", "mminfra_ck", 0),
	GATE_MMINFRA0(CLK_MMINFRA_GCE_M, "mminfra_gce_m", "mminfra_ck", 1),
	/* Gate 2: ungated by the bootloader; the IOMMU is unreachable once it is gated again */
	GATE_MMINFRA0(CLK_MMINFRA_SMI, "mminfra_smi", "mminfra_ck", 2),
	GATE_MMINFRA1(CLK_MMINFRA_GCE_26M, "mminfra_gce_26m", "mminfra_ck", 17),
};

static const struct mtk_clk_desc mminfra_desc = {
	.clks = mminfra_clks,
	.num_clks = ARRAY_SIZE(mminfra_clks),
	.need_runtime_pm = true,
};

static const struct of_device_id of_match_clk_mt6835_mminfra[] = {
	{ .compatible = "mediatek,mt6835-mminfra-config", .data = &mminfra_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_mminfra);

static struct platform_driver clk_mt6835_mminfra_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6835-mminfra",
		.of_match_table = of_match_clk_mt6835_mminfra,
	},
};
module_platform_driver(clk_mt6835_mminfra_drv);

MODULE_DESCRIPTION("MediaTek MT6835 multimedia infrastructure clock driver");
MODULE_LICENSE("GPL");
