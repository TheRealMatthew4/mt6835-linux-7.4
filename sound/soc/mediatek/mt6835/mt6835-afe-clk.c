// SPDX-License-Identifier: GPL-2.0
//
// mt6835-afe-clk.c  --  MediaTek MT6835 AFE clock control
//
// Based on MediaTek's MT6835 driver:
// Copyright (c) 2021 MediaTek Inc.
// Author: Shu-wei Hsu <shu-wei.Hsu@mediatek.com>
//
// Based on the MT8192 driver:
// Copyright (c) 2020 MediaTek Inc.
// Author: Shane Chien <shane.chien@mediatek.com>
//
// Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
//

#include <linux/clk.h>
#include <linux/mfd/syscon.h>
#include <linux/regmap.h>

#include "mt6835-afe-clk.h"
#include "mt6835-afe-common.h"

static const char *aud_clks[CLK_NUM] = {
	[CLK_PERAO_INTBUS] = "aud_intbus_ck_peri",
	[CLK_PERAO_AUDIO_SLV] = "aud_slv_ck_peri",
	[CLK_PERAO_AUDIO_MST] = "aud_mst_ck_peri",
	[CLK_MUX_AUDIO] = "top_mux_audio",
	[CLK_MUX_AUDIOINTBUS] = "top_mux_audio_int",
	[CLK_TOP_MAINPLL_D4_D4] = "top_mainpll_d4_d4",
	[CLK_TOP_MUX_AUD_1] = "top_mux_aud_1",
	[CLK_TOP_APLL1_CK] = "top_apll1_ck",
	[CLK_TOP_MUX_AUD_2] = "top_mux_aud_2",
	[CLK_TOP_APLL2_CK] = "top_apll2_ck",
	[CLK_TOP_MUX_AUD_ENG1] = "top_mux_aud_eng1",
	[CLK_TOP_APLL1_D4] = "top_apll1_d4",
	[CLK_TOP_MUX_AUD_ENG2] = "top_mux_aud_eng2",
	[CLK_TOP_APLL2_D4] = "top_apll2_d4",
	[CLK_TOP_MUX_AUDIO_H] = "top_mux_audio_h",
	[CLK_CLK26M] = "top_clk26m_clk",
};

static int mt6835_clk_enable(struct mtk_base_afe *afe, int id)
{
	struct mt6835_afe_private *afe_priv = afe->platform_priv;
	int ret;

	ret = clk_prepare_enable(afe_priv->clk[id]);
	if (ret)
		dev_err(afe->dev, "failed to enable %s: %d\n", aud_clks[id], ret);

	return ret;
}

static int mt6835_clk_set_parent(struct mtk_base_afe *afe, int id, int parent)
{
	struct mt6835_afe_private *afe_priv = afe->platform_priv;
	int ret;

	ret = clk_set_parent(afe_priv->clk[id], afe_priv->clk[parent]);
	if (ret)
		dev_err(afe->dev, "failed to set %s parent to %s: %d\n",
			aud_clks[id], aud_clks[parent], ret);

	return ret;
}

static void mt6835_clk_disable(struct mtk_base_afe *afe, int id)
{
	struct mt6835_afe_private *afe_priv = afe->platform_priv;

	clk_disable_unprepare(afe_priv->clk[id]);
}

int mt6835_set_audio_int_bus_parent(struct mtk_base_afe *afe, int clk_id)
{
	return mt6835_clk_set_parent(afe, CLK_MUX_AUDIOINTBUS, clk_id);
}

/* Enable a top mux and point it at an audio PLL output */
static int mt6835_mux_enable(struct mtk_base_afe *afe, int mux, int parent)
{
	int ret;

	ret = mt6835_clk_enable(afe, mux);
	if (ret)
		return ret;

	ret = mt6835_clk_set_parent(afe, mux, parent);
	if (ret)
		mt6835_clk_disable(afe, mux);

	return ret;
}

/* Park a top mux on 26 MHz before disabling it, so the PLL can stop */
static void mt6835_mux_disable(struct mtk_base_afe *afe, int mux)
{
	mt6835_clk_set_parent(afe, mux, CLK_CLK26M);
	mt6835_clk_disable(afe, mux);
}

static int apll_mux_setting(struct mtk_base_afe *afe, int apll, bool enable)
{
	int mux = apll == MT6835_APLL1 ? CLK_TOP_MUX_AUD_1 : CLK_TOP_MUX_AUD_2;
	int eng = apll == MT6835_APLL1 ? CLK_TOP_MUX_AUD_ENG1 : CLK_TOP_MUX_AUD_ENG2;
	int ret;

	if (!enable) {
		mt6835_mux_disable(afe, eng);
		mt6835_mux_disable(afe, mux);
		return 0;
	}

	ret = mt6835_mux_enable(afe, mux, apll == MT6835_APLL1 ?
				CLK_TOP_APLL1_CK : CLK_TOP_APLL2_CK);
	if (ret)
		return ret;

	/* The engine clock runs at a quarter of the PLL: 45.1584 or 49.152 MHz */
	ret = mt6835_mux_enable(afe, eng, apll == MT6835_APLL1 ?
				CLK_TOP_APLL1_D4 : CLK_TOP_APLL2_D4);
	if (ret)
		mt6835_mux_disable(afe, mux);

	return ret;
}

int mt6835_afe_enable_clock(struct mtk_base_afe *afe)
{
	int ret;

	ret = mt6835_clk_enable(afe, CLK_PERAO_INTBUS);
	if (ret)
		return ret;

	ret = mt6835_clk_enable(afe, CLK_PERAO_AUDIO_SLV);
	if (ret)
		goto err_intbus_peri;

	ret = mt6835_clk_enable(afe, CLK_PERAO_AUDIO_MST);
	if (ret)
		goto err_slv_peri;

	ret = mt6835_mux_enable(afe, CLK_MUX_AUDIO, CLK_CLK26M);
	if (ret)
		goto err_mst_peri;

	ret = mt6835_mux_enable(afe, CLK_MUX_AUDIOINTBUS, CLK_CLK26M);
	if (ret)
		goto err_mux_audio;

	ret = mt6835_clk_set_parent(afe, CLK_TOP_MUX_AUDIO_H, CLK_TOP_APLL2_CK);
	if (ret)
		goto err_mux_intbus;

	return 0;

err_mux_intbus:
	mt6835_clk_disable(afe, CLK_MUX_AUDIOINTBUS);
err_mux_audio:
	mt6835_clk_disable(afe, CLK_MUX_AUDIO);
err_mst_peri:
	mt6835_clk_disable(afe, CLK_PERAO_AUDIO_MST);
err_slv_peri:
	mt6835_clk_disable(afe, CLK_PERAO_AUDIO_SLV);
err_intbus_peri:
	mt6835_clk_disable(afe, CLK_PERAO_INTBUS);

	return ret;
}

void mt6835_afe_disable_clock(struct mtk_base_afe *afe)
{
	mt6835_set_audio_int_bus_parent(afe, CLK_CLK26M);
	mt6835_clk_disable(afe, CLK_MUX_AUDIOINTBUS);
	mt6835_clk_disable(afe, CLK_MUX_AUDIO);
	mt6835_clk_disable(afe, CLK_PERAO_AUDIO_MST);
	mt6835_clk_disable(afe, CLK_PERAO_AUDIO_SLV);
	mt6835_clk_disable(afe, CLK_PERAO_INTBUS);
}

int mt6835_apll1_enable(struct mtk_base_afe *afe)
{
	int ret;

	ret = apll_mux_setting(afe, MT6835_APLL1, true);
	if (ret)
		return ret;

	regmap_update_bits(afe->regmap, AUDIO_TOP_CON0,
			   PDN_22M_MASK_SFT | PDN_APLL_TUNER_MASK_SFT, 0);

	regmap_update_bits(afe->regmap, AFE_APLL1_TUNER_CFG, 0x0000fff7, 0x00000372);
	regmap_update_bits(afe->regmap, AFE_APLL1_TUNER_CFG, 0x1, 0x1);

	regmap_update_bits(afe->regmap, AFE_HD_ENGEN_ENABLE,
			   AFE_22M_ON_MASK_SFT, 0x1 << AFE_22M_ON_SFT);

	return 0;
}

void mt6835_apll1_disable(struct mtk_base_afe *afe)
{
	regmap_update_bits(afe->regmap, AFE_HD_ENGEN_ENABLE,
			   AFE_22M_ON_MASK_SFT, 0x0 << AFE_22M_ON_SFT);

	regmap_update_bits(afe->regmap, AFE_APLL1_TUNER_CFG, 0x1, 0x0);

	regmap_update_bits(afe->regmap, AUDIO_TOP_CON0,
			   PDN_22M_MASK_SFT | PDN_APLL_TUNER_MASK_SFT,
			   PDN_22M_MASK_SFT | PDN_APLL_TUNER_MASK_SFT);

	apll_mux_setting(afe, MT6835_APLL1, false);
}

int mt6835_apll2_enable(struct mtk_base_afe *afe)
{
	int ret;

	ret = apll_mux_setting(afe, MT6835_APLL2, true);
	if (ret)
		return ret;

	regmap_update_bits(afe->regmap, AUDIO_TOP_CON0,
			   PDN_24M_MASK_SFT | PDN_APLL2_TUNER_MASK_SFT, 0);

	regmap_update_bits(afe->regmap, AFE_APLL2_TUNER_CFG, 0x0000fff7, 0x00000374);
	regmap_update_bits(afe->regmap, AFE_APLL2_TUNER_CFG, 0x1, 0x1);

	regmap_update_bits(afe->regmap, AFE_HD_ENGEN_ENABLE,
			   AFE_24M_ON_MASK_SFT, 0x1 << AFE_24M_ON_SFT);

	return 0;
}

void mt6835_apll2_disable(struct mtk_base_afe *afe)
{
	regmap_update_bits(afe->regmap, AFE_HD_ENGEN_ENABLE,
			   AFE_24M_ON_MASK_SFT, 0x0 << AFE_24M_ON_SFT);

	regmap_update_bits(afe->regmap, AFE_APLL2_TUNER_CFG, 0x1, 0x0);

	regmap_update_bits(afe->regmap, AUDIO_TOP_CON0,
			   PDN_24M_MASK_SFT | PDN_APLL2_TUNER_MASK_SFT,
			   PDN_24M_MASK_SFT | PDN_APLL2_TUNER_MASK_SFT);

	apll_mux_setting(afe, MT6835_APLL2, false);
}

int mt6835_get_apll_rate(struct mtk_base_afe *afe, int apll)
{
	return (apll == MT6835_APLL1) ? 180633600 : 196608000;
}

int mt6835_get_apll_by_rate(struct mtk_base_afe *afe, int rate)
{
	return ((rate % 8000) == 0) ? MT6835_APLL2 : MT6835_APLL1;
}

int mt6835_get_apll_by_name(struct mtk_base_afe *afe, const char *name)
{
	if (strcmp(name, APLL1_W_NAME) == 0)
		return MT6835_APLL1;

	return MT6835_APLL2;
}

int mt6835_init_clock(struct mtk_base_afe *afe)
{
	struct mt6835_afe_private *afe_priv = afe->platform_priv;
	int i;

	afe_priv->topckgen = syscon_regmap_lookup_by_phandle(afe->dev->of_node,
							     "mediatek,topckgen");
	if (IS_ERR(afe_priv->topckgen))
		return dev_err_probe(afe->dev, PTR_ERR(afe_priv->topckgen),
				     "cannot find topckgen\n");

	afe_priv->clk = devm_kcalloc(afe->dev, CLK_NUM, sizeof(*afe_priv->clk),
				     GFP_KERNEL);
	if (!afe_priv->clk)
		return -ENOMEM;

	for (i = 0; i < CLK_NUM; i++) {
		afe_priv->clk[i] = devm_clk_get(afe->dev, aud_clks[i]);
		if (IS_ERR(afe_priv->clk[i]))
			return dev_err_probe(afe->dev, PTR_ERR(afe_priv->clk[i]),
					     "failed to get clock %s\n", aud_clks[i]);
	}

	return 0;
}
