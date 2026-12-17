/* SPDX-License-Identifier: GPL-2.0 */
/*
 * MediaTek MT6377 PMIC headset jack detection
 */

#ifndef _MT6377_ACCDET_H_
#define _MT6377_ACCDET_H_

struct platform_device;
struct regmap;
struct regulator;
struct snd_soc_jack;
struct mt6377_accdet;

struct mt6377_accdet *mt6377_accdet_probe(struct platform_device *pdev,
					  struct regmap *regmap,
					  struct regulator *vaud28);
int mt6377_accdet_set_jack(struct mt6377_accdet *accdet,
			   struct snd_soc_jack *jack);

#endif /* _MT6377_ACCDET_H_ */
