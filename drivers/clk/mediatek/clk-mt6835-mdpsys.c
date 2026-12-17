// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6835 multimedia data path (mdpsys_config) clock gates.
 *
 * The block sits in the DISP power domain, and its SMI gate has to run while
 * that domain's bus protection is raised, so the provider itself carries no
 * power domain: its gates are only touched while the domain is on.
 */
#include <dt-bindings/clock/mediatek,mt6835-clock.h>

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "clk-gate.h"
#include "clk-mtk.h"

static const struct mtk_gate_regs mdp0_cg_regs = {
	.set_ofs = 0x104,
	.clr_ofs = 0x108,
	.sta_ofs = 0x100,
};

static const struct mtk_gate_regs mdp1_cg_regs = {
	.set_ofs = 0x114,
	.clr_ofs = 0x118,
	.sta_ofs = 0x110,
};

#define GATE_MDP0(_id, _name, _parent, _shift)				\
	GATE_MTK(_id, _name, _parent, &mdp0_cg_regs, _shift,		\
		 &mtk_clk_gate_ops_setclr)

#define GATE_MDP1(_id, _name, _parent, _shift)				\
	GATE_MTK(_id, _name, _parent, &mdp1_cg_regs, _shift,		\
		 &mtk_clk_gate_ops_setclr)

static const struct mtk_gate mdp_clks[] = {
	/* MDP0 */
	GATE_MDP0(CLK_MDP_MUTEX0, "mdp_mutex0", "mdp0_ck", 0),
	GATE_MDP0(CLK_MDP_APB_BUS, "mdp_apb_bus", "mdp0_ck", 1),
	GATE_MDP0(CLK_MDP_SMI0, "mdp_smi0", "mdp0_ck", 2),
	GATE_MDP0(CLK_MDP_RDMA0, "mdp_rdma0", "mdp0_ck", 3),
	GATE_MDP0(CLK_MDP_FG0, "mdp_fg0", "mdp0_ck", 4),
	GATE_MDP0(CLK_MDP_HDR0, "mdp_hdr0", "mdp0_ck", 5),
	GATE_MDP0(CLK_MDP_AAL0, "mdp_aal0", "mdp0_ck", 6),
	GATE_MDP0(CLK_MDP_RSZ0, "mdp_rsz0", "mdp0_ck", 7),
	GATE_MDP0(CLK_MDP_TDSHP0, "mdp_tdshp0", "mdp0_ck", 8),
	GATE_MDP0(CLK_MDP_COLOR0, "mdp_color0", "mdp0_ck", 9),
	GATE_MDP0(CLK_MDP_WROT0, "mdp_wrot0", "mdp0_ck", 10),
	GATE_MDP0(CLK_MDP_FAKE_ENG0, "mdp_fake_eng0", "mdp0_ck", 11),
	GATE_MDP0(CLK_MDP_DLI_ASYNC0, "mdp_dli_async0", "mdp0_ck", 12),
	GATE_MDP0(CLK_MDP_DLI_ASYNC1, "mdp_dli_async1", "mdp0_ck", 13),
	GATE_MDP0(CLK_MDP_RSZ2, "mdp_rsz2", "mdp0_ck", 24),
	GATE_MDP0(CLK_MDP_WROT2, "mdp_wrot2", "mdp0_ck", 25),
	/* MDP1 */
	GATE_MDP1(CLK_MDP_FMM_IMG_DL_ASYNC0, "mdp_fmm_dl_async0", "mdp0_ck", 0),
	GATE_MDP1(CLK_MDP_FMM_IMG_DL_ASYNC1, "mdp_fmm_dl_async1", "mdp0_ck", 1),
	GATE_MDP1(CLK_MDP_FIMG_IMG_DL_ASYNC0, "mdp_fimg_dl_async0", "img1_ck", 2),
	GATE_MDP1(CLK_MDP_FIMG_IMG_DL_ASYNC1, "mdp_fimg_dl_async1", "img1_ck", 3),
};

static const struct mtk_clk_desc mdp_desc = {
	.clks = mdp_clks,
	.num_clks = ARRAY_SIZE(mdp_clks),
};

static const struct of_device_id of_match_clk_mt6835_mdpsys[] = {
	{ .compatible = "mediatek,mt6835-mdpsys", .data = &mdp_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_mdpsys);

static struct platform_driver clk_mt6835_mdpsys_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6835-mdpsys",
		.of_match_table = of_match_clk_mt6835_mdpsys,
	},
};
module_platform_driver(clk_mt6835_mdpsys_drv);

MODULE_DESCRIPTION("MediaTek MT6835 multimedia data path clock driver");
MODULE_LICENSE("GPL");
