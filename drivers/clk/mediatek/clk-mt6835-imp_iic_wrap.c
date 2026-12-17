// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6835 imp_iic_wrap (I2C bus clock gates) clock controller.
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

static const struct mtk_gate_regs imp_iic_wrap_c_cg_regs = {
	.set_ofs = 0xe08,
	.clr_ofs = 0xe04,
	.sta_ofs = 0xe00,
};

#define GATE_IMP_IIC_WRAP_C(_id, _name, _parent, _shift)	\
	GATE_MTK(_id, _name, _parent, &imp_iic_wrap_c_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

static const struct mtk_gate imp_iic_wrap_c_clks[] = {
	GATE_IMP_IIC_WRAP_C(CLK_IMPC_AP_CLOCK_I2C10, "impc_ap_clock_i2c10", "i2c_ck", 0),
	GATE_IMP_IIC_WRAP_C(CLK_IMPC_AP_CLOCK_I2C11, "impc_ap_clock_i2c11", "i2c_ck", 1),
};

static const struct mtk_clk_desc imp_iic_wrap_c_desc = {
	.clks = imp_iic_wrap_c_clks,
	.num_clks = ARRAY_SIZE(imp_iic_wrap_c_clks),
};

static const struct mtk_gate_regs imp_iic_wrap_en_cg_regs = {
	.set_ofs = 0xe08,
	.clr_ofs = 0xe04,
	.sta_ofs = 0xe00,
};

#define GATE_IMP_IIC_WRAP_EN(_id, _name, _parent, _shift)	\
	GATE_MTK(_id, _name, _parent, &imp_iic_wrap_en_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

static const struct mtk_gate imp_iic_wrap_en_clks[] = {
	GATE_IMP_IIC_WRAP_EN(CLK_IMPEN_AP_CLOCK_I2C0, "impen_ap_clock_i2c0", "i2c_ck", 0),
	GATE_IMP_IIC_WRAP_EN(CLK_IMPEN_AP_CLOCK_I2C2, "impen_ap_clock_i2c2", "i2c_ck", 1),
	GATE_IMP_IIC_WRAP_EN(CLK_IMPEN_AP_CLOCK_I2C4, "impen_ap_clock_i2c4", "i2c_ck", 2),
	GATE_IMP_IIC_WRAP_EN(CLK_IMPEN_AP_CLOCK_I2C9, "impen_ap_clock_i2c9", "i2c_ck", 3),
};

static const struct mtk_clk_desc imp_iic_wrap_en_desc = {
	.clks = imp_iic_wrap_en_clks,
	.num_clks = ARRAY_SIZE(imp_iic_wrap_en_clks),
};

static const struct mtk_gate_regs imp_iic_wrap_s_cg_regs = {
	.set_ofs = 0xe08,
	.clr_ofs = 0xe04,
	.sta_ofs = 0xe00,
};

#define GATE_IMP_IIC_WRAP_S(_id, _name, _parent, _shift)	\
	GATE_MTK(_id, _name, _parent, &imp_iic_wrap_s_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

static const struct mtk_gate imp_iic_wrap_s_clks[] = {
	GATE_IMP_IIC_WRAP_S(CLK_IMPS_AP_CLOCK_I2C1, "imps_ap_clock_i2c1", "i2c_ck", 0),
	GATE_IMP_IIC_WRAP_S(CLK_IMPS_AP_CLOCK_I2C6, "imps_ap_clock_i2c6", "i2c_ck", 1),
	GATE_IMP_IIC_WRAP_S(CLK_IMPS_AP_CLOCK_I2C7, "imps_ap_clock_i2c7", "i2c_ck", 2),
	GATE_IMP_IIC_WRAP_S(CLK_IMPS_AP_CLOCK_I2C8, "imps_ap_clock_i2c8", "i2c_ck", 3),
};

static const struct mtk_clk_desc imp_iic_wrap_s_desc = {
	.clks = imp_iic_wrap_s_clks,
	.num_clks = ARRAY_SIZE(imp_iic_wrap_s_clks),
};

static const struct mtk_gate_regs imp_iic_wrap_ws_cg_regs = {
	.set_ofs = 0xe08,
	.clr_ofs = 0xe04,
	.sta_ofs = 0xe00,
};

#define GATE_IMP_IIC_WRAP_WS(_id, _name, _parent, _shift)	\
	GATE_MTK(_id, _name, _parent, &imp_iic_wrap_ws_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

static const struct mtk_gate imp_iic_wrap_ws_clks[] = {
	GATE_IMP_IIC_WRAP_WS(CLK_IMPWS_AP_CLOCK_I2C3, "impws_ap_clock_i2c3", "i2c_ck", 0),
	GATE_IMP_IIC_WRAP_WS(CLK_IMPWS_AP_CLOCK_I2C5, "impws_ap_clock_i2c5", "i2c_ck", 1),
};

static const struct mtk_clk_desc imp_iic_wrap_ws_desc = {
	.clks = imp_iic_wrap_ws_clks,
	.num_clks = ARRAY_SIZE(imp_iic_wrap_ws_clks),
};

static const struct of_device_id of_match_clk_mt6835_imp_iic_wrap[] = {
	{ .compatible = "mediatek,mt6835-imp-iic-wrap-c", .data = &imp_iic_wrap_c_desc },
	{ .compatible = "mediatek,mt6835-imp-iic-wrap-en", .data = &imp_iic_wrap_en_desc },
	{ .compatible = "mediatek,mt6835-imp-iic-wrap-s", .data = &imp_iic_wrap_s_desc },
	{ .compatible = "mediatek,mt6835-imp-iic-wrap-ws", .data = &imp_iic_wrap_ws_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_imp_iic_wrap);

static struct platform_driver clk_mt6835_imp_iic_wrap_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6835-imp_iic_wrap",
		.of_match_table = of_match_clk_mt6835_imp_iic_wrap,
	},
};
module_platform_driver(clk_mt6835_imp_iic_wrap_drv);

MODULE_DESCRIPTION("MediaTek MT6835 imp_iic_wrap clock controllers driver");
MODULE_LICENSE("GPL");
