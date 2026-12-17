// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6835 VLP (very low power) clock generator clock controller.
 *
 * Register layout and clock tree from MediaTek's MT6835 vendor driver.
 */
#include <dt-bindings/clock/mediatek,mt6835-clock.h>

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>

#include "clk-mtk.h"
#include "clk-mux.h"

/* A mux without a gate bit, with clock flags. */
#define MUX_CLR_SET_UPD_FLAGS(_id, _name, _parents, _mux_ofs,		\
			      _mux_set_ofs, _mux_clr_ofs, _shift, _width,	\
			      _upd_ofs, _upd, _flags)			\
	GATE_CLR_SET_UPD_FLAGS(_id, _name, _parents, _mux_ofs,		\
			       _mux_set_ofs, _mux_clr_ofs, _shift, _width,	\
			       0, _upd_ofs, _upd, _flags,		\
			       mtk_mux_clr_set_upd_ops)

static DEFINE_SPINLOCK(mt6835_vlpckgen_lock);

static const char * const vlp_scp_parents[] = {
	"tck_26m_mx9_ck",
	"univpll_d4",
	"mmpll_d4",
	"mainpll_d3",
	"univpll_d6",
	"mainpll_d6",
	"mainpll_d4",
	"mainpll_d7",
	"osc_d10",
};

static const char * const vlp_pwrap_ulposc_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
	"osc_d7",
	"osc_d8",
	"osc_d16",
	"mainpll_d7_d8",
};

static const char * const vlp_spmi_p_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d8",
	"osc_d10",
	"osc_d16",
	"osc_d7",
	"mainpll_d7_d8",
};

static const char * const vlp_dvfsrc_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
};

static const char * const vlp_pwm_vlp_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d4",
	"clkrtc",
	"osc_d10",
	"mainpll_d4_d8",
};

static const char * const vlp_axi_vlp_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
	"osc_d2",
	"mainpll_d7_d4",
	"mainpll_d7_d2",
};

static const char * const vlp_dbgao_26m_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
};

static const char * const vlp_systimer_26m_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
};

static const char * const vlp_sspm_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
	"mainpll_d5_d2",
	"mainpll_d9",
	"osc_ck",
	"mainpll_d4_d2",
	"mainpll_d7",
};

static const char * const vlp_sspm_f26m_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
};

static const char * const vlp_srck_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
};

static const char * const vlp_sramrc_parents[] = {
	"tck_26m_mx9_ck",
	"osc_d10",
};

static const char * const vlp_scp_spi_parents[] = {
	"tck_26m_mx9_ck",
	"mainpll_d5_d4",
	"mainpll_d7_d2",
	"osc_d10",
};

static const char * const vlp_scp_iic_parents[] = {
	"tck_26m_mx9_ck",
	"mainpll_d5_d4",
	"mainpll_d7_d2",
	"osc_d10",
};

static const struct mtk_mux vlp_muxes[] = {
	MUX_GATE_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SCP_SEL, "vlp_scp_sel", vlp_scp_parents,
		0x008, 0x00c, 0x010, 0, 4, 7,
		0x004, 0, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_CLR_SET_UPD_FLAGS(CLK_VLP_CK_PWRAP_ULPOSC_SEL, "vlp_pwrap_ulposc_sel", vlp_pwrap_ulposc_parents,
		0x008, 0x00c, 0x010, 8, 3,
		0x004, 1, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SPMI_P_MST_SEL, "vlp_spmi_p_sel", vlp_spmi_p_parents,
		0x008, 0x00c, 0x010, 16, 3,
		0x004, 2, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_CLR_SET_UPD_FLAGS(CLK_VLP_CK_DVFSRC_SEL, "vlp_dvfsrc_sel", vlp_dvfsrc_parents,
		0x008, 0x00c, 0x010, 24, 1,
		0x004, 3, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_GATE_CLR_SET_UPD_FLAGS(CLK_VLP_CK_PWM_VLP_SEL, "vlp_pwm_vlp_sel", vlp_pwm_vlp_parents,
		0x014, 0x018, 0x01c, 0, 3, 7,
		0x004, 4, CLK_SET_RATE_PARENT),
	MUX_GATE_CLR_SET_UPD_FLAGS(CLK_VLP_CK_AXI_VLP_SEL, "vlp_axi_vlp_sel", vlp_axi_vlp_parents,
		0x014, 0x018, 0x01c, 8, 3, 15,
		0x004, 5, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_GATE_CLR_SET_UPD_FLAGS(CLK_VLP_CK_DBGAO_26M_SEL, "vlp_dbgao_26m_sel", vlp_dbgao_26m_parents,
		0x014, 0x018, 0x01c, 16, 1, 23,
		0x004, 6, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SYSTIMER_26M_SEL, "vlp_systimer_26m_sel", vlp_systimer_26m_parents,
		0x014, 0x018, 0x01c, 24, 1,
		0x004, 7, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SSPM_SEL, "vlp_sspm_sel", vlp_sspm_parents,
		0x020, 0x024, 0x028, 0, 3,
		0x004, 8, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SSPM_F26M_SEL, "vlp_sspm_f26m_sel", vlp_sspm_f26m_parents,
		0x020, 0x024, 0x028, 8, 1,
		0x004, 9, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_GATE_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SRCK_SEL, "vlp_srck_sel", vlp_srck_parents,
		0x020, 0x024, 0x028, 16, 1, 23,
		0x004, 10, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_GATE_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SRAMRC_SEL, "vlp_sramrc_sel", vlp_sramrc_parents,
		0x020, 0x024, 0x028, 24, 1, 31,
		0x004, 11, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL),
	MUX_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SCP_SPI_SEL, "vlp_scp_spi_sel", vlp_scp_spi_parents,
		0x02c, 0x030, 0x034, 0, 2,
		0x004, 12, CLK_SET_RATE_PARENT),
	MUX_CLR_SET_UPD_FLAGS(CLK_VLP_CK_SCP_IIC_SEL, "vlp_scp_iic_sel", vlp_scp_iic_parents,
		0x02c, 0x030, 0x034, 8, 2,
		0x004, 13, CLK_SET_RATE_PARENT),
};

static const struct mtk_clk_desc vlpck_desc = {
	.mux_clks = vlp_muxes,
	.num_mux_clks = ARRAY_SIZE(vlp_muxes),
	.clk_lock = &mt6835_vlpckgen_lock,
};

static const struct of_device_id of_match_clk_mt6835_vlpckgen[] = {
	{ .compatible = "mediatek,mt6835-vlpckgen", .data = &vlpck_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_vlpckgen);

static struct platform_driver clk_mt6835_vlpckgen_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6835-vlpckgen",
		.of_match_table = of_match_clk_mt6835_vlpckgen,
	},
};
module_platform_driver(clk_mt6835_vlpckgen_drv);

MODULE_DESCRIPTION("MediaTek MT6835 VLP clock generator clock controller driver");
MODULE_LICENSE("GPL");
