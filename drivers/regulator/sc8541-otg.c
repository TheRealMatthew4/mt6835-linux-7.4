// SPDX-License-Identifier: GPL-2.0-only
/*
 * USB host power path through a SouthChip SC8541 charge pump.
 *
 * On boards where the pump's first input gate sits between the USB socket and
 * the charger, the charger's 5 V boost cannot reach the socket until the pump
 * is told to open that gate in reverse. This exposes the gate as a regulator
 * fed by the boost. The pump's charging functions are not touched.
 *
 * Copyright (c) 2026 TheRealMatthew4
 */
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/of_regulator.h>

#define SC8541_CTRL2		0x0f
#define   SC8541_OTG_EN		BIT(5)
#define SC8541_DEVICE_ID	0x22
#define   SC8541_ID		0x41
#define SC8541_ACDRV		0x40
#define   SC8541_ACDRV_MANUAL	BIT(6)
#define   SC8541_ACDRV1_EN	BIT(5)
#define   SC8541_ACDRV2_EN	BIT(4)

static int sc8541_otg_update(struct i2c_client *client, u8 reg, u8 mask, u8 val)
{
	int old = i2c_smbus_read_byte_data(client, reg);

	if (old < 0)
		return old;

	return i2c_smbus_write_byte_data(client, reg, (old & ~mask) | val);
}

/* back to the reset state: gates under the chip's own control, reverse mode off */
static int sc8541_otg_off(struct i2c_client *client)
{
	int ret;

	ret = sc8541_otg_update(client, SC8541_ACDRV,
				SC8541_ACDRV_MANUAL | SC8541_ACDRV1_EN | SC8541_ACDRV2_EN, 0);
	if (ret)
		return ret;

	return sc8541_otg_update(client, SC8541_CTRL2, SC8541_OTG_EN, 0);
}

static int sc8541_otg_enable(struct regulator_dev *rdev)
{
	struct i2c_client *client = rdev_get_drvdata(rdev);
	int ret;

	/* the order the stock kernel uses: reverse mode, manual gates, gate 1 */
	ret = sc8541_otg_update(client, SC8541_CTRL2, SC8541_OTG_EN, SC8541_OTG_EN);
	if (!ret)
		ret = sc8541_otg_update(client, SC8541_ACDRV,
					SC8541_ACDRV_MANUAL | SC8541_ACDRV2_EN, SC8541_ACDRV_MANUAL);
	if (!ret)
		ret = sc8541_otg_update(client, SC8541_ACDRV, SC8541_ACDRV1_EN, SC8541_ACDRV1_EN);
	if (ret)
		sc8541_otg_off(client);

	return ret;
}

static int sc8541_otg_disable(struct regulator_dev *rdev)
{
	return sc8541_otg_off(rdev_get_drvdata(rdev));
}

static int sc8541_otg_is_enabled(struct regulator_dev *rdev)
{
	int val = i2c_smbus_read_byte_data(rdev_get_drvdata(rdev), SC8541_ACDRV);

	return val < 0 ? val : !!(val & SC8541_ACDRV1_EN);
}

static const struct regulator_ops sc8541_otg_ops = {
	.enable = sc8541_otg_enable,
	.disable = sc8541_otg_disable,
	.is_enabled = sc8541_otg_is_enabled,
};

static const struct regulator_desc sc8541_otg_desc = {
	.name = "usb_otg_gate",
	.supply_name = "vin",
	.type = REGULATOR_VOLTAGE,
	.owner = THIS_MODULE,
	.ops = &sc8541_otg_ops,
};

static int sc8541_otg_probe(struct i2c_client *client)
{
	struct regulator_config cfg = {
		.dev = &client->dev,
		.of_node = client->dev.of_node,
		.driver_data = client,
	};
	int ret;

	ret = i2c_smbus_read_byte_data(client, SC8541_DEVICE_ID);
	if (ret < 0)
		return dev_err_probe(&client->dev, ret, "cannot read the chip id\n");
	if (ret != SC8541_ID)
		return dev_err_probe(&client->dev, -ENODEV, "unexpected chip id %#x\n", ret);

	/* these registers survive a restart, so a gate may have been left open */
	ret = sc8541_otg_off(client);
	if (ret)
		return ret;

	cfg.init_data = of_get_regulator_init_data(&client->dev, client->dev.of_node,
						   &sc8541_otg_desc);

	return PTR_ERR_OR_ZERO(devm_regulator_register(&client->dev, &sc8541_otg_desc, &cfg));
}

static void sc8541_otg_shutdown(struct i2c_client *client)
{
	sc8541_otg_off(client);
}

static const struct of_device_id sc8541_otg_of_match[] = {
	{ .compatible = "southchip,sc8541-otg-gate" },
	{ }
};
MODULE_DEVICE_TABLE(of, sc8541_otg_of_match);

static struct i2c_driver sc8541_otg_driver = {
	.driver = {
		.name = "sc8541-otg",
		.of_match_table = sc8541_otg_of_match,
	},
	.probe = sc8541_otg_probe,
	.shutdown = sc8541_otg_shutdown,
};
module_i2c_driver(sc8541_otg_driver);

MODULE_DESCRIPTION("SC8541 USB host power gate");
MODULE_LICENSE("GPL");
