/* SPDX-License-Identifier: GPL-2.0 */
/*
 * mt6835-afe-common.h  --  MediaTek MT6835 audio driver definitions
 *
 * Based on MediaTek's MT6835 driver:
 * Copyright (c) 2021 MediaTek Inc.
 * Author: Shu-wei Hsu <shu-wei.Hsu@mediatek.com>
 *
 * Based on the MT8192 driver:
 * Copyright (c) 2020 MediaTek Inc.
 * Author: Shane Chien <shane.chien@mediatek.com>
 *
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 */

#ifndef _MT_6835_AFE_COMMON_H_
#define _MT_6835_AFE_COMMON_H_

#include <linux/list.h>
#include <linux/regmap.h>
#include <sound/soc.h>

#include "../common/mtk-base-afe.h"
#include "mt6835-reg.h"

enum {
	MT6835_MEMIF_DL1,
	MT6835_MEMIF_DL12,
	MT6835_MEMIF_DL2,
	MT6835_MEMIF_DL3,
	MT6835_MEMIF_DL4,
	MT6835_MEMIF_DL5,
	MT6835_MEMIF_DL6,
	MT6835_MEMIF_DL7,
	MT6835_MEMIF_DL8,
	MT6835_MEMIF_DL9,
	MT6835_MEMIF_DAI,
	MT6835_MEMIF_DAI2,
	MT6835_MEMIF_MOD_DAI,
	MT6835_MEMIF_VUL12,
	MT6835_MEMIF_VUL2,
	MT6835_MEMIF_VUL3,
	MT6835_MEMIF_VUL4,
	MT6835_MEMIF_VUL5,
	MT6835_MEMIF_VUL6,
	MT6835_MEMIF_VUL7,
	MT6835_MEMIF_AWB,
	MT6835_MEMIF_AWB2,
	MT6835_MEMIF_NUM,
	MT6835_DAI_ADDA = MT6835_MEMIF_NUM,
	MT6835_DAI_AP_DMIC,
	MT6835_DAI_CONNSYS_I2S,
	MT6835_DAI_I2S_0,
	MT6835_DAI_I2S_1,
	MT6835_DAI_I2S_2,
	MT6835_DAI_I2S_3,
	MT6835_DAI_I2S_5,
	MT6835_DAI_I2S_6,
	MT6835_DAI_I2S_7,
	MT6835_DAI_I2S_8,
	MT6835_DAI_I2S_9,
	MT6835_DAI_HW_GAIN_1,
	MT6835_DAI_HW_GAIN_2,
	MT6835_DAI_SRC_1,
	MT6835_DAI_SRC_2,
	MT6835_DAI_SRC_3,
	MT6835_DAI_PCM_1,
	MT6835_DAI_PCM_2,
	MT6835_DAI_NUM,
};

enum {
	MT6835_IRQ_0,
	MT6835_IRQ_1,
	MT6835_IRQ_2,
	MT6835_IRQ_3,
	MT6835_IRQ_4,
	MT6835_IRQ_5,
	MT6835_IRQ_6,
	MT6835_IRQ_7,
	MT6835_IRQ_8,
	MT6835_IRQ_9,
	MT6835_IRQ_10,
	MT6835_IRQ_11,
	MT6835_IRQ_12,
	MT6835_IRQ_13,
	MT6835_IRQ_14,
	MT6835_IRQ_15,
	MT6835_IRQ_16,
	MT6835_IRQ_17,
	MT6835_IRQ_18,
	MT6835_IRQ_19,
	MT6835_IRQ_20,
	MT6835_IRQ_21,
	MT6835_IRQ_22,
	MT6835_IRQ_23,
	MT6835_IRQ_24,
	MT6835_IRQ_25,
	MT6835_IRQ_26,
	MT6835_IRQ_31,
	MT6835_IRQ_NUM,
};

enum {
	MTKAIF_PROTOCOL_1 = 0,
	MTKAIF_PROTOCOL_2,
	MTKAIF_PROTOCOL_2_CLK_P2,
};

enum {
	MTK_AFE_ADDA_DL_GAIN_MUTE = 0,
	MTK_AFE_ADDA_DL_GAIN_NORMAL = 0xf74f,
	/* SA suggest apply -0.3db to audio/speech path */
};

/* MCLK */
enum {
	MT6835_I2S0_MCK = 0,
	MT6835_I2S1_MCK,
	MT6835_I2S2_MCK,
	MT6835_I2S3_MCK,
	MT6835_I2S4_MCK,
	MT6835_I2S4_BCK,
	MT6835_I2S5_MCK,
	MT6835_MCK_NUM,
};

struct clk;

struct mt6835_afe_private {
	struct clk **clk;
	struct regmap *topckgen;
	struct regmap *apmixedsys;
	int stf_positive_gain_db;
	bool pm_runtime_bypass_reg_ctl;

	/* dai */
	bool dai_on[MT6835_DAI_NUM];
	void *dai_priv[MT6835_DAI_NUM];

	/* adda */
	int mtkaif_protocol;
	int mtkaif_chosen_phase[4];
	int mtkaif_phase_cycle[4];
	int mtkaif_calibration_num_phase;
	int mtkaif_dmic;

	/* mck */
	int mck_rate[MT6835_MCK_NUM];
};

int mt6835_dai_adda_register(struct mtk_base_afe *afe);
int mt6835_dai_i2s_register(struct mtk_base_afe *afe);

unsigned int mt6835_general_rate_transform(struct device *dev,
					   unsigned int rate);
unsigned int mt6835_rate_transform(struct device *dev,
				   unsigned int rate, int aud_blk);

int mt6835_dai_set_priv(struct mtk_base_afe *afe, int id,
			int priv_size, const void *priv_data);

#endif
