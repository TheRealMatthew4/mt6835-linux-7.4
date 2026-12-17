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
#include <linux/interrupt.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/regmap.h>
#include <linux/spmi.h>

#define MT6377_HWCID_L		0x08
#define MT6377_HWCID_H		0x09
#define MT6377_SWCID_L		0x0a
#define MT6377_SWCID_H		0x0b

#define MT6377_CHIP_ID		0x77

#define MT6377_PSC_TOP_INT_CON0		0x90f
#define MT6377_PSC_TOP_INT_STATUS0	0x915
#define MT6377_RCS_INT_DONE		0x41b

/*
 * Interrupt groups: each has enable registers 3 apart (the register and
 * its set/clear aliases) and write-1-to-clear status registers 1 apart.
 */
static const struct {
	u16 con0;
	u16 status0;
	u8 num_regs;
} mt6377_irq_groups[] = {
	{ 0x1411, 0x1419, 2 },	/* BUCK */
	{ 0x1b11, 0x1b2f, 5 },	/* LDO */
	{ MT6377_PSC_TOP_INT_CON0, MT6377_PSC_TOP_INT_STATUS0, 1 },	/* PSC */
	{ 0x003e, 0x004a, 2 },	/* MISC */
	{ 0x0f92, 0x0f9e, 2 },	/* HK */
	{ 0x0528, 0x0534, 1 },	/* SCK */
	{ 0x0c24, 0x0c36, 3 },	/* BM */
	{ 0x231d, 0x2323, 1 },	/* AUD */
};

/*
 * Only the PSC group (power and home keys, battery and charger detection)
 * is supported; its hardware interrupt numbers follow the PMIC's numbering
 * of all groups, in which PSC starts at 56.
 */
#define MT6377_IRQ_PSC(n)	[56 + (n)] = { .reg_offset = 0, .mask = BIT(n) }

static const struct regmap_irq mt6377_irqs[] = {
	MT6377_IRQ_PSC(0),	/* PWRKEY */
	MT6377_IRQ_PSC(1),	/* HOMEKEY */
	MT6377_IRQ_PSC(2),	/* PWRKEY_R */
	MT6377_IRQ_PSC(3),	/* HOMEKEY_R */
	MT6377_IRQ_PSC(4),	/* LBAT */
	MT6377_IRQ_PSC(5),	/* CHRDET */
	MT6377_IRQ_PSC(6),	/* CHRDET_EDGE */
	MT6377_IRQ_PSC(7),	/* VCDT_HV_DET */
};

/* Tell the PMIC that its interrupt request has been serviced. */
static int mt6377_irq_done(void *data)
{
	return regmap_write(data, MT6377_RCS_INT_DONE, 1);
}

static const struct regmap_irq_chip mt6377_irq_chip_template = {
	.name = "mt6377",
	.irqs = mt6377_irqs,
	.num_irqs = ARRAY_SIZE(mt6377_irqs),
	.num_regs = 1,
	.status_base = MT6377_PSC_TOP_INT_STATUS0,
	.ack_base = MT6377_PSC_TOP_INT_STATUS0,
	.unmask_base = MT6377_PSC_TOP_INT_CON0,
	.init_ack_masked = true,
	.handle_post_irq = mt6377_irq_done,
};

static int mt6377_irq_init(struct device *dev, struct regmap *regmap)
{
	struct regmap_irq_chip_data *irq_data;
	struct regmap_irq_chip *chip;
	unsigned int i, j;
	int irq, ret;

	if (!of_property_present(dev->of_node, "interrupts"))
		return 0;

	irq = of_irq_get(dev->of_node, 0);
	if (irq < 0)
		return dev_err_probe(dev, irq, "cannot get the interrupt\n");

	/*
	 * Start from a quiet PMIC: whatever the bootloader enabled is
	 * disabled and every pending status cleared, or a source nothing
	 * handles would keep requesting service.
	 */
	for (i = 0; i < ARRAY_SIZE(mt6377_irq_groups); i++) {
		for (j = 0; j < mt6377_irq_groups[i].num_regs; j++) {
			ret = regmap_write(regmap, mt6377_irq_groups[i].con0 + 3 * j, 0);
			if (!ret)
				ret = regmap_write(regmap,
						   mt6377_irq_groups[i].status0 + j, 0xff);
			if (ret)
				return ret;
		}
	}
	ret = mt6377_irq_done(regmap);
	if (ret)
		return ret;

	chip = devm_kmemdup(dev, &mt6377_irq_chip_template, sizeof(*chip), GFP_KERNEL);
	if (!chip)
		return -ENOMEM;
	chip->irq_drv_data = regmap;

	return devm_regmap_add_irq_chip_fwnode(dev, dev_fwnode(dev), regmap, irq,
					       IRQF_ONESHOT, 0, chip, &irq_data);
}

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

	ret = mt6377_irq_init(dev, regmap);
	if (ret)
		return ret;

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
