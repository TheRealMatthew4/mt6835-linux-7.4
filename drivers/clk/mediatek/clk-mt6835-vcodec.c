// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 TheRealMatthew4
 *
 * MediaTek MT6835 video decoder and encoder clock gates, from the vendor's
 * clk-mt6835-vcodec.c. Both blocks sit in their own power domain; the gates are
 * only touched by users that hold it on.
 */
#include <dt-bindings/clock/mediatek,mt6835-clock.h>

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "clk-gate.h"
#include "clk-mtk.h"

static const struct mtk_gate_regs vde0_cg_regs = {
	.set_ofs = 0x0, .clr_ofs = 0x4, .sta_ofs = 0x0,
};

static const struct mtk_gate_regs vde1_cg_regs = {
	.set_ofs = 0x8, .clr_ofs = 0xc, .sta_ofs = 0x8,
};

static const struct mtk_gate_regs ven_cg_regs = {
	.set_ofs = 0x4, .clr_ofs = 0x8, .sta_ofs = 0x0,
};

#define GATE_V(_id, _name, _parent, _regs, _shift)			\
	GATE_MTK(_id, _name, _parent, _regs, _shift, &mtk_clk_gate_ops_setclr_inv)

static const struct mtk_gate vde_clks[] = {
	GATE_V(CLK_VDE2_VDEC_CKEN, "vde2_vdec_cken", "vdec_ck", &vde0_cg_regs, 0),
	GATE_V(CLK_VDE2_VDEC_ACTIVE, "vde2_vdec_active", "vdec_ck", &vde0_cg_regs, 4),
	GATE_V(CLK_VDE2_VDEC_CKEN_ENG, "vde2_vdec_cken_eng", "vdec_ck", &vde0_cg_regs, 8),
	GATE_V(CLK_VDE2_LARB1_CKEN, "vde2_larb1_cken", "vdec_ck", &vde1_cg_regs, 0),
};

static const struct mtk_gate ven_clks[] = {
	GATE_V(CLK_VEN1_CKE0_LARB, "ven1_cke0_larb", "venc_ck", &ven_cg_regs, 0),
	GATE_V(CLK_VEN1_CKE1_VENC, "ven1_cke1_venc", "venc_ck", &ven_cg_regs, 4),
	GATE_V(CLK_VEN1_CKE2_JPGENC, "ven1_cke2_jpgenc", "venc_ck", &ven_cg_regs, 8),
};

static const struct mtk_clk_desc vde_desc = {
	.clks = vde_clks,
	.num_clks = ARRAY_SIZE(vde_clks),
};

static const struct mtk_clk_desc ven_desc = {
	.clks = ven_clks,
	.num_clks = ARRAY_SIZE(ven_clks),
};

static const struct of_device_id of_match_clk_mt6835_vcodec[] = {
	{ .compatible = "mediatek,mt6835-vdecsys", .data = &vde_desc },
	{ .compatible = "mediatek,mt6835-vencsys", .data = &ven_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_vcodec);

static struct platform_driver clk_mt6835_vcodec_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6835-vcodec",
		.of_match_table = of_match_clk_mt6835_vcodec,
	},
};
module_platform_driver(clk_mt6835_vcodec_drv);

MODULE_DESCRIPTION("MediaTek MT6835 video codec clock driver");
MODULE_LICENSE("GPL");
