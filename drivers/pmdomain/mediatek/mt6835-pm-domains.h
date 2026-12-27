/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Chuan-Wen Chen <chuan-wen.chen@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 */

#ifndef __SOC_MEDIATEK_MT6835_PM_DOMAINS_H
#define __SOC_MEDIATEK_MT6835_PM_DOMAINS_H

#include "mtk-pm-domains.h"
#include <dt-bindings/power/mediatek,mt6835-power.h>

/* INFRACFG_AO bus protection: SET, CLR and RDY (status) per group */
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_SET		0x0c14
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_CLR		0x0c18
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_RDY		0x0c1c

#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_ISP_DIP1	BIT(14)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_VDE0		BIT(20)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_VEN0		BIT(12)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_CAM_MAIN	(BIT(16) | BIT(26))
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_DISP		(BIT(0) | BIT(1) | BIT(18))

#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_SET		0x0c24
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_CLR		0x0c28
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_RDY		0x0c2c

#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_ISP_DIP1	BIT(7)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_ISP_IPE	BIT(8)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_VDE0		BIT(13)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_VEN0		BIT(12)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_CAM_MAIN	(BIT(9) | BIT(10))
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_DISP		(BIT(11) | BIT(14) | BIT(15))
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_MM_INFRA	GENMASK(3, 1)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_MM_INFRA_2ND	BIT(0)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_MM_PROC	BIT(6)
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_MM_PROC_2ND	(BIT(4) | BIT(5))

#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_2_SET		0x0c34
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_2_CLR		0x0c38
#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_2_RDY		0x0c3c

#define MT6835_TOP_AXI_PROT_EN_MMSYS_STA_2_ISP_IPE	BIT(2)

#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_SET	0x0c44
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_CLR	0x0c48
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_RDY	0x0c4c

#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_CONN	BIT(8)
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_MFG0	BIT(9)
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_MM_INFRA	GENMASK(16, 14)

#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_SET	0x0c54
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_CLR	0x0c58
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_RDY	0x0c5c

#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_MM_INFRA	BIT(11)
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_CONN	BIT(12)
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_MFG1	BIT(20)

#define MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_SET		0x0c64
#define MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_CLR		0x0c68
#define MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_RDY		0x0c6c

#define MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_MFG1	(BIT(18) | BIT(19))
#define MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_MM_INFRA	(BIT(20) | BIT(21))

#define MT6835_TOP_AXI_PROT_EN_PERISYS_STA_0_SET	0x0c84
#define MT6835_TOP_AXI_PROT_EN_PERISYS_STA_0_CLR	0x0c88
#define MT6835_TOP_AXI_PROT_EN_PERISYS_STA_0_RDY	0x0c8c

#define MT6835_TOP_AXI_PROT_EN_PERISYS_STA_0_UFS0	BIT(4)

#define MT6835_TOP_AXI_PROT_EN_MCU_STA_0_SET		0x0c94
#define MT6835_TOP_AXI_PROT_EN_MCU_STA_0_CLR		0x0c98
#define MT6835_TOP_AXI_PROT_EN_MCU_STA_0_RDY		0x0c9c

#define MT6835_TOP_AXI_PROT_EN_MCU_STA_0_CONN		BIT(1)
#define MT6835_TOP_AXI_PROT_EN_MCU_STA_0_CONN_2ND	BIT(0)

#define MT6835_TOP_AXI_PROT_EN_MD_STA_0_SET		0x0ca4
#define MT6835_TOP_AXI_PROT_EN_MD_STA_0_CLR		0x0ca8
#define MT6835_TOP_AXI_PROT_EN_MD_STA_0_RDY		0x0cac

#define MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG0		BIT(4)
#define MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG1		BIT(0)
#define MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG1_2ND	BIT(1)
#define MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG1_3RD	BIT(2)
#define MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG1_4TH	BIT(3)

/* VLPCFG bus protection */
#define MT6835_VLP_AXI_PROT_EN_SET			0x0214
#define MT6835_VLP_AXI_PROT_EN_CLR			0x0218
#define MT6835_VLP_AXI_PROT_EN_STA			0x0220

#define MT6835_VLP_AXI_PROT_EN_UFS0			BIT(5)
#define MT6835_VLP_AXI_PROT_EN_UFS0_2ND			BIT(6)
#define MT6835_VLP_AXI_PROT_EN_MM_PROC			(BIT(7) | BIT(8))
#define MT6835_VLP_AXI_PROT_EN_MM_PROC_2ND		(BIT(9) | BIT(10))

/* CAM_SUB0/CAM_SUB1 SMI bus protection (the enable register reads back) */
#define MT6835_SUBx_PROT_EN_SET				0x03c4
#define MT6835_SUBx_PROT_EN_CLR				0x03c8
#define MT6835_SUBx_PROT_EN_STA				0x03c0

#define MT6835_CAM_SUB1_PROT_EN_SMI_CAM_SUBA		BIT(1)
#define MT6835_CAM_SUB0_PROT_EN_SMI_CAM_SUBB		BIT(1)

/* camsys clock gates: a set status bit means the clock is stopped */
#define MT6835_CAMSYS_CG_SET				0x0004
#define MT6835_CAMSYS_CG_CLR				0x0008
#define MT6835_CAMSYS_CG_STA				0x0000
#define MT6835_CAMSYS_CG_LARB14				BIT(2)

/* Modem */
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_MD	BIT(9)
#define MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_MD	(BIT(23) | BIT(24))
#define MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_MD_2ND	BIT(21)
#define MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_MD_2ND	(BIT(16) | BIT(17))

/* EMI bus protection */
#define MT6835_EMI_AXI_PROT_EN_SET			0x0084
#define MT6835_EMI_AXI_PROT_EN_CLR			0x0088
#define MT6835_EMI_AXI_PROT_EN_STA			0x008c

#define MT6835_EMI_AXI_PROT_EN_MM_INFRA			(BIT(4) | BIT(5))

/* PWR_CON: power acknowledge bits (the PWR_STATUS registers are not used) */
#define MT6835_PWR_ACK					BIT(30)
#define MT6835_PWR_ACK_2ND				BIT(31)

#define MT6835_INFRA_PROT(_grp, _bits)					\
	BUS_PROT_WR_IGN(INFRA, (_bits),					\
			MT6835_TOP_AXI_PROT_EN_##_grp##_SET,		\
			MT6835_TOP_AXI_PROT_EN_##_grp##_CLR,		\
			MT6835_TOP_AXI_PROT_EN_##_grp##_RDY)

#define MT6835_VLP_PROT(_bits)						\
	BUS_PROT_WR_IGN(VLP, (_bits), MT6835_VLP_AXI_PROT_EN_SET,	\
			MT6835_VLP_AXI_PROT_EN_CLR,			\
			MT6835_VLP_AXI_PROT_EN_STA)

#define MT6835_SUBx_PROT(_hwip, _bits)					\
	BUS_PROT_WR_IGN(_hwip, (_bits), MT6835_SUBx_PROT_EN_SET,	\
			MT6835_SUBx_PROT_EN_CLR, MT6835_SUBx_PROT_EN_STA)

#define MT6835_EMI_PROT(_bits)						\
	BUS_PROT_WR_IGN(EMI, (_bits), MT6835_EMI_AXI_PROT_EN_SET,	\
			MT6835_EMI_AXI_PROT_EN_CLR,			\
			MT6835_EMI_AXI_PROT_EN_STA)

/* Every domain reports its state in its own PWR_CON register. */
#define MT6835_PWR_CON(_offs)						\
	.sta_mask = MT6835_PWR_ACK,					\
	.sta2nd_mask = MT6835_PWR_ACK_2ND,				\
	.ctl_offs = (_offs),						\
	.pwr_sta_offs = (_offs),					\
	.pwr_sta2nd_offs = (_offs)

static enum scpsys_bus_prot_block scpsys_bus_prot_blocks_mt6835[] = {
	BUS_PROT_BLOCK_INFRA,
	BUS_PROT_BLOCK_VLP,
	BUS_PROT_BLOCK_CAM_SUB1,
	BUS_PROT_BLOCK_CAM_SUB0,
	BUS_PROT_BLOCK_EMI,
	BUS_PROT_BLOCK_CAMSYS,
};

/*
 * The bootloader leaves ufs0, audio, disp, mm_infra and mm_proc powered; all
 * other domains start off and stay off until a consumer needs them.
 */
static const struct scpsys_domain_data scpsys_domain_data_mt6835[] = {
	/*
	 * The bootloader leaves the modem powered. Idle, it still requests the
	 * 26 MHz clock, DRAM and the infra bus, which keeps the SoC awake.
	 */
	[MT6835_POWER_DOMAIN_MD] = {
		.name = "md",
		MT6835_PWR_CON(0xe00),
		.sta2nd_mask = MT6835_PWR_ACK, /* has only the one ACK bit */
		.ext_buck_iso_offs = 0xf2c,
		.ext_buck_iso_mask = 0x3,
		.bp_cfg = {
			MT6835_INFRA_PROT(INFRASYS_STA_1, MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_MD),
			MT6835_INFRA_PROT(EMISYS_STA_0, MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_MD),
			MT6835_INFRA_PROT(INFRASYS_STA_1, MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_MD_2ND),
			MT6835_INFRA_PROT(EMISYS_STA_0, MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_MD_2ND),
		},
		.caps = MTK_SCPD_MODEM_PWRSEQ | MTK_SCPD_EXT_BUCK_ISO,
	},
	[MT6835_POWER_DOMAIN_CONN] = {
		.name = "conn",
		MT6835_PWR_CON(0xe04),
		.bp_cfg = {
			MT6835_INFRA_PROT(MCU_STA_0, MT6835_TOP_AXI_PROT_EN_MCU_STA_0_CONN),
			MT6835_INFRA_PROT(INFRASYS_STA_1, MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_CONN),
			MT6835_INFRA_PROT(MCU_STA_0, MT6835_TOP_AXI_PROT_EN_MCU_STA_0_CONN_2ND),
			MT6835_INFRA_PROT(INFRASYS_STA_0, MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_CONN),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_UFS0_DORMANT] = {
		.name = "ufs0-dormant",
		MT6835_PWR_CON(0xe10),
		.sram_pdn_bits = BIT(9),
		.sram_pdn_ack_bits = BIT(13),
		.bp_cfg = {
			MT6835_VLP_PROT(MT6835_VLP_AXI_PROT_EN_UFS0),
			MT6835_INFRA_PROT(PERISYS_STA_0, MT6835_TOP_AXI_PROT_EN_PERISYS_STA_0_UFS0),
			MT6835_VLP_PROT(MT6835_VLP_AXI_PROT_EN_UFS0_2ND),
		},
		.caps = MTK_SCPD_SRAM_ISO | MTK_SCPD_SRAM_PDN_INVERTED,
	},
	[MT6835_POWER_DOMAIN_AUDIO] = {
		.name = "audio",
		MT6835_PWR_CON(0xe14),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
	},
	[MT6835_POWER_DOMAIN_ISP_DIP1] = {
		.name = "isp-dip1",
		MT6835_PWR_CON(0xe28),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_INFRA_PROT(MMSYS_STA_0, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_ISP_DIP1),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_ISP_DIP1),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_ISP_IPE] = {
		.name = "isp-ipe",
		MT6835_PWR_CON(0xe2c),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_INFRA_PROT(MMSYS_STA_2, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_2_ISP_IPE),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_ISP_IPE),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_VDE0] = {
		.name = "vde0",
		MT6835_PWR_CON(0xe34),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_INFRA_PROT(MMSYS_STA_0, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_VDE0),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_VDE0),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_VEN0] = {
		.name = "ven0",
		MT6835_PWR_CON(0xe3c),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_INFRA_PROT(MMSYS_STA_0, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_VEN0),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_VEN0),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_CAM_MAIN] = {
		.name = "cam-main",
		MT6835_PWR_CON(0xe44),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_INFRA_PROT(MMSYS_STA_0, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_CAM_MAIN),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_CAM_MAIN),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_CAM_SUBA] = {
		.name = "cam-suba",
		MT6835_PWR_CON(0xe4c),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			/*
			 * CAM_SUB1 acknowledges the protection only while the
			 * larb14 clock runs. Its clock controller sits in this
			 * very domain, so it cannot be a clock of the domain:
			 * open the gate here before protecting the bus, and
			 * close it again once the bus is released.
			 */
			_BUS_PROT(CAMSYS, MT6835_CAMSYS_CG_LARB14,
				  MT6835_CAMSYS_CG_SET, MT6835_CAMSYS_CG_CLR,
				  MT6835_CAMSYS_CG_LARB14, MT6835_CAMSYS_CG_STA,
				  BUS_PROT_INVERTED),
			MT6835_SUBx_PROT(CAM_SUB1, MT6835_CAM_SUB1_PROT_EN_SMI_CAM_SUBA),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_CAM_SUBB] = {
		.name = "cam-subb",
		MT6835_PWR_CON(0xe50),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_SUBx_PROT(CAM_SUB0, MT6835_CAM_SUB0_PROT_EN_SMI_CAM_SUBB),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_DISP] = {
		.name = "disp",
		MT6835_PWR_CON(0xe64),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_INFRA_PROT(MMSYS_STA_0, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_0_DISP),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_DISP),
		},
		/*
		 * A power cycle switches the display larbs from the untranslated
		 * mode the bootloader leaves them in to IOMMU translation, which
		 * is the only mode the kernel can restore after suspend.
		 */
		.caps = MTK_SCPD_CYCLE_AT_INIT,
	},
	[MT6835_POWER_DOMAIN_MM_INFRA] = {
		.name = "mm-infra",
		MT6835_PWR_CON(0xe6c),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_MM_INFRA),
			MT6835_INFRA_PROT(INFRASYS_STA_1, MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_MM_INFRA),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_MM_INFRA_2ND),
			MT6835_INFRA_PROT(INFRASYS_STA_0, MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_MM_INFRA),
			MT6835_INFRA_PROT(EMISYS_STA_0, MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_MM_INFRA),
			MT6835_EMI_PROT(MT6835_EMI_AXI_PROT_EN_MM_INFRA),
		},
	},
	[MT6835_POWER_DOMAIN_MM_PROC_DORMANT] = {
		.name = "mm-proc-dormant",
		MT6835_PWR_CON(0xe70),
		.sram_pdn_bits = BIT(9),
		.sram_pdn_ack_bits = BIT(13),
		.bp_cfg = {
			MT6835_VLP_PROT(MT6835_VLP_AXI_PROT_EN_MM_PROC),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_MM_PROC),
			MT6835_VLP_PROT(MT6835_VLP_AXI_PROT_EN_MM_PROC_2ND),
			MT6835_INFRA_PROT(MMSYS_STA_1, MT6835_TOP_AXI_PROT_EN_MMSYS_STA_1_MM_PROC_2ND),
		},
		.caps = MTK_SCPD_SRAM_ISO | MTK_SCPD_SRAM_PDN_INVERTED | MTK_SCPD_ACTIVE_WAKEUP,
	},
	[MT6835_POWER_DOMAIN_MFG0_DORMANT] = {
		.name = "mfg0-dormant",
		MT6835_PWR_CON(0xeb8),
		.bp_cfg = {
			MT6835_INFRA_PROT(MD_STA_0, MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG0),
			MT6835_INFRA_PROT(INFRASYS_STA_0, MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_0_MFG0),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_MFG1] = {
		.name = "mfg1",
		MT6835_PWR_CON(0xebc),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_cfg = {
			MT6835_INFRA_PROT(MD_STA_0, MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG1),
			MT6835_INFRA_PROT(INFRASYS_STA_1, MT6835_TOP_AXI_PROT_EN_INFRASYS_STA_1_MFG1),
			MT6835_INFRA_PROT(MD_STA_0, MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG1_2ND),
			MT6835_INFRA_PROT(EMISYS_STA_0, MT6835_TOP_AXI_PROT_EN_EMISYS_STA_0_MFG1),
			MT6835_INFRA_PROT(MD_STA_0, MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG1_3RD),
			MT6835_INFRA_PROT(MD_STA_0, MT6835_TOP_AXI_PROT_EN_MD_STA_0_MFG1_4TH),
		},
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_MFG2] = {
		.name = "mfg2",
		MT6835_PWR_CON(0xec0),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT6835_POWER_DOMAIN_MFG3] = {
		.name = "mfg3",
		MT6835_PWR_CON(0xec4),
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_KEEP_DEFAULT_OFF,
	},
};

static const struct scpsys_soc_data mt6835_scpsys_data = {
	.domains_data = scpsys_domain_data_mt6835,
	.num_domains = ARRAY_SIZE(scpsys_domain_data_mt6835),
	.bus_prot_blocks = scpsys_bus_prot_blocks_mt6835,
	.num_bus_prot_blocks = ARRAY_SIZE(scpsys_bus_prot_blocks_mt6835),
	.type = SCPSYS_MTCMOS_TYPE_DIRECT_CTL,
};

#endif /* __SOC_MEDIATEK_MT6835_PM_DOMAINS_H */
