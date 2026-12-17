// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6835 apmixedsys (PLL) clock controller.
 *
 * Register layout and clock tree from MediaTek's MT6835 vendor driver.
 */
#include <dt-bindings/clock/mediatek,mt6835-clock.h>

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>

#include "clk-mtk.h"
#include "clk-pll.h"

#define MT6835_PLL_FMAX		(3800UL * MHZ)
#define MT6835_PLL_FMIN		(1500UL * MHZ)
#define MT6835_INTEGER_BITS	8

#define PLL(_id, _name, _reg, _pwr_reg, _en_mask, _flags, _rst_bar_mask,	\
	    _pd_reg, _pd_shift, _tuner_reg, _tuner_en_reg, _tuner_en_bit,	\
	    _pcw_reg, _pcwbits) {						\
		.id = _id,							\
		.name = _name,							\
		.reg = _reg,							\
		.pwr_reg = _pwr_reg,						\
		.en_mask = _en_mask,						\
		.flags = _flags,						\
		.rst_bar_mask = _rst_bar_mask,					\
		.fmax = MT6835_PLL_FMAX,					\
		.fmin = MT6835_PLL_FMIN,					\
		.pd_reg = _pd_reg,						\
		.pd_shift = _pd_shift,						\
		.tuner_reg = _tuner_reg,					\
		.tuner_en_reg = _tuner_en_reg,					\
		.tuner_en_bit = _tuner_en_bit,					\
		.pcw_reg = _pcw_reg,						\
		.pcwbits = _pcwbits,						\
		.pcwibits = MT6835_INTEGER_BITS,				\
	}

/* A PLL whose post-divider follows a frequency table. */
#define PLL_DIV(_id, _name, _reg, _pwr_reg, _en_mask, _flags,		\
		_rst_bar_mask, _pd_reg, _pd_shift, _tuner_reg,		\
		_tuner_en_reg, _tuner_en_bit, _pcw_reg, _pcwbits,	\
		_div_table) {						\
		.id = _id,							\
		.name = _name,							\
		.reg = _reg,							\
		.pwr_reg = _pwr_reg,						\
		.en_mask = _en_mask,						\
		.flags = _flags,						\
		.rst_bar_mask = _rst_bar_mask,					\
		.fmax = MT6835_PLL_FMAX,					\
		.fmin = MT6835_PLL_FMIN,					\
		.pd_reg = _pd_reg,						\
		.pd_shift = _pd_shift,						\
		.tuner_reg = _tuner_reg,					\
		.tuner_en_reg = _tuner_en_reg,					\
		.tuner_en_bit = _tuner_en_bit,					\
		.pcw_reg = _pcw_reg,						\
		.pcwbits = _pcwbits,						\
		.pcwibits = MT6835_INTEGER_BITS,				\
		.div_table = _div_table,					\
	}

/*
 * mfgpll (GPU) post-dividers by output frequency, as MediaTek's GPU driver
 * chooses them: the VCO stays well above its minimum, e.g. 790 MHz runs
 * from a 3160 MHz VCO divided by 4 rather than 1580 MHz divided by 2.
 */
static const struct mtk_pll_div_table mfgpll_div_table[] = {
	{ .div = 0, .freq = MT6835_PLL_FMAX },
	{ .div = 1, .freq = 1900000000 },
	{ .div = 2, .freq = 950000000 },
	{ .div = 3, .freq = 475000000 },
	{ .div = 4, .freq = 237500000 },
	{ } /* sentinel */
};

/*
 * armpll_ll, armpll_bl, ccipll, mainpll and mpll feed the CPUs, the
 * interconnect and DRAM: always on (PLL_AO).
 */
static const struct mtk_pll_data plls[] = {
	PLL(CLK_APMIXED_ARMPLL_LL, "armpll_ll", 0x208, 0x214, 0,
	    PLL_AO, 0, 0x20c, 24,
	    0, 0, 0, 0x20c, 22),
	PLL(CLK_APMIXED_ARMPLL_BL, "armpll_bl", 0x218, 0x224, 0,
	    PLL_AO, 0, 0x21c, 24,
	    0, 0, 0, 0x21c, 22),
	PLL(CLK_APMIXED_CCIPLL, "ccipll", 0x238, 0x244, 0,
	    PLL_AO, 0, 0x23c, 24,
	    0, 0, 0, 0x23c, 22),
	PLL(CLK_APMIXED_MAINPLL, "mainpll", 0x350, 0x35c, 0xff000000,
	    HAVE_RST_BAR | PLL_AO, BIT(23), 0x354, 24,
	    0, 0, 0, 0x354, 22),
	PLL(CLK_APMIXED_UNIVPLL, "univpll", 0x308, 0x314, 0xff000000,
	    HAVE_RST_BAR, BIT(23), 0x30c, 24,
	    0, 0, 0, 0x30c, 22),
	PLL(CLK_APMIXED_MSDCPLL, "msdcpll", 0x360, 0x36c, 0,
	    0, 0, 0x364, 24,
	    0, 0, 0, 0x364, 22),
	PLL(CLK_APMIXED_MMPLL, "mmpll", 0x3b0, 0x3bc, 0xff000000,
	    HAVE_RST_BAR, BIT(23), 0x3b4, 24,
	    0, 0, 0, 0x3b4, 22),
	PLL_DIV(CLK_APMIXED_MFGPLL, "mfgpll", 0x3c0, 0x3cc, 0,
		0, 0, 0x3c4, 24,
		0, 0, 0, 0x3c4, 22, mfgpll_div_table),
	PLL(CLK_APMIXED_TVDPLL, "tvdpll", 0x248, 0x254, 0,
	    0, 0, 0x24c, 24,
	    0, 0, 0, 0x24c, 22),
	PLL(CLK_APMIXED_APLL1, "apll1", 0x328, 0x338, 0,
	    0, 0, 0x32c, 24,
	    0x040, 0x00c, 0, 0x330, 32),
	PLL(CLK_APMIXED_APLL2, "apll2", 0x33c, 0x34c, 0,
	    0, 0, 0x340, 24,
	    0x044, 0x00c, 5, 0x344, 32),
	PLL(CLK_APMIXED_MPLL, "mpll", 0x390, 0x39c, 0,
	    PLL_AO, 0, 0x394, 24,
	    0, 0, 0, 0x394, 22),
	PLL(CLK_APMIXED_IMGPLL, "imgpll", 0x370, 0x37c, 0,
	    0, 0, 0x374, 24,
	    0, 0, 0, 0x374, 22),
};

static int clk_mt6835_apmixed_probe(struct platform_device *pdev)
{
	struct device_node *node = pdev->dev.of_node;
	struct clk_hw_onecell_data *clk_data;
	int r;

	clk_data = mtk_alloc_clk_data(ARRAY_SIZE(plls));
	if (!clk_data)
		return -ENOMEM;

	r = mtk_clk_register_plls(&pdev->dev, plls, ARRAY_SIZE(plls), clk_data);
	if (r)
		goto free_apmixed_data;

	r = of_clk_add_hw_provider(node, of_clk_hw_onecell_get, clk_data);
	if (r)
		goto unregister_plls;

	platform_set_drvdata(pdev, clk_data);

	return 0;

unregister_plls:
	mtk_clk_unregister_plls(plls, ARRAY_SIZE(plls), clk_data);
free_apmixed_data:
	mtk_free_clk_data(clk_data);
	return r;
}

static void clk_mt6835_apmixed_remove(struct platform_device *pdev)
{
	struct device_node *node = pdev->dev.of_node;
	struct clk_hw_onecell_data *clk_data = platform_get_drvdata(pdev);

	of_clk_del_provider(node);
	mtk_clk_unregister_plls(plls, ARRAY_SIZE(plls), clk_data);
	mtk_free_clk_data(clk_data);
}

static const struct of_device_id of_match_clk_mt6835_apmixed[] = {
	{ .compatible = "mediatek,mt6835-apmixedsys" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_apmixed);

static struct platform_driver clk_mt6835_apmixed_drv = {
	.probe = clk_mt6835_apmixed_probe,
	.remove = clk_mt6835_apmixed_remove,
	.driver = {
		.name = "clk-mt6835-apmixed",
		.of_match_table = of_match_clk_mt6835_apmixed,
	},
};
module_platform_driver(clk_mt6835_apmixed_drv);

MODULE_DESCRIPTION("MediaTek MT6835 apmixedsys clock controller driver");
MODULE_LICENSE("GPL");
