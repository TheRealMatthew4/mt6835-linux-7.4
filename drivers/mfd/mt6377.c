// SPDX-License-Identifier: GPL-2.0
/*
 * MediaTek MT6377 SPMI PMIC core
 *
 * The MT6377 is the main PMIC of MT6835 based devices. Its registers are
 * eight bits wide at 16-bit addresses on the SPMI bus. This core sets up
 * the register map, checks the chip ID and populates the function blocks
 * described as child nodes, which find the register map through their
 * parent device.
 */

#include <linux/device.h>
#include <linux/err.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of_platform.h>
#include <linux/regmap.h>
#include <linux/spmi.h>

#define MT6377_HWCID_L		0x08
#define MT6377_HWCID_H		0x09
#define MT6377_SWCID_L		0x0a
#define MT6377_SWCID_H		0x0b

#define MT6377_CHIP_ID		0x77

static const struct regmap_config mt6377_regmap_config = {
	.reg_bits = 16,
	.val_bits = 8,
	.max_register = 0xffff,
	.fast_io = true,
};

static int mt6377_probe(struct spmi_device *sdev)
{
	struct device *dev = &sdev->dev;
	unsigned int hw_l, hw_h, sw_l, sw_h;
	struct regmap *regmap;
	int ret;

	regmap = devm_regmap_init_spmi_ext(sdev, &mt6377_regmap_config);
	if (IS_ERR(regmap))
		return dev_err_probe(dev, PTR_ERR(regmap), "cannot create regmap\n");

	ret = regmap_read(regmap, MT6377_HWCID_L, &hw_l);
	if (!ret)
		ret = regmap_read(regmap, MT6377_HWCID_H, &hw_h);
	if (!ret)
		ret = regmap_read(regmap, MT6377_SWCID_L, &sw_l);
	if (!ret)
		ret = regmap_read(regmap, MT6377_SWCID_H, &sw_h);
	if (ret)
		return dev_err_probe(dev, ret, "cannot read the chip ID\n");

	if (sw_h != MT6377_CHIP_ID)
		return dev_err_probe(dev, -ENODEV, "unexpected chip ID 0x%02x%02x\n",
				     sw_h, sw_l);
	dev_info(dev, "MT6377 HWCID 0x%02x%02x, SWCID 0x%02x%02x\n", hw_h, hw_l, sw_h, sw_l);

	return devm_of_platform_populate(dev);
}

static const struct of_device_id mt6377_of_match[] = {
	{ .compatible = "mediatek,mt6377" },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6377_of_match);

static struct spmi_driver mt6377_driver = {
	.probe = mt6377_probe,
	.driver = {
		.name = "mt6377",
		.of_match_table = mt6377_of_match,
	},
};
module_spmi_driver(mt6377_driver);

MODULE_DESCRIPTION("MediaTek MT6377 SPMI PMIC core");
MODULE_LICENSE("GPL");
