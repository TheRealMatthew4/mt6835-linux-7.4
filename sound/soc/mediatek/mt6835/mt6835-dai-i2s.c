// SPDX-License-Identifier: GPL-2.0
/*
 * MT6835 AFE I2S3 output and Connsys I2S input.
 *
 * Only the serial ports the Motorola Moto G Power 2026 uses: its two
 * speaker amplifiers and its earpiece amplifier listen on I2S3. The AFE
 * registers are those of the MT8192; the programming follows
 * mt8192-dai-i2s.c (Copyright (c) 2020 MediaTek Inc.).
 *
 * FM radio sound arrives from the Wi-Fi/Bluetooth/FM chip on the Connsys
 * I2S. That chip is the clock master; an asynchronous sample rate converter
 * takes the sound over to the AFE clock. Its programming is that of
 * MediaTek's mt6835-dai-i2s.c (GPL-2.0, Copyright (c) 2021 MediaTek Inc.).
 *
 * Copyright (c) 2026 TheRealMatthew4
 */

#include <linux/regmap.h>
#include <sound/pcm_params.h>

#include "mt6835-afe-common.h"
#include "mt6835-interconnection.h"
#include "mt6835-reg.h"

#define MT6835_I2S_FMT_I2S	1
#define MT6835_I2S_WLEN_32	1

static const struct snd_kcontrol_new mtk_i2s3_ch1_mix[] = {
	SOC_DAPM_SINGLE_AUTODISABLE("DL1_CH1", AFE_CONN0, I_DL1_CH1, 1, 0),
	SOC_DAPM_SINGLE_AUTODISABLE("DL2_CH1", AFE_CONN0, I_DL2_CH1, 1, 0),
	SOC_DAPM_SINGLE_AUTODISABLE("DL3_CH1", AFE_CONN0, I_DL3_CH1, 1, 0),
};

static const struct snd_kcontrol_new mtk_i2s3_ch2_mix[] = {
	SOC_DAPM_SINGLE_AUTODISABLE("DL1_CH2", AFE_CONN1, I_DL1_CH2, 1, 0),
	SOC_DAPM_SINGLE_AUTODISABLE("DL2_CH2", AFE_CONN1, I_DL2_CH2, 1, 0),
	SOC_DAPM_SINGLE_AUTODISABLE("DL3_CH2", AFE_CONN1, I_DL3_CH2, 1, 0),
};

static const struct snd_soc_dapm_widget mtk_dai_i2s_widgets[] = {
	SND_SOC_DAPM_INPUT("CONNSYS"),
	SND_SOC_DAPM_MIXER("I2S3_CH1", SND_SOC_NOPM, 0, 0,
			   mtk_i2s3_ch1_mix, ARRAY_SIZE(mtk_i2s3_ch1_mix)),
	SND_SOC_DAPM_MIXER("I2S3_CH2", SND_SOC_NOPM, 0, 0,
			   mtk_i2s3_ch2_mix, ARRAY_SIZE(mtk_i2s3_ch2_mix)),
	SND_SOC_DAPM_SUPPLY("aud_i2s3_bclk", AUDIO_TOP_CON2,
			    PDN_I2S3_BCLK_SFT, 1, NULL, 0),
	SND_SOC_DAPM_SUPPLY("I2S3_EN", AFE_I2S_CON3, I2S4_EN_SFT, 0, NULL, 0),
};

static const struct snd_soc_dapm_route mtk_dai_i2s_routes[] = {
	{"Connsys I2S", NULL, "CONNSYS"},

	{"I2S3_CH1", "DL1_CH1", "DL1"},
	{"I2S3_CH2", "DL1_CH2", "DL1"},
	{"I2S3_CH1", "DL2_CH1", "DL2"},
	{"I2S3_CH2", "DL2_CH2", "DL2"},
	{"I2S3_CH1", "DL3_CH1", "DL3"},
	{"I2S3_CH2", "DL3_CH2", "DL3"},

	{"I2S3", NULL, "I2S3_CH1"},
	{"I2S3", NULL, "I2S3_CH2"},
	{"I2S3", NULL, "aud_i2s3_bclk"},
	{"I2S3", NULL, "I2S3_EN"},
};

static int mtk_dai_i2s3_hw_params(struct snd_pcm_substream *substream,
				  struct snd_pcm_hw_params *params,
				  struct snd_soc_dai *dai)
{
	struct mtk_base_afe *afe = snd_soc_dai_get_drvdata(dai);
	unsigned int con;

	con = mt6835_rate_transform(afe->dev, params_rate(params), dai->id)
	      << I2S4_OUT_MODE_SFT;
	con |= MT6835_I2S_FMT_I2S << I2S4_FMT_SFT;
	if (params_physical_width(params) > 16)
		con |= MT6835_I2S_WLEN_32 << I2S4_WLEN_SFT;

	/* the enable bit and the low jitter bit are left alone */
	regmap_update_bits(afe->regmap, AFE_I2S_CON3, 0xffffeffe, con);
	return 0;
}

static const struct snd_soc_dai_ops mtk_dai_i2s3_ops = {
	.hw_params = mtk_dai_i2s3_hw_params,
};

static int mtk_dai_connsys_i2s_hw_params(struct snd_pcm_substream *substream,
					 struct snd_pcm_hw_params *params,
					 struct snd_soc_dai *dai)
{
	struct mtk_base_afe *afe = snd_soc_dai_get_drvdata(dai);
	unsigned int rate = params_rate(params);
	unsigned int con;

	/*
	 * The converter's clock first: touching its registers without it is a
	 * bus error, and DAPM would only switch it on after this.
	 */
	regmap_update_bits(afe->regmap, AUDIO_TOP_CON1,
			   PDN_CONNSYS_I2S_ASRC_MASK_SFT, 0);

	/* slave, I2S format, 16 bits, through the rate converter */
	con = MT6835_I2S_FMT_I2S << I2S_FMT_SFT;
	con |= 1 << I2S_SRC_SFT;
	con |= mt6835_rate_transform(afe->dev, rate, dai->id) << I2S_MODE_SFT;
	regmap_write(afe->regmap, AFE_CONNSYS_I2S_CON, con);

	regmap_write(afe->regmap, AFE_ASRC_2CH_CON3,
		     rate == 44100 ? 0x001b9000 : 0x001e0000);

	/* calibration of the incoming clock */
	regmap_write(afe->regmap, AFE_ASRC_2CH_CON4, 0x00140000);
	regmap_write(afe->regmap, AFE_ASRC_2CH_CON9, 0x00036000);
	regmap_write(afe->regmap, AFE_ASRC_2CH_CON10, 0x0002fc00);
	regmap_write(afe->regmap, AFE_ASRC_2CH_CON6, 0x00007ef4);
	regmap_write(afe->regmap, AFE_ASRC_2CH_CON5, 0x00ff5986);

	regmap_update_bits(afe->regmap, AFE_ASRC_2CH_CON2,
			   CHSET_IS_MONO_MASK_SFT, 0);
	return 0;
}

static int mtk_dai_connsys_i2s_hw_free(struct snd_pcm_substream *substream,
				       struct snd_soc_dai *dai)
{
	struct mtk_base_afe *afe = snd_soc_dai_get_drvdata(dai);

	return regmap_update_bits(afe->regmap, AUDIO_TOP_CON1,
				  PDN_CONNSYS_I2S_ASRC_MASK_SFT,
				  PDN_CONNSYS_I2S_ASRC_MASK_SFT);
}

static int mtk_dai_connsys_i2s_trigger(struct snd_pcm_substream *substream,
				       int cmd, struct snd_soc_dai *dai)
{
	struct mtk_base_afe *afe = snd_soc_dai_get_drvdata(dai);

	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
		regmap_update_bits(afe->regmap, AFE_CONNSYS_I2S_CON,
				   I2S_EN_MASK_SFT, 1 << I2S_EN_SFT);
		regmap_update_bits(afe->regmap, AFE_ASRC_2CH_CON5,
				   CALI_EN_MASK_SFT, 1 << CALI_EN_SFT);
		regmap_update_bits(afe->regmap, AFE_ASRC_2CH_CON0,
				   ASRC_CON0_CHSET_STR_CLR_MASK_SFT,
				   1 << ASRC_CON0_CHSET_STR_CLR_SFT);
		regmap_update_bits(afe->regmap, AFE_ASRC_2CH_CON0,
				   ASM_ON_MASK_SFT, 1 << ASM_ON_SFT);
		return 0;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
		regmap_update_bits(afe->regmap, AFE_ASRC_2CH_CON0,
				   ASM_ON_MASK_SFT, 0);
		regmap_update_bits(afe->regmap, AFE_ASRC_2CH_CON5,
				   CALI_EN_MASK_SFT, 0);
		regmap_update_bits(afe->regmap, AFE_CONNSYS_I2S_CON,
				   I2S_EN_MASK_SFT, 0);
		regmap_update_bits(afe->regmap, AFE_CONNSYS_I2S_CON,
				   I2S_BYPSRC_MASK_SFT, 1 << I2S_BYPSRC_SFT);
		return 0;
	default:
		return -EINVAL;
	}
}

static const struct snd_soc_dai_ops mtk_dai_connsys_i2s_ops = {
	.hw_params = mtk_dai_connsys_i2s_hw_params,
	.hw_free = mtk_dai_connsys_i2s_hw_free,
	.trigger = mtk_dai_connsys_i2s_trigger,
};

static struct snd_soc_dai_driver mtk_dai_i2s_driver[] = {
	{
		.name = "CONNSYS_I2S",
		.id = MT6835_DAI_CONNSYS_I2S,
		.capture = {
			.stream_name = "Connsys I2S",
			.channels_min = 1,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_44100 | SNDRV_PCM_RATE_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE |
				   SNDRV_PCM_FMTBIT_S24_LE |
				   SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mtk_dai_connsys_i2s_ops,
	},
	{
		.name = "I2S3",
		.id = MT6835_DAI_I2S_3,
		.playback = {
			.stream_name = "I2S3",
			.channels_min = 1,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_8000_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE |
				   SNDRV_PCM_FMTBIT_S24_LE |
				   SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mtk_dai_i2s3_ops,
	},
};

int mt6835_dai_i2s_register(struct mtk_base_afe *afe)
{
	struct mtk_base_afe_dai *dai;

	dai = devm_kzalloc(afe->dev, sizeof(*dai), GFP_KERNEL);
	if (!dai)
		return -ENOMEM;

	list_add(&dai->list, &afe->sub_dais);

	dai->dai_drivers = mtk_dai_i2s_driver;
	dai->num_dai_drivers = ARRAY_SIZE(mtk_dai_i2s_driver);
	dai->dapm_widgets = mtk_dai_i2s_widgets;
	dai->num_dapm_widgets = ARRAY_SIZE(mtk_dai_i2s_widgets);
	dai->dapm_routes = mtk_dai_i2s_routes;
	dai->num_dapm_routes = ARRAY_SIZE(mtk_dai_i2s_routes);
	return 0;
}
