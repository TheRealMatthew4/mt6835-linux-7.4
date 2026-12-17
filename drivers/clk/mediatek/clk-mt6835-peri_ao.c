// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6835 pericfg_ao clock controller.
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

static const struct mtk_gate_regs perao0_cg_regs = {
	.set_ofs = 0x028,
	.clr_ofs = 0x02c,
	.sta_ofs = 0x010,
};

static const struct mtk_gate_regs perao1_cg_regs = {
	.set_ofs = 0x030,
	.clr_ofs = 0x034,
	.sta_ofs = 0x014,
};

static const struct mtk_gate_regs perao2_cg_regs = {
	.set_ofs = 0x038,
	.clr_ofs = 0x03c,
	.sta_ofs = 0x018,
};

#define GATE_PERAO0(_id, _name, _parent, _shift)			\
	GATE_MTK(_id, _name, _parent, &perao0_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

#define GATE_PERAO1(_id, _name, _parent, _shift)			\
	GATE_MTK(_id, _name, _parent, &perao1_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

#define GATE_PERAO2(_id, _name, _parent, _shift)			\
	GATE_MTK(_id, _name, _parent, &perao2_cg_regs, _shift,	\
		 &mtk_clk_gate_ops_setclr)

static const struct mtk_gate peri_ao_clks[] = {
	GATE_PERAO0(CLK_PERAO_UART0, "peraop_uart0", "uart_ck", 0),
	GATE_PERAO0(CLK_PERAO_UART1, "peraop_uart1", "uart_ck", 1),
	GATE_PERAO0(CLK_PERAO_PWM_HCLK, "peraop_pwm_hclk", "axip_ck", 3),
	GATE_PERAO0(CLK_PERAO_PWM_BCLK, "peraop_pwm_bclk", "uart_ck", 4),
	GATE_PERAO0(CLK_PERAO_PWM_FBCLK1, "peraop_pwm_fbclk1", "uart_ck", 5),
	GATE_PERAO0(CLK_PERAO_PWM_FBCLK2, "peraop_pwm_fbclk2", "uart_ck", 6),
	GATE_PERAO0(CLK_PERAO_PWM_FBCLK3, "peraop_pwm_fbclk3", "uart_ck", 7),
	GATE_PERAO0(CLK_PERAO_PWM_FBCLK4, "peraop_pwm_fbclk4", "uart_ck", 8),
	GATE_PERAO0(CLK_PERAO_BTIF_BCLK, "peraop_btif_bclk", "uart_ck", 9),
	GATE_PERAO0(CLK_PERAO_DISP_PWM0, "peraop_disp_pwm0", "disp_pwm_ck", 10),
	GATE_PERAO0(CLK_PERAO_SPI0_BCLK, "peraop_spi0_bclk", "spi_ck", 11),
	GATE_PERAO0(CLK_PERAO_SPI1_BCLK, "peraop_spi1_bclk", "spi_ck", 12),
	GATE_PERAO0(CLK_PERAO_SPI2_BCLK, "peraop_spi2_bclk", "spi_ck", 13),
	GATE_PERAO0(CLK_PERAO_SPI3_BCLK, "peraop_spi3_bclk", "spi_ck", 14),
	GATE_PERAO0(CLK_PERAO_SPI4_BCLK, "peraop_spi4_bclk", "spi_ck", 15),
	GATE_PERAO0(CLK_PERAO_SPI5_BCLK, "peraop_spi5_bclk", "spi_ck", 16),
	GATE_PERAO0(CLK_PERAO_SPI6_BCLK, "peraop_spi6_bclk", "spi_ck", 17),
	GATE_PERAO0(CLK_PERAO_SPI7_BCLK, "peraop_spi7_bclk", "spi_ck", 18),
	GATE_PERAO0(CLK_PERAO_APDMA, "peraop_apdma", "axip_ck", 28),
	GATE_PERAO0(CLK_PERAO_USB_FRMCNT, "peraop_usb_frmcnt", "ssusb_fmcnt_ck", 31),
	GATE_PERAO1(CLK_PERAO_USB_SYS, "peraop_usb_sys", "usb_ck", 1),
	GATE_PERAO1(CLK_PERAO_USB_XHCI, "peraop_usb_xhci", "ssusb_xhci_ck", 2),
	GATE_PERAO1(CLK_PERAO_MSDC1_SRC, "peraop_msdc1_src", "msdc30_1_ck", 5),
	GATE_PERAO1(CLK_PERAO_MSDC1_HCLK, "peraop_msdc1_hclk", "axip_ck", 6),
	GATE_PERAO1(CLK_PERAO_MSDC0_SRC, "peraop_msdc0_src", "msdc50_0_ck", 18),
	GATE_PERAO1(CLK_PERAO_MSDC0_HCLK, "peraop_msdc0_hclk", "msdc5hclk_ck", 19),
	GATE_PERAO1(CLK_PERAO_MSDC0_AES, "peraop_msdc0_aes", "aes_msdcfde_ck", 20),
	GATE_PERAO1(CLK_PERAO_MSDC0_XCLK, "peraop_msdc0_xclk", "axip_ck", 21),
	GATE_PERAO1(CLK_PERAO_MSDC0_HCLK_WRAP, "peraop_msdc0_h_wrap", "axip_ck", 22),
	GATE_PERAO1(CLK_PERAO_NFIECC_BCLK, "peraop_nfiecc_bclk", "nfi1x_ck", 27),
	GATE_PERAO1(CLK_PERAO_NFI_BCLK, "peraop_nfi_bclk", "nfi1x_ck", 28),
	GATE_PERAO1(CLK_PERAO_NFI_HCLK, "peraop_nfi_hclk", "axip_ck", 29),
	GATE_PERAO1(CLK_PERAO_AUXADC_BCLK_AP, "auxadc_bclk_ap", "f26m_ck", 30),
	GATE_PERAO1(CLK_PERAO_AUXADC_BCLK_MD, "auxadc_bclk_md", "f26m_ck", 31),
	GATE_PERAO2(CLK_PERAO_AUDIO_SLV_CKP, "perao_audio_slv_ckp", "axip_ck", 0),
	GATE_PERAO2(CLK_PERAO_AUDIO_MST_CKP, "perao_audio_mst_ckp", "axip_ck", 1),
	GATE_PERAO2(CLK_PERAO_INTBUS_CKP, "perao_intbus_ckp", "aud_intbus_ck", 2),
};

static const struct mtk_clk_desc peri_ao_desc = {
	.clks = peri_ao_clks,
	.num_clks = ARRAY_SIZE(peri_ao_clks),
};

static const struct of_device_id of_match_clk_mt6835_peri_ao[] = {
	{ .compatible = "mediatek,mt6835-pericfg-ao", .data = &peri_ao_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_peri_ao);

static struct platform_driver clk_mt6835_peri_ao_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6835-peri-ao",
		.of_match_table = of_match_clk_mt6835_peri_ao,
	},
};
module_platform_driver(clk_mt6835_peri_ao_drv);

MODULE_DESCRIPTION("MediaTek MT6835 pericfg_ao clock controller driver");
MODULE_LICENSE("GPL");
