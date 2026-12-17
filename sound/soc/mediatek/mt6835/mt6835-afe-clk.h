/* SPDX-License-Identifier: GPL-2.0 */
/*
 * mt6835-afe-clk.h  --  MediaTek MT6835 AFE clock control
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

#ifndef _MT6835_AFE_CLOCK_CTRL_H_
#define _MT6835_AFE_CLOCK_CTRL_H_

/* topckgen: the MTKAIF phase test between the AFE and the codec */
#define CKSYS_AUD_TOP_CFG	0x032c
#define CKSYS_AUD_TOP_MON	0x0330

/* APLL */
#define APLL1_W_NAME "APLL1"
#define APLL2_W_NAME "APLL2"

enum {
	MT6835_APLL1 = 0,
	MT6835_APLL2,
};

enum {
	CLK_PERAO_INTBUS,
	CLK_PERAO_AUDIO_SLV,
	CLK_PERAO_AUDIO_MST,
	CLK_MUX_AUDIO,
	CLK_MUX_AUDIOINTBUS,
	CLK_TOP_MAINPLL_D4_D4,
	/* apll related mux */
	CLK_TOP_MUX_AUD_1,
	CLK_TOP_APLL1_CK,
	CLK_TOP_MUX_AUD_2,
	CLK_TOP_APLL2_CK,
	CLK_TOP_MUX_AUD_ENG1,
	CLK_TOP_APLL1_D4,
	CLK_TOP_MUX_AUD_ENG2,
	CLK_TOP_APLL2_D4,
	CLK_TOP_MUX_AUDIO_H,
	CLK_CLK26M,
	CLK_NUM
};

struct mtk_base_afe;

int mt6835_init_clock(struct mtk_base_afe *afe);
int mt6835_afe_enable_clock(struct mtk_base_afe *afe);
void mt6835_afe_disable_clock(struct mtk_base_afe *afe);

int mt6835_apll1_enable(struct mtk_base_afe *afe);
void mt6835_apll1_disable(struct mtk_base_afe *afe);

int mt6835_apll2_enable(struct mtk_base_afe *afe);
void mt6835_apll2_disable(struct mtk_base_afe *afe);

int mt6835_get_apll_rate(struct mtk_base_afe *afe, int apll);
int mt6835_get_apll_by_rate(struct mtk_base_afe *afe, int rate);
int mt6835_get_apll_by_name(struct mtk_base_afe *afe, const char *name);

int mt6835_set_audio_int_bus_parent(struct mtk_base_afe *afe, int clk_id);

#endif
