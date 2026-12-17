/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2022 MediaTek Inc.
 * Author: Shang-ming Huang <shang-ming.huang@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6377 PMIC audio codec
 *
 * The MT6377 registers are eight bits wide; multi-bit fields never cross a
 * register boundary.
 */

#ifndef _MT6377_H_
#define _MT6377_H_

#include <linux/bits.h>

struct snd_soc_component;

/* Audio pads: Schmitt trigger, drive strength, direction and function */
#define MT6377_SMT_CON1				0x0026
#define MT6377_SMT_CON2				0x0027
#define MT6377_DRV_CON4				0x002c
#define MT6377_DRV_CON5				0x002d
#define MT6377_DRV_CON6				0x002e
#define MT6377_DRV_CON7				0x002f
#define MT6377_DRV_CON8				0x0030
#define MT6377_GPIO_DIR1			0x008b
#define MT6377_GPIO_MODE4_SET			0x00c8
#define MT6377_GPIO_MODE4_CLR			0x00c9
#define MT6377_GPIO_MODE5_SET			0x00cb
#define MT6377_GPIO_MODE5_CLR			0x00cc
#define MT6377_GPIO_MODE7_SET			0x00d1
#define MT6377_GPIO_MODE7_CLR			0x00d2

/* Clock buffer: audio 26 MHz output enable */
#define MT6377_DCXO_CW12			0x07a9
#define RG_XO_AUDIO_EN_M			BIT(5)

/* Audio top: clock gating */
#define MT6377_AUD_TOP_CKPDN_CON0		0x230c
#define RG_AUDNCP_CK_PDN_SFT			6
#define RG_ZCD13M_CK_PDN_SFT			5
#define RG_AUDIF_CK_PDN_SFT			2
#define RG_AUD_CK_PDN_SFT			1
#define RG_ACCDET_CK_PDN			BIT(0)

/* Audio top: resets */
#define MT6377_AUD_TOP_RST_CON0			0x2319
#define RG_ACCDET_RST				BIT(1)

/* Audio top: interrupt status, write 1 to clear */
#define MT6377_AUD_TOP_INT_STATUS0		0x2323
#define RG_INT_STATUS_ACCDET_EINT0		BIT(2)
#define RG_INT_STATUS_ACCDET			BIT(1)

/* Audio digital */
#define MT6377_AFE_UL_DL_CON0			0x2388
#define AFE_ON_SFT				0

#define MT6377_AFE_DL_SRC2_CON0			0x2389
#define DL_2_SRC_ON_TMP_CTL_PRE_SFT		0

#define MT6377_AFE_UL_SRC_CON0			0x238a
#define MT6377_AFE_UL_SRC_CON1			0x238b
#define UL_SDM_3_LEVEL_CTL_SFT			1
#define UL_SRC_ON_TMP_CTL_SFT			0

#define MT6377_AFE_ADDA6_L_SRC_CON0		0x238c
#define MT6377_AFE_ADDA6_UL_SRC_CON1		0x238d
#define ADDA6_UL_SDM_3_LEVEL_CTL_SFT		1
#define ADDA6_UL_SRC_ON_TMP_CTL_SFT		0

/* in both UL_SRC_CON0 and ADDA6_L_SRC_CON0 */
#define DMIC_TWO_WIRE				0x80
#define DMIC_ONE_WIRE				0x04
/* in both UL_SRC_CON1 and ADDA6_UL_SRC_CON1: DMIC rate and loopback */
#define UL_SRC_DMIC_CFG_MASK			0xf4

#define MT6377_AFE_TOP_CON0			0x238e
#define ADDA6_UL_SINE_ON_SFT			3
#define UL_SINE_ON_SFT				1
#define DL_SINE_ON_SFT				0

#define MT6377_AUDIO_TOP_CON0			0x238f
#define PDN_AFE_CTL_SFT				7
#define PDN_DAC_CTL_SFT				6
#define PDN_ADC_CTL_SFT				5
#define PDN_ADDA6_ADC_CTL_SFT			4
#define PWR_CLK_DIS_CTL_SFT			2
#define PDN_AFE_TESTMODEL_CTL_SFT		1
#define PDN_AFE_DL_PREDIST_CTL_SFT		0

#define MT6377_AFUNC_AUD_CON0			0x2392
#define MT6377_AFUNC_AUD_CON1			0x2393
#define MT6377_AFUNC_AUD_CON4			0x2396
#define CCI_AFIFO_CLK_PWDB_SFT			1
#define CCI_AFIFO_CLK_PWDB_MASK_SFT		BIT(1)

#define MT6377_AFE_ADDA_MTKAIF_CFG0		0x23bc
#define RG_MTKAIF_TXIF_PROTOCOL2		BIT(4)
#define MT6377_AFE_ADDA_MTKAIF_CFG1		0x23bd
#define RG_ADDA6_MTKAIF_TXIF_PROTOCOL2		BIT(1)

#define MT6377_AFE_SGEN_CFG0			0x23c8
#define SGEN_DAC_EN_CTL_SFT			7
#define SGEN_MUTE_SW_CTL_SFT			6
#define SGEN_SDM_MUTE_MASK_SFT			GENMASK(5, 2)
#define MT6377_AFE_SGEN_CFG1			0x23c9
#define MT6377_AFE_SGEN_CFG2			0x23ca

#define MT6377_AFE_DCCLK_CFG0			0x23cd
#define DCCLK_CFG0_MASK				0xf7
#define MT6377_AFE_DCCLK_CFG1			0x23ce
#define MT6377_AFE_DCCLK_CFG2			0x23cf

#define MT6377_AUDIO_DIG_CFG0			0x23d0
#define MT6377_AUDIO_DIG_CFG1			0x23d1
#define MT6377_AUDIO_DIG_CFG2			0x23d2
/* in each of AUDIO_DIG_CFG0..2, for MISO0..2 */
#define RG_AUD_PAD_TOP_DAT_MISO_LOOPBACK	BIT(7)
#define RG_AUD_PAD_TOP_PHASE_MODE_MASK_SFT	GENMASK(6, 0)

#define MT6377_AFE_AUD_PAD_TOP			0x23d3
#define RG_AUD_PAD_TOP_TX_FIFO_RSP_1		(0x1 << 4)
#define RG_AUD_PAD_TOP_MTKAIF_CLK_PROTOCOL2	BIT(1)
#define RG_AUD_PAD_TOP_TX_FIFO_ON		BIT(0)

#define MT6377_AFE_DL_NLE_CFG			0x23d7
#define NLE_RCH_HPGAIN_SEL			BIT(5)
#define NLE_LCH_HPGAIN_SEL			BIT(2)

#define MT6377_AFE_MIC_ARRAY_CFG0		0x23db
#define RG_DMIC_ADC1_SOURCE_SEL_SFT		4
#define RG_DMIC_ADC2_SOURCE_SEL_SFT		2
#define RG_DMIC_ADC3_SOURCE_SEL_SFT		0

#define MT6377_AFE_MTKAIF_MUX_CFG0		0x23de
#define RG_ADDA_CH2_SEL_SFT			2
#define RG_ADDA_CH1_SEL_SFT			0
#define MT6377_AFE_MTKAIF_MUX_CFG1		0x23df
#define RG_ADDA6_CH1_SEL_SFT			0

/* Charge pump clock */
#define MT6377_AUDNCP_CLKDIV_CON0		0x248d
#define RG_DIVCKS_CHG				BIT(0)
#define MT6377_AUDNCP_CLKDIV_CON1		0x248e
#define RG_DIVCKS_ON				BIT(0)
#define MT6377_AUDNCP_CLKDIV_CON2		0x248f
#define MT6377_AUDNCP_CLKDIV_CON3		0x2490
#define RG_DIVCKS_PWD_NCP			BIT(0)
#define MT6377_AUDNCP_CLKDIV_CON4		0x2491
#define RG_DIVCKS_PWD_NCP_ST_SEL_MASK_SFT	GENMASK(1, 0)

/* Audio encoder (uplink) analog */
#define MT6377_AUDENC_ANA_CON0			0x2508
#define MT6377_AUDENC_ANA_CON2			0x250a
/* in both AUDENC_ANA_CON0 (left) and AUDENC_ANA_CON2 (right) */
#define RG_AUDPREAMPINPUTSEL_SFT		6
#define RG_AUDPREAMPINPUTSEL_MASK_SFT		GENMASK(7, 6)
#define RG_AUDPREAMPDCPRECHARGE			BIT(2)
#define RG_AUDPREAMPDCCEN			BIT(1)
#define RG_AUDPREAMPON_SFT			0

#define MT6377_AUDENC_ANA_CON1			0x2509
#define MT6377_AUDENC_ANA_CON3			0x250b
/* in both AUDENC_ANA_CON1 (left) and AUDENC_ANA_CON3 (right) */
#define RG_AUDADCINPUTSEL_SFT			5
#define RG_AUDADCPWRUP_SFT			4
#define RG_AUDADCPWRUP				BIT(4)
#define RG_AUDPREAMPGAIN_SFT			0
#define RG_AUDPREAMPGAIN_MASK_SFT		GENMASK(2, 0)

#define MT6377_AUDENC_ANA_CON6			0x250e
#define RG_AUDADCCLKSOURCE_MASK_SFT		GENMASK(3, 2)
#define RG_AUDADCCLKSEL				BIT(1)

#define MT6377_AUDENC_ANA_CON10			0x2512
#define MT6377_AUDENC_ANA_CON11			0x2513
/* in both AUDENC_ANA_CON10 (left) and AUDENC_ANA_CON11 (right) */
#define RG_AUDRCTUNE_MASK			GENMASK(4, 0)

#define MT6377_AUDENC_ANA_CON12			0x2514
#define RG_CLKSQ_IN_SEL_TEST			BIT(1)
#define RG_CLKSQ_EN_SFT				0
#define RG_CLKSQ_EN				BIT(0)

#define MT6377_AUDENC_ANA_CON15			0x2517
#define RG_AUDDIGMICEN_SFT			0

#define MT6377_AUDENC_ANA_CON17			0x2519
#define RG_AUDMICBIAS0VREF_SFT			4
#define RG_AUDMICBIAS0VREF_MASK_SFT		GENMASK(6, 4)
#define MIC_BIAS_1P9				0x2
#define RG_AUDMICBIAS0LOWPEN			BIT(2)
#define RG_AUDPWDBMICBIAS0_SFT			0

/* DC coupling switches of micbias 0: AIN2 in bits 6:4, AIN0 in bits 2:0 */
#define MT6377_AUDENC_ANA_CON18			0x251a
#define RG_AUDMICBIAS0DCSW2_SFT			4
#define RG_AUDMICBIAS0DCSW0_SFT			0
#define MICBIAS_DCSW_ECM_DIFF			0x7
#define MICBIAS_DCSW_ECM_SINGLE			0x1

#define MT6377_AUDENC_ANA_CON19			0x251b
#define RG_AUDMICBIAS1VREF_SFT			4
#define RG_AUDMICBIAS1VREF_MASK_SFT		GENMASK(6, 4)
#define RG_AUDMICBIAS1LOWPEN			BIT(2)
#define RG_AUDPWDBMICBIAS1_SFT			0

#define MT6377_AUDENC_ANA_CON20			0x251c
#define RG_AUDMICBIAS1DCSW1PEN			BIT(0)

/* Accessory detection analog front end */
#define MT6377_AUDENC_ANA_CON21			0x251d
#define RG_AUDACCDETVIN1PULLLOW			BIT(2)
#define RG_AUDACCDETMICBIAS1PULLLOW		BIT(1)
#define RG_AUDACCDETMICBIAS0PULLLOW		BIT(0)

#define MT6377_AUDENC_ANA_CON22			0x251e
#define RG_EINT0HIRENB				BIT(4)
#define RG_EINT0CONFIGACCDET			BIT(3)

#define MT6377_AUDENC_ANA_CON23			0x251f
#define RG_EINTCOMPVTH_SFT			4
#define RG_EINTCOMPVTH_MASK_SFT			GENMASK(7, 4)

#define MT6377_AUDENC_ANA_CON24			0x2520
#define RG_ANALOGFDEN				BIT(4)

#define MT6377_AUDENC_ANA_CON25			0x2521
#define RG_EINT0EN				BIT(2)

/* RG_ACCDETSPARE, low and high byte */
#define MT6377_AUDENC_ANA_CON31			0x2527
#define RG_ACCDETSPARE_EINT_CUR_MASK_SFT	GENMASK(1, 0)
#define MT6377_AUDENC_ANA_CON32			0x2528
#define RG_ACCDETSPARE_ACC_MODE_MASK_SFT	GENMASK(4, 3)
#define RG_ACCDETSPARE_ESD_SW			BIT(0)

/* Audio decoder (downlink) analog */
#define MT6377_AUDDEC_ANA_CON0			0x2588
#define RG_AUDHP_PWRUP_MASK_SFT			GENMASK(7, 4)
#define RG_AUDHP_PWRUP_IBIAS			GENMASK(7, 6)
#define RG_AUDHP_PWRUP_ALL			GENMASK(7, 4)
#define RG_AUDHP_PWRUP_CORE_MASK_SFT		GENMASK(5, 4)
/* each DAC channel has a VAUDP15 and a VA28 power-up bit */
#define RG_AUDDACL_PWRUP			(BIT(3) | BIT(0))
#define RG_AUDDACR_PWRUP			(BIT(2) | BIT(1))

#define MT6377_AUDDEC_ANA_CON1			0x2589
#define RG_AUDHPRSCDISABLE			BIT(5)
#define RG_AUDHPLSCDISABLE			BIT(4)
#define RG_AUDHPRMUXINPUTSEL_SFT		2
#define RG_AUDHPRMUXINPUTSEL_MASK_SFT		GENMASK(3, 2)
#define RG_AUDHPLMUXINPUTSEL_SFT		0
#define RG_AUDHPLMUXINPUTSEL_MASK_SFT		GENMASK(1, 0)
#define RG_AUDHPMUXINPUTSEL_MASK_SFT		GENMASK(3, 0)
/* HPL/HPR input selection */
#define HP_MUX_SEL_LOL				0x1
#define HP_MUX_SEL_DAC				0x2
#define HP_MUX_SEL_HS				0x3

/*
 * HP output stage controls: main output enable (bits 1:0), aux output
 * enable (bits 3:2), aux feedback switch (bits 5:4) and main-to-aux short
 * (bits 7:6), each for left and right.
 */
#define MT6377_AUDDEC_ANA_CON2			0x258a
#define RG_AUDHPOUTPWRUP_MASK_SFT		GENMASK(1, 0)
#define RG_AUDHPOUTAUXPWRUP_MASK_SFT		GENMASK(3, 2)
#define RG_HPAUXFBRSW_EN_MASK_SFT		GENMASK(5, 4)
#define RG_HPSHORT2HPAUX_EN_MASK_SFT		GENMASK(7, 6)

#define MT6377_AUDDEC_ANA_CON3			0x258b
#define RG_HPROUTSTGCTRL_SFT			4
#define RG_HPLOUTSTGCTRL_SFT			0
#define RG_HPOUTSTGCTRL_MASK_SFT		(GENMASK(6, 4) | GENMASK(2, 0))

#define MT6377_AUDDEC_ANA_CON4			0x258c

#define MT6377_AUDDEC_ANA_CON5			0x258d
#define RG_HPPSHORT2VCM				BIT(1)
#define RG_AUDREFN_DERES_EN			BIT(0)

/* bit 6: release of the HP common-mode feedback reset */
#define MT6377_AUDDEC_ANA_CON8			0x2590
#define RG_HPCMFB_RSTB				BIT(6)

#define MT6377_AUDDEC_ANA_CON10			0x2592
#define RG_HSOUTPUTSTBENH			BIT(7)
#define RG_AUDHSSCDISABLE			BIT(4)
#define RG_AUDHSMUXINPUTSEL_SFT			2
#define RG_AUDHSMUXINPUTSEL_MASK_SFT		GENMASK(3, 2)
#define RG_AUDHSPWRUP_IBIAS			BIT(1)
#define RG_AUDHSPWRUP				BIT(0)
/* HS input selection */
#define HS_MUX_SEL_DACL				0x2

#define MT6377_AUDDEC_ANA_CON12			0x2594
#define RG_AUDLOLSCDISABLE			BIT(4)
#define RG_AUDLOLMUXINPUTSEL_SFT		2
#define RG_AUDLOLMUXINPUTSEL_MASK_SFT		GENMASK(3, 2)
#define RG_AUDLOLPWRUP_IBIAS			BIT(1)
#define RG_AUDLOLPWRUP				BIT(0)
/* LOL input selection */
#define LO_MUX_SEL_DACR				0x1
#define LO_MUX_SEL_DACL				0x2

#define MT6377_AUDDEC_ANA_CON13			0x2595
#define RG_LOOUTPUTSTBENH			BIT(0)

/* bit 0: low-noise mode of the audio DAC */
#define MT6377_AUDDEC_ANA_CON16			0x2598
#define RG_AUDDAC_LOW_NOISE			BIT(0)

/*
 * HP loop controls: aux feedback loop gain (bits 7:4), aux common-mode
 * feedback (bits 3:2) and main common-mode feedback (bit 1).
 */
#define MT6377_AUDDEC_ANA_CON17			0x2599
#define HP_AUX_FB_GAIN_SFT			4
#define HP_AUX_FB_GAIN_MASK_SFT			GENMASK(7, 4)
#define HP_CMFB_MASK_SFT			GENMASK(3, 0)
#define HP_CMFB_AUX				GENMASK(3, 2)
#define HP_CMFB_MAIN				BIT(1)
/* CMFB resistor bulk mode and HP de-gain */
#define MT6377_AUDDEC_ANA_CON18			0x259a
/* HS/LO compensation capacitor size */
#define MT6377_AUDDEC_ANA_CON19			0x259b

#define MT6377_AUDDEC_ANA_CON20			0x259c
#define RG_AUDZCDMUXSEL_SFT			0
#define RG_AUDZCDMUXSEL_MASK_SFT		GENMASK(2, 0)
/* zero-crossing detector input selection */
#define ZCD_MUX_SEL_LO				0x0
#define ZCD_MUX_SEL_HP				0x1
#define ZCD_MUX_SEL_HS				0x2
#define ZCD_MUX_SEL_OFF				0x4

#define MT6377_AUDDEC_ANA_CON21			0x259d
#define DRBIAS_HS_SFT				4
#define DRBIAS_HS_MASK_SFT			GENMASK(6, 4)
#define DRBIAS_HP_SFT				0
#define DRBIAS_HP_MASK_SFT			GENMASK(2, 0)

#define MT6377_AUDDEC_ANA_CON22			0x259e
#define RG_AUDIBIASPWRDN_SFT			4
#define DRBIAS_LO_SFT				0
#define DRBIAS_LO_MASK_SFT			GENMASK(2, 0)
/* output driver bias currents */
#define DRBIAS_6UA				0x2

/* output stage bias currents: ZCD (7:6), LO (5:4), HS (3:2), HP (1:0) */
#define MT6377_AUDDEC_ANA_CON23			0x259f
#define IBIAS_ZCD_SFT				6
#define IBIAS_LO_SFT				4
#define IBIAS_HS_SFT				2
#define IBIAS_HP_SFT				0
#define IBIAS_ZCD_4UA				0x1
#define IBIAS_5UA				0x1

#define MT6377_AUDDEC_ANA_CON24			0x25a0
#define RG_RSTB_ENCODER				BIT(5)
#define RG_AUDGLB_PWRDN_SFT			4
#define RG_AUDGLB_PWRDN				BIT(4)
#define RG_RSTB_DECODER				BIT(0)

#define MT6377_AUDDEC_ANA_CON25			0x25a1
#define RG_LCLDO_REMOTE_SENSE_SFT		6
#define RG_LCLDO_EN_SFT				4
#define RG_HCLDO_REMOTE_SENSE_SFT		2
#define RG_HCLDO_EN_SFT				0

#define MT6377_AUDDEC_ANA_CON26			0x25a2
#define RG_VA28REFGEN_EN			BIT(5)
#define RG_VA33REFGEN_EN_SFT			4
#define RG_LCLDO_ENC_REMOTE_SENSE		BIT(2)
#define RG_LCLDO_ENC_EN				BIT(0)

#define MT6377_AUDDEC_ANA_CON27			0x25a3
#define RG_NVREG_EN_SFT				0

/* Zero-crossing detector and output gains */
#define MT6377_ZCD_CON0				0x2608
#define RG_AUDZCDTIMEOUTMODESEL			BIT(6)
#define RG_AUDZCDGAINSTEPSIZE_MASK_SFT		GENMASK(5, 4)
#define RG_AUDZCDGAINSTEPTIME_SFT		1
#define RG_AUDZCDGAINSTEPTIME_MASK_SFT		GENMASK(3, 1)
#define RG_AUDZCDENABLE				BIT(0)
#define MT6377_ZCD_CON1				0x2609	/* LOL gain */
#define MT6377_ZCD_CON2				0x260a	/* LOR gain */
#define MT6377_ZCD_CON3				0x260b	/* HPL gain */
#define MT6377_ZCD_CON4				0x260c	/* HPR gain */
#define MT6377_ZCD_CON5				0x260d	/* HS gain */

/*
 * Output gains, in 1 dB steps from +8 dB (0) down to -10 dB (18); 31 is
 * -40 dB, used as mute.
 */
#define DL_GAIN_0DB				8
#define DL_GAIN_N_10DB				18
#define DL_GAIN_N_40DB				0x1f

/*
 * Accessory detection (ACCDET). 16-bit quantities are split over two
 * consecutive registers, low byte first.
 */
#define MT6377_ACCDET_CON2			0x268a
#define ACCDET_EINT0_INVERTER_SW_EN		BIT(6)
#define ACCDET_SEQ_INIT				BIT(1)
#define ACCDET_SW_EN				BIT(0)

#define MT6377_ACCDET_CON3			0x268b
#define ACCDET_EINT_M_DETECT_EN			BIT(4)
#define ACCDET_EINT0_M_SW_EN			BIT(2)

/* clock gating of the analog blocks by the detection PWM */
#define MT6377_ACCDET_CON4			0x268c
#define ACCDET_EINT_CTURBO_PWM_EN		BIT(6)
#define ACCDET_EINT_CMPMEN_PWM_EN		BIT(5)
#define ACCDET_MBIAS_PWM_EN			BIT(2)
#define ACCDET_VTH_PWM_EN			BIT(1)
#define ACCDET_CMP_PWM_EN			BIT(0)

#define MT6377_ACCDET_PWM_WIDTH			0x268e	/* CON6, CON7 */
#define MT6377_ACCDET_PWM_THRESH		0x2690	/* CON8, CON9 */
#define MT6377_ACCDET_CON10			0x2692	/* rise delay 7:0 */
#define MT6377_ACCDET_CON11			0x2693
#define ACCDET_FALL_DELAY			BIT(7)
#define ACCDET_RISE_DELAY_H_MASK_SFT		GENMASK(6, 0)

#define MT6377_ACCDET_CON12			0x2694
#define ACCDET_EINT_CMPMEN_PWM_WIDTH_SFT	4
#define ACCDET_EINT_CMPMEN_PWM_THRESH_SFT	0

#define MT6377_ACCDET_DEBOUNCE0			0x2697	/* CON15, CON16 */
#define MT6377_ACCDET_DEBOUNCE1			0x2699	/* CON17, CON18 */
#define MT6377_ACCDET_DEBOUNCE3			0x269d	/* CON21, CON22 */
#define MT6377_ACCDET_AUXADC_TIME_DIG		0x269f	/* CON23, CON24 */

#define MT6377_ACCDET_CON27			0x26a3
#define ACCDET_EINT_DEBOUNCE1_MASK_SFT		GENMASK(7, 4)
#define ACCDET_EINT_DEBOUNCE0_MASK_SFT		GENMASK(3, 0)
#define MT6377_ACCDET_CON28			0x26a4
#define ACCDET_EINT_DEBOUNCE3_MASK_SFT		GENMASK(7, 4)
#define MT6377_ACCDET_CON29			0x26a5
#define ACCDET_EINT_INVERTER_DEBOUNCE_MASK_SFT	GENMASK(3, 0)

#define MT6377_ACCDET_CON33			0x26a9
#define ACCDET_EINT1_IRQ			BIT(3)
#define ACCDET_EINT0_IRQ			BIT(2)
#define ACCDET_IRQ				BIT(0)

#define MT6377_ACCDET_CON34			0x26aa
#define ACCDET_EINT0_IRQ_CLR			BIT(2)
#define ACCDET_IRQ_CLR				BIT(0)

/* "stable" overrides of the EINT0 analog enable signals */
#define MT6377_ACCDET_CON35			0x26ab
#define ACCDET_EINT0_CEN_STABLE			BIT(5)
#define ACCDET_EINT0_CMPMEN_STABLE		BIT(3)
#define ACCDET_EINT0_CMPEN_STABLE		BIT(2)
#define ACCDET_EINT0_EN_STABLE			BIT(1)
#define ACCDET_DA_STABLE			BIT(0)

#define MT6377_ACCDET_CON38			0x26ae
#define ACCDET_EINT_HWMODE_EN			BIT(0)

/* debounced comparator outputs A and B */
#define MT6377_ACCDET_CON46			0x26b6
#define ACCDET_MEM_IN_MASK_SFT			GENMASK(7, 6)

/* debounced EINT0 state */
#define MT6377_ACCDET_CON48			0x26b8
#define ACCDET_EINT0_MEM_IN_MASK_SFT		GENMASK(7, 6)

enum {
	MT6377_MTKAIF_PROTOCOL_1 = 0,
	MT6377_MTKAIF_PROTOCOL_2,
	MT6377_MTKAIF_PROTOCOL_2_CLK_P2,
};

enum {
	MT6377_AIF_1 = 0,	/* playback, capture on MISO0/1 */
	MT6377_AIF_2,		/* capture on MISO2 */
	MT6377_AIF_NUM,
};

#define CODEC_MT6377_NAME "mtk-codec-mt6377"

void mt6377_set_mtkaif_protocol(struct snd_soc_component *cmpnt,
				int mtkaif_protocol);
void mt6377_mtkaif_calibration_enable(struct snd_soc_component *cmpnt);
void mt6377_mtkaif_calibration_disable(struct snd_soc_component *cmpnt);
void mt6377_set_mtkaif_calibration_phase(struct snd_soc_component *cmpnt,
					 int phase_1, int phase_2, int phase_3);

#endif /* _MT6377_H_ */
