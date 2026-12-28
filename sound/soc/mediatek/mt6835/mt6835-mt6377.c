// SPDX-License-Identifier: GPL-2.0
//
// mt6835-mt6377.c  --  MT6835 ALSA SoC machine driver for the MT6377 codec
//

#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <sound/pcm_params.h>
#include <sound/jack.h>
#include <sound/soc.h>

#include "../../codecs/mt6377.h"
#include "../common/mtk-afe-platform-driver.h"
#include "../common/mtk-soc-card.h"
#include "../common/mtk-soundcard-driver.h"
#include "mt6835-afe-clk.h"
#include "mt6835-afe-common.h"

/* "Headset Volume" goes up from -10 dB in 1 dB steps */
#define MT6835_HP_VOLUME_0DB	10

/* MT6377 accepts MTKAIF phases 0 to 42 */
#define MT6835_MTKAIF_NUM_PHASE	42

/*
 * Find, for each of the three MTKAIF data lines from the codec, the first
 * clock phase at which the synchroniser test in topckgen reports a new
 * cycle count, and keep the phase just before it.
 */
static int mt6835_mt6377_mtkaif_calibration(struct snd_soc_pcm_runtime *rtd)
{
	struct snd_soc_component *cmpnt_afe = snd_soc_rtdcom_lookup(rtd, AFE_PCM_NAME);
	struct snd_soc_component *cmpnt_codec = snd_soc_rtd_to_codec(rtd, 0)->component;
	struct mtk_base_afe *afe = snd_soc_component_get_drvdata(cmpnt_afe);
	struct mt6835_afe_private *afe_priv = afe->platform_priv;
	int cycle[3], prev_cycle[3] = { -1, -1, -1 };
	int phase, chosen[3], i, counter, ret;
	unsigned int monitor;
	bool ok = true;

	ret = pm_runtime_resume_and_get(afe->dev);
	if (ret < 0)
		return ret;

	mt6377_mtkaif_calibration_enable(cmpnt_codec);

	/* set clock protocol 2 */
	regmap_update_bits(afe->regmap, AFE_AUD_PAD_TOP, 0xff, 0xb8);
	regmap_update_bits(afe->regmap, AFE_AUD_PAD_TOP, 0xff, 0xb9);

	/* set test type to synchronizer pulse */
	regmap_update_bits(afe_priv->topckgen, CKSYS_AUD_TOP_CFG, 0xffff, 0x4);

	afe_priv->mtkaif_calibration_num_phase = MT6835_MTKAIF_NUM_PHASE;
	for (i = 0; i < 3; i++)
		afe_priv->mtkaif_chosen_phase[i] = -1;

	for (phase = 0; phase <= MT6835_MTKAIF_NUM_PHASE && ok; phase++) {
		bool done[3] = { false, false, false };

		mt6377_set_mtkaif_calibration_phase(cmpnt_codec, phase, phase, phase);

		regmap_update_bits(afe_priv->topckgen, CKSYS_AUD_TOP_CFG, 0x1, 0x1);

		for (i = 0; i < 3; i++)
			cycle[i] = -1;

		for (counter = 0; !(done[0] && done[1] && done[2]); counter++) {
			regmap_read(afe_priv->topckgen, CKSYS_AUD_TOP_MON, &monitor);
			for (i = 0; i < 3; i++) {
				done[i] = (monitor >> (28 + i)) & 0x1;
				if (done[i])
					cycle[i] = (monitor >> (4 * i)) & 0xf;
			}

			if (counter > 10000) {
				dev_err(afe->dev, "MTKAIF test timed out, monitor 0x%x\n",
					monitor);
				ok = false;
				break;
			}
		}

		for (i = 0; i < 3; i++) {
			if (phase == 0)
				prev_cycle[i] = cycle[i];

			if (cycle[i] != prev_cycle[i] &&
			    afe_priv->mtkaif_chosen_phase[i] < 0) {
				afe_priv->mtkaif_chosen_phase[i] = phase - 1;
				afe_priv->mtkaif_phase_cycle[i] = prev_cycle[i];
			}
		}

		regmap_update_bits(afe_priv->topckgen, CKSYS_AUD_TOP_CFG, 0x1, 0x0);

		if (afe_priv->mtkaif_chosen_phase[0] >= 0 &&
		    afe_priv->mtkaif_chosen_phase[1] >= 0 &&
		    afe_priv->mtkaif_chosen_phase[2] >= 0)
			break;
	}

	for (i = 0; i < 3; i++)
		chosen[i] = max(afe_priv->mtkaif_chosen_phase[i], 0);

	mt6377_set_mtkaif_calibration_phase(cmpnt_codec, chosen[0], chosen[1], chosen[2]);

	/* disable rx fifo */
	regmap_update_bits(afe->regmap, AFE_AUD_PAD_TOP, 0xff, 0xb8);

	mt6377_mtkaif_calibration_disable(cmpnt_codec);

	pm_runtime_put(afe->dev);

	dev_info(afe->dev, "MTKAIF phases %d/%d/%d\n",
		 afe_priv->mtkaif_chosen_phase[0],
		 afe_priv->mtkaif_chosen_phase[1],
		 afe_priv->mtkaif_chosen_phase[2]);

	return 0;
}

enum {
	MT6835_JACK_HEADSET,
	MT6835_JACK_MAX,
};

static struct snd_soc_jack_pin mt6835_mt6377_headset_jack_pins[] = {
	{
		.pin = "Headphones",
		.mask = SND_JACK_HEADPHONE,
	},
	{
		.pin = "Headset Mic",
		.mask = SND_JACK_MICROPHONE,
	},
};

/* Report the 3.5 mm jack through the codec's accessory detection. */
static int mt6835_mt6377_headset_init(struct snd_soc_pcm_runtime *rtd)
{
	struct mtk_soc_card_data *soc_card_data = snd_soc_card_get_drvdata(rtd->card);
	struct snd_soc_jack *jack = &soc_card_data->card_data->jacks[MT6835_JACK_HEADSET];
	struct snd_soc_component *cmpnt_codec = snd_soc_rtd_to_codec(rtd, 0)->component;
	int ret;

	ret = snd_soc_card_jack_new_pins(rtd->card, "Headset Jack",
					 SND_JACK_HEADSET | SND_JACK_BTN_0 |
					 SND_JACK_BTN_1 | SND_JACK_BTN_2,
					 jack, mt6835_mt6377_headset_jack_pins,
					 ARRAY_SIZE(mt6835_mt6377_headset_jack_pins));
	if (ret)
		return dev_err_probe(rtd->dev, ret, "cannot create the headset jack\n");

	ret = snd_soc_component_set_jack(cmpnt_codec, jack, NULL);
	/* the codec detects nothing without its interrupts in the devicetree */
	if (ret == -ENOTSUPP || ret == -EOPNOTSUPP)
		return 0;
	if (ret)
		return dev_err_probe(rtd->dev, ret, "cannot enable jack detection\n");

	return 0;
}

static int mt6835_mt6377_init(struct snd_soc_pcm_runtime *rtd)
{
	struct snd_soc_component *cmpnt_afe = snd_soc_rtdcom_lookup(rtd, AFE_PCM_NAME);
	struct snd_soc_component *cmpnt_codec = snd_soc_rtd_to_codec(rtd, 0)->component;
	struct mtk_base_afe *afe = snd_soc_component_get_drvdata(cmpnt_afe);
	struct mt6835_afe_private *afe_priv = afe->platform_priv;
	int ret;

	/* without a codec in the devicetree the link runs on the dummy codec */
	if (!cmpnt_codec->dev->of_node ||
	    !of_device_is_compatible(cmpnt_codec->dev->of_node, "mediatek,mt6377-sound"))
		return 0;

	mt6377_set_mtkaif_protocol(cmpnt_codec, MT6377_MTKAIF_PROTOCOL_2_CLK_P2);
	afe_priv->mtkaif_protocol = MTKAIF_PROTOCOL_2_CLK_P2;

	ret = mt6835_mt6377_mtkaif_calibration(rtd);
	if (ret)
		return ret;

	/*
	 * Keep the headphone driver at 0 dB or below: above that, a
	 * full-scale signal from the DAC can clip it.
	 */
	ret = snd_soc_limit_volume(rtd->card, "Headset Volume",
				   MT6835_HP_VOLUME_0DB);
	if (ret)
		return dev_err_probe(rtd->dev, ret,
				     "cannot limit the headphone volume\n");

	return mt6835_mt6377_headset_init(rtd);
}

static const struct snd_soc_dapm_widget mt6835_mt6377_widgets[] = {
	SND_SOC_DAPM_SPK("Speakers", NULL),
	SND_SOC_DAPM_HP("Headphones", NULL),
	SND_SOC_DAPM_MIC("Headset Mic", NULL),
	SND_SOC_DAPM_MIC("Internal Mic", NULL),
};

static const struct snd_kcontrol_new mt6835_mt6377_controls[] = {
	SOC_DAPM_PIN_SWITCH("Speakers"),
	SOC_DAPM_PIN_SWITCH("Headphones"),
	SOC_DAPM_PIN_SWITCH("Headset Mic"),
	SOC_DAPM_PIN_SWITCH("Internal Mic"),
};

/* FE */
SND_SOC_DAILINK_DEFS(playback1,
		     DAILINK_COMP_ARRAY(COMP_CPU("DL1")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));
SND_SOC_DAILINK_DEFS(playback2,
		     DAILINK_COMP_ARRAY(COMP_CPU("DL2")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));
SND_SOC_DAILINK_DEFS(playback3,
		     DAILINK_COMP_ARRAY(COMP_CPU("DL3")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));
SND_SOC_DAILINK_DEFS(capture1,
		     DAILINK_COMP_ARRAY(COMP_CPU("UL1")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));
SND_SOC_DAILINK_DEFS(capture2,
		     DAILINK_COMP_ARRAY(COMP_CPU("UL2")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));

/* BE */
SND_SOC_DAILINK_DEFS(adda,
		     DAILINK_COMP_ARRAY(COMP_CPU("ADDA")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(connsys_i2s,
		     DAILINK_COMP_ARRAY(COMP_CPU("CONNSYS_I2S")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));

#define MT6835_FE_LINK(_name, _defs, _playback)			\
	{							\
		.name = _name,					\
		.stream_name = _name,				\
		.trigger = { SND_SOC_DPCM_TRIGGER_PRE,		\
			     SND_SOC_DPCM_TRIGGER_PRE },	\
		.dynamic = 1,					\
		.playback_only = _playback,			\
		.capture_only = !(_playback),			\
		.dpcm_merged_format = 1,			\
		.dpcm_merged_chan = 1,				\
		.dpcm_merged_rate = 1,				\
		SND_SOC_DAILINK_REG(_defs),			\
	}

/* Boards with digital speaker amplifiers name them in a dai-link node. */
SND_SOC_DAILINK_DEFS(i2s3,
		     DAILINK_COMP_ARRAY(COMP_CPU("I2S3")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));

static int mt6835_i2s3_be_hw_params_fixup(struct snd_soc_pcm_runtime *rtd,
					  struct snd_pcm_hw_params *params)
{
	/* 24 bits in a 32 bit slot */
	/* params_set_format() only adds to the mask: clear it first */
	snd_mask_reset_range(hw_param_mask(params, SNDRV_PCM_HW_PARAM_FORMAT),
			     0, (__force unsigned int)SNDRV_PCM_FORMAT_LAST);
	params_set_format(params, SNDRV_PCM_FORMAT_S24_LE);
	return 0;
}

static struct snd_soc_dai_link mt6835_mt6377_dai_links[] = {
	/* Front End DAI links */
	MT6835_FE_LINK("Playback_1", playback1, 1),
	MT6835_FE_LINK("Playback_2", playback2, 1),
	MT6835_FE_LINK("Playback_3", playback3, 1),
	MT6835_FE_LINK("Capture_1", capture1, 0),
	MT6835_FE_LINK("Capture_2", capture2, 0),
	/* Back End DAI links */
	{
		.name = "ADDA_BE",
		.no_pcm = 1,
		.ignore_suspend = 1,
		.init = mt6835_mt6377_init,
		SND_SOC_DAILINK_REG(adda),
	},
	{
		.name = "I2S3_BE",
		.no_pcm = 1,
		.playback_only = 1,
		.dai_fmt = SND_SOC_DAIFMT_I2S | SND_SOC_DAIFMT_NB_NF |
			   SND_SOC_DAIFMT_CBC_CFC,
		.be_hw_params_fixup = mt6835_i2s3_be_hw_params_fixup,
		SND_SOC_DAILINK_REG(i2s3),
	},
	{
		/* FM radio */
		.name = "CONNSYS_I2S_BE",
		.no_pcm = 1,
		.capture_only = 1,
		.ignore_suspend = 1,
		SND_SOC_DAILINK_REG(connsys_i2s),
	},
};

static struct snd_soc_card mt6835_mt6377_soc_card = {
	/* fixed, so that userspace (UCM) can match the card by its driver */
	.driver_name = "mt6835-mt6377",
	.owner = THIS_MODULE,
	.dai_link = mt6835_mt6377_dai_links,
	.num_links = ARRAY_SIZE(mt6835_mt6377_dai_links),
	.dapm_widgets = mt6835_mt6377_widgets,
	.num_dapm_widgets = ARRAY_SIZE(mt6835_mt6377_widgets),
	.controls = mt6835_mt6377_controls,
	.num_controls = ARRAY_SIZE(mt6835_mt6377_controls),
};

static int mt6835_mt6377_soc_card_probe(struct mtk_soc_card_data *soc_card_data,
					bool legacy)
{
	struct snd_soc_card *card = soc_card_data->card_data->card;

	/* the speaker amplifiers are analog, outside any DAI link */
	return snd_soc_of_parse_aux_devs(card, "audio-aux-devs");
}

static const struct mtk_soundcard_pdata mt6835_mt6377_pdata = {
	.card_name = "mt6835-mt6377",
	.card_data = &(struct mtk_platform_card_data) {
		.card = &mt6835_mt6377_soc_card,
		.num_jacks = MT6835_JACK_MAX,
	},
	.soc_probe = mt6835_mt6377_soc_card_probe,
};

static const struct of_device_id mt6835_mt6377_dt_match[] = {
	{ .compatible = "mediatek,mt6835-mt6377-sound", .data = &mt6835_mt6377_pdata },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6835_mt6377_dt_match);

static struct platform_driver mt6835_mt6377_driver = {
	.driver = {
		.name = "mt6835-mt6377",
		.of_match_table = mt6835_mt6377_dt_match,
		.pm = &snd_soc_pm_ops,
	},
	.probe = mtk_soundcard_common_probe,
};
module_platform_driver(mt6835_mt6377_driver);

MODULE_DESCRIPTION("MT6835 ALSA SoC machine driver for the MT6377 codec");
MODULE_LICENSE("GPL");
