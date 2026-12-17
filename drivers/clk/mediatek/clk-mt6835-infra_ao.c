// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6835 infracfg_ao clock controller.
 *
 * Register layout and clock tree from MediaTek's MT6835 vendor driver.
 */
#include <dt-bindings/clock/mediatek,mt6835-clock.h>

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>

#include "clk-gate.h"
#include "clk-mtk.h"

static const struct mtk_gate_regs ifrao0_cg_regs = {
	.set_ofs = 0x074,
	.clr_ofs = 0x074,
	.sta_ofs = 0x074,
};

static const struct mtk_gate_regs ifrao1_cg_regs = {
	.set_ofs = 0x080,
	.clr_ofs = 0x084,
	.sta_ofs = 0x090,
};

#define GATE_IFRAO0(_id, _name, _parent, _shift)			\
	GATE_MTK(_id, _name, _parent, &ifrao0_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_no_setclr)

#define GATE_IFRAO1(_id, _name, _parent, _shift)			\
	GATE_MTK(_id, _name, _parent, &ifrao1_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

#define GATE_IFRAO1_CRIT(_id, _name, _parent, _shift)		\
	GATE_MTK_FLAGS(_id, _name, _parent, &ifrao1_cg_regs,	\
		       _shift, &mtk_clk_gate_ops_setclr, CLK_IS_CRITICAL)

static const struct mtk_gate infra_ao_clks[] = {
	GATE_IFRAO0(CLK_IFRAO_DCM_RG_FORCE, "ifrao_dcmforce", "axi_ck", 2),
	GATE_IFRAO1_CRIT(CLK_IFRAO_THERM, "ifrao_therm", "axi_ck", 0),
	GATE_IFRAO1(CLK_IFRAO_CPUM, "ifrao_cpum", "axi_ck", 3),
	GATE_IFRAO1(CLK_IFRAO_CCIF1_AP, "ifrao_ccif1_ap", "axi_ck", 4),
	GATE_IFRAO1(CLK_IFRAO_CCIF1_MD, "ifrao_ccif1_md", "axi_ck", 5),
	GATE_IFRAO1(CLK_IFRAO_CCIF_AP, "ifrao_ccif_ap", "axi_ck", 6),
	GATE_IFRAO1(CLK_IFRAO_CCIF_MD, "ifrao_ccif_md", "axi_ck", 8),
	GATE_IFRAO1(CLK_IFRAO_CLDMA_BCLK, "ifrao_cldmabclk", "axi_ck", 12),
	GATE_IFRAO1(CLK_IFRAO_CQ_DMA, "ifrao_cq_dma", "axi_ck", 13),
	GATE_IFRAO1(CLK_IFRAO_CCIF5_MD, "ifrao_ccif5_md", "axi_ck", 15),
	GATE_IFRAO1(CLK_IFRAO_CCIF2_AP, "ifrao_ccif2_ap", "axi_ck", 16),
	GATE_IFRAO1(CLK_IFRAO_CCIF2_MD, "ifrao_ccif2_md", "axi_ck", 17),
	GATE_IFRAO1(CLK_IFRAO_DPMAIF_MAIN, "ifrao_dpmaif_main", "dpmaif_main_ck", 22),
	GATE_IFRAO1(CLK_IFRAO_CCIF4_AP, "ifrao_ccif4_ap", "axi_ck", 23),
	GATE_IFRAO1(CLK_IFRAO_CCIF4_MD, "ifrao_ccif4_md", "axi_ck", 24),
	GATE_IFRAO1(CLK_IFRAO_RG_MMW_DPMAIF26M_CK, "ifrao_dpmaif_26m", "f26m_ck", 25),
	GATE_IFRAO1_CRIT(CLK_IFRAO_RG_MEM_SUB_CK, "ifrao_mem_sub_ck", "mem_sub_ck", 26),
	GATE_IFRAO1(CLK_IFRAO_AES_TOP0, "ifrao_aes_top0", "axi_ck", 28),
};

static const struct mtk_clk_desc infra_ao_desc = {
	.clks = infra_ao_clks,
	.num_clks = ARRAY_SIZE(infra_ao_clks),
};

static const struct of_device_id of_match_clk_mt6835_infra_ao[] = {
	{ .compatible = "mediatek,mt6835-infracfg-ao", .data = &infra_ao_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_infra_ao);

static struct platform_driver clk_mt6835_infra_ao_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6835-infra-ao",
		.of_match_table = of_match_clk_mt6835_infra_ao,
	},
};
module_platform_driver(clk_mt6835_infra_ao_drv);

MODULE_DESCRIPTION("MediaTek MT6835 infracfg_ao clock controller driver");
MODULE_LICENSE("GPL");
