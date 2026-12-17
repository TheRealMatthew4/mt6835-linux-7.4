// SPDX-License-Identifier: GPL-2.0-only
/*
 * MediaTek MT6377 PMIC efuse (OTP) driver
 *
 * The MT6377 efuse holds factory calibration data, such as the trims of the
 * PMIC's internal temperature sensors. It is not mapped into the register
 * space: each 16-bit row is fetched through a software-triggered read engine.
 */

#include <linux/bits.h>
#include <linux/cleanup.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/nvmem-provider.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>

/* Clock gating; each register has SET and CLR aliases at +1 and +2 */
#define MT6377_TOP_CKPDN_CON1_SET	0x110
#define MT6377_TOP_CKPDN_CON1_CLR	0x111
#define MT6377_RG_EFUSE_CK_PDN		BIT(4)
#define MT6377_TOP_CKHWEN_CON0_SET	0x122
#define MT6377_TOP_CKHWEN_CON0_CLR	0x123
#define MT6377_RG_EFUSE_CK_PDN_HWEN	BIT(0)

/* Read engine */
#define MT6377_OTP_CON0			0x38a	/* byte address of the row */
#define MT6377_OTP_CON10		0x394	/* a toggle starts a read */
#define MT6377_RG_OTP_RD_TRIG		BIT(0)
#define MT6377_OTP_CON13		0x397	/* software read mode */
#define MT6377_RG_OTP_RD_SW		BIT(0)
#define MT6377_OTP_CON14		0x398	/* row data, low then high byte */
#define MT6377_OTP_CON16		0x39a
#define MT6377_RG_OTP_RD_BUSY		BIT(0)

#define MT6377_EFUSE_SIZE		256
#define MT6377_EFUSE_ROW_BYTES		2

#define MT6377_EFUSE_TRIG_DELAY_US	40
#define MT6377_EFUSE_POLL_US		50
#define MT6377_EFUSE_TIMEOUT_US		30000
#define MT6377_EFUSE_DOUT_DELAY_US	30

struct mt6377_efuse {
	struct device *dev;
	struct regmap *regmap;
	struct mutex lock;	/* serialises use of the read engine */
};

static int mt6377_efuse_read_row(struct mt6377_efuse *efuse,
				 unsigned int offset, u16 *val)
{
	struct regmap *regmap = efuse->regmap;
	unsigned int trig, busy;
	u8 dout[2];
	int ret;

	ret = regmap_write(regmap, MT6377_OTP_CON0, offset);
	if (ret)
		return ret;

	/*
	 * A read starts on a change of the trigger bit, in either direction.
	 * The bootloader leaves it in whichever state its last read left it.
	 */
	ret = regmap_read(regmap, MT6377_OTP_CON10, &trig);
	if (ret)
		return ret;

	udelay(MT6377_EFUSE_TRIG_DELAY_US);
	ret = regmap_write(regmap, MT6377_OTP_CON10,
			   (trig & MT6377_RG_OTP_RD_TRIG) ^ MT6377_RG_OTP_RD_TRIG);
	if (ret)
		return ret;

	udelay(MT6377_EFUSE_POLL_US);
	ret = regmap_read_poll_timeout(regmap, MT6377_OTP_CON16, busy,
				       !(busy & MT6377_RG_OTP_RD_BUSY),
				       MT6377_EFUSE_POLL_US,
				       MT6377_EFUSE_TIMEOUT_US);
	if (ret) {
		dev_err(efuse->dev, "read of row 0x%02x timed out\n", offset);
		return ret;
	}

	/* The data register settles some time after busy drops */
	udelay(MT6377_EFUSE_DOUT_DELAY_US);
	ret = regmap_bulk_read(regmap, MT6377_OTP_CON14, dout, sizeof(dout));
	if (ret)
		return ret;

	*val = dout[0] | (dout[1] << 8);
	return 0;
}

static int mt6377_efuse_read(void *context, unsigned int offset, void *val,
			     size_t bytes)
{
	struct mt6377_efuse *efuse = context;
	struct regmap *regmap = efuse->regmap;
	unsigned int end = offset + bytes;
	__le16 *buf = val;
	int ret, ret2;
	u16 row;

	guard(mutex)(&efuse->lock);

	/* Run the engine clock under software control for the duration */
	ret = regmap_write(regmap, MT6377_TOP_CKHWEN_CON0_CLR,
			   MT6377_RG_EFUSE_CK_PDN_HWEN);
	if (!ret)
		ret = regmap_write(regmap, MT6377_TOP_CKPDN_CON1_CLR,
				   MT6377_RG_EFUSE_CK_PDN);
	if (!ret)
		ret = regmap_write(regmap, MT6377_OTP_CON13, MT6377_RG_OTP_RD_SW);

	for (; !ret && offset < end; offset += MT6377_EFUSE_ROW_BYTES) {
		ret = mt6377_efuse_read_row(efuse, offset, &row);
		if (!ret)
			*buf++ = cpu_to_le16(row);
	}

	/* Hand the clock back to hardware control, gated */
	ret2 = regmap_write(regmap, MT6377_OTP_CON13, 0);
	if (!ret2)
		ret2 = regmap_write(regmap, MT6377_TOP_CKHWEN_CON0_SET,
				    MT6377_RG_EFUSE_CK_PDN_HWEN);
	if (!ret2)
		ret2 = regmap_write(regmap, MT6377_TOP_CKPDN_CON1_SET,
				    MT6377_RG_EFUSE_CK_PDN);

	return ret ?: ret2;
}

static int mt6377_efuse_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct nvmem_config config = {
		.name = "mt6377-efuse",
		.id = NVMEM_DEVID_NONE,
		.owner = THIS_MODULE,
		.read_only = true,
		.stride = MT6377_EFUSE_ROW_BYTES,
		.word_size = MT6377_EFUSE_ROW_BYTES,
		.size = MT6377_EFUSE_SIZE,
		.reg_read = mt6377_efuse_read,
	};
	struct mt6377_efuse *efuse;
	struct nvmem_device *nvmem;
	int ret;

	efuse = devm_kzalloc(dev, sizeof(*efuse), GFP_KERNEL);
	if (!efuse)
		return -ENOMEM;

	efuse->dev = dev;
	efuse->regmap = dev_get_regmap(dev->parent, NULL);
	if (!efuse->regmap)
		return dev_err_probe(dev, -ENODEV, "no parent regmap\n");

	ret = devm_mutex_init(dev, &efuse->lock);
	if (ret)
		return ret;

	config.dev = dev;
	config.priv = efuse;
	nvmem = devm_nvmem_register(dev, &config);

	return PTR_ERR_OR_ZERO(nvmem);
}

static const struct of_device_id mt6377_efuse_of_match[] = {
	{ .compatible = "mediatek,mt6377-efuse" },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6377_efuse_of_match);

static struct platform_driver mt6377_efuse_driver = {
	.probe = mt6377_efuse_probe,
	.driver = {
		.name = "mt6377-efuse",
		.of_match_table = mt6377_efuse_of_match,
	},
};
module_platform_driver(mt6377_efuse_driver);

MODULE_DESCRIPTION("MediaTek MT6377 PMIC efuse driver");
MODULE_LICENSE("GPL");
