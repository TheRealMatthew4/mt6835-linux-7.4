// SPDX-License-Identifier: GPL-2.0
/*
 * Voltage tables from MediaTek's MT6377 regulator driver:
 * Copyright (c) 2022 MediaTek Inc.
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * MediaTek MT6377 PMIC regulators
 *
 * The MT6377 has eight bucks (VBUCK1-6, VS1, VS2), a PA buck (VPA), four
 * SRAM LDOs and about thirty further LDOs. Its registers are reached
 * through the regmap of the parent SPMI PMIC device.
 *
 * Each output is switched through its enable request bit and set through
 * its voltage selection register. Bucks and LDOs can additionally be
 * switched by hardware (operating-mode control by the SoC's power manager),
 * which the request bits do not show. Operating modes, low-power modes and
 * the per-output calibration trims are not handled.
 */

#include <linux/err.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/mt6377-regulator.h>

enum mt6377_regulator_id {
	MT6377_ID_VBUCK1,
	MT6377_ID_VBUCK2,
	MT6377_ID_VBUCK3,
	MT6377_ID_VBUCK4,
	MT6377_ID_VBUCK5,
	MT6377_ID_VBUCK6,
	MT6377_ID_VS1,
	MT6377_ID_VS2,
	MT6377_ID_VPA,
	MT6377_ID_VSRAM_MD,
	MT6377_ID_VSRAM_PROC1,
	MT6377_ID_VSRAM_PROC2,
	MT6377_ID_VSRAM_OTHERS,
	MT6377_ID_VA12,
	MT6377_ID_VAUD18,
	MT6377_ID_VAUD28,
	MT6377_ID_VAUX18,
	MT6377_ID_VBIF28,
	MT6377_ID_VCN33_1,
	MT6377_ID_VCN33_2,
	MT6377_ID_VCN18,
	MT6377_ID_VRFCK,
	MT6377_ID_VBBCK,
	MT6377_ID_VXO22,
	MT6377_ID_VM18,
	MT6377_ID_VEFUSE,
	MT6377_ID_VEMC,
	MT6377_ID_VUFS,
	MT6377_ID_VIO18,
	MT6377_ID_VRF18,
	MT6377_ID_VRF12,
	MT6377_ID_VRF09,
	MT6377_ID_VRFVA12,
	MT6377_ID_VRFIO18,
	MT6377_ID_VMCH,
	MT6377_ID_VMC,
	MT6377_ID_VUSB,
	MT6377_ID_VIBR,
	MT6377_ID_VIO28,
	MT6377_ID_VFP,
	MT6377_ID_VTP,
	MT6377_MAX_REGULATOR,
};

/* VBUCK1-6: 0 V + 6.25 mV steps */
static const struct linear_range mt6377_vbuck_ranges[] = {
	REGULATOR_LINEAR_RANGE(0, 0, 191, 6250),
};

/* VS1: 0 V + 12.5 mV steps */
static const struct linear_range mt6377_vs1_ranges[] = {
	REGULATOR_LINEAR_RANGE(0, 0, 176, 12500),
};

/* VS2: 0 V + 12.5 mV steps */
static const struct linear_range mt6377_vs2_ranges[] = {
	REGULATOR_LINEAR_RANGE(0, 0, 128, 12500),
};

/* VPA: 0.5 V + 50 mV steps */
static const struct linear_range mt6377_vpa_ranges[] = {
	REGULATOR_LINEAR_RANGE(500000, 0, 62, 50000),
};

/* VSRAM_*: 0.5 V + 6.25 mV steps */
static const struct linear_range mt6377_vsram_ranges[] = {
	REGULATOR_LINEAR_RANGE(500000, 0, 127, 6250),
};

/* LDO voltage tables; 0 marks a reserved selector. */
static const unsigned int mt6377_volt_table0[] = {
	0, 0, 0, 0, 0, 1100000, 1200000, 1300000,
};

static const unsigned int mt6377_volt_table1[] = {
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 1700000, 1800000, 1900000,
};

static const unsigned int mt6377_volt_table2[] = {
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 2700000, 2800000, 2900000,
};

static const unsigned int mt6377_volt_table3[] = {
	1800000, 1900000,
};

static const unsigned int mt6377_volt_table4[] = {
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 2800000, 0, 0, 0, 3300000, 3400000, 3500000,
};

static const unsigned int mt6377_volt_table5[] = {
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 1600000, 1700000, 1800000,
};

static const unsigned int mt6377_volt_table6[] = {
	1240000, 1600000,
};

static const unsigned int mt6377_volt_table7[] = {
	1200000, 1240000, 1260000, 1290000,
};

static const unsigned int mt6377_volt_table8[] = {
	1800000, 0, 0, 0, 2200000,
};

static const unsigned int mt6377_volt_table10[] = {
	1200000, 1300000, 1500000, 1700000, 1800000, 2000000, 2500000, 2600000,
	2700000, 2800000, 2900000, 3000000, 3100000, 3300000, 3400000, 3500000,
};

static const unsigned int mt6377_volt_table11[] = {
	0, 0, 1100000, 1200000, 1300000,
};

static const unsigned int mt6377_volt_table12[] = {
	900000, 1000000,
};

static const unsigned int mt6377_volt_table13[] = {
	0, 0, 0, 1700000, 1800000, 0, 0, 0,
	0, 0, 2900000, 3000000, 0, 3300000,
};

static const unsigned int mt6377_volt_table14[] = {
	0, 0, 0, 1700000, 1800000, 0, 0, 0,
	0, 0, 2900000, 3000000,
};

static const unsigned int mt6377_volt_table15[] = {
	1200000, 1300000, 1500000, 0, 1800000, 2000000, 0, 0,
	0, 2800000, 0, 3000000, 0, 3300000,
};

/*
 * VEMC has two voltage selection registers next to each other; a hardware
 * strap, read back in VM_MODE, decides which one is in use. Returns the
 * address of the live one.
 */
static int mt6377_vemc_vsel_reg(struct regulator_dev *rdev, unsigned int *reg)
{
	unsigned int mode;
	int ret;

	ret = regmap_read(rdev->regmap, MT6377_VM_MODE_ADDR, &mode);
	if (ret)
		return ret;
	if (mode > 1) {
		dev_err(&rdev->dev, "unexpected VM_MODE 0x%x\n", mode);
		return -EINVAL;
	}

	*reg = rdev->desc->vsel_reg + mode;
	return 0;
}

static int mt6377_vemc_get_voltage_sel(struct regulator_dev *rdev)
{
	unsigned int reg, sel;
	int ret;

	ret = mt6377_vemc_vsel_reg(rdev, &reg);
	if (ret)
		return ret;

	ret = regmap_read(rdev->regmap, reg, &sel);
	if (ret)
		return ret;

	return (sel & rdev->desc->vsel_mask) >> (ffs(rdev->desc->vsel_mask) - 1);
}

static int mt6377_vemc_set_voltage_sel(struct regulator_dev *rdev,
				       unsigned int sel)
{
	unsigned int reg;
	int ret;

	ret = mt6377_vemc_vsel_reg(rdev, &reg);
	if (ret)
		return ret;

	sel <<= ffs(rdev->desc->vsel_mask) - 1;
	return regmap_update_bits(rdev->regmap, reg, rdev->desc->vsel_mask, sel);
}

static const struct regulator_ops mt6377_range_ops = {
	.list_voltage = regulator_list_voltage_linear_range,
	.map_voltage = regulator_map_voltage_linear_range,
	.get_voltage_sel = regulator_get_voltage_sel_regmap,
	.set_voltage_sel = regulator_set_voltage_sel_regmap,
	.set_voltage_time_sel = regulator_set_voltage_time_sel,
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
};

/* LDO tables contain reserved (0 uV) selectors, so they are searched. */
static const struct regulator_ops mt6377_table_ops = {
	.list_voltage = regulator_list_voltage_table,
	.map_voltage = regulator_map_voltage_iterate,
	.get_voltage_sel = regulator_get_voltage_sel_regmap,
	.set_voltage_sel = regulator_set_voltage_sel_regmap,
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
};

static const struct regulator_ops mt6377_vemc_ops = {
	.list_voltage = regulator_list_voltage_table,
	.map_voltage = regulator_map_voltage_iterate,
	.get_voltage_sel = mt6377_vemc_get_voltage_sel,
	.set_voltage_sel = mt6377_vemc_set_voltage_sel,
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
};

static const struct regulator_ops mt6377_fixed_ops = {
	.list_voltage = regulator_list_voltage_linear,
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
};

#define MT6377_RANGE(_id, _match, _ranges, _nvolt, _en_reg, _en_bit,	\
		     _vsel_reg, _vsel_mask)				\
	[MT6377_ID_##_id] = {						\
		.name = #_id,						\
		.of_match = _match,			\
		.ops = &mt6377_range_ops,				\
		.type = REGULATOR_VOLTAGE,				\
		.id = MT6377_ID_##_id,					\
		.owner = THIS_MODULE,					\
		.n_voltages = _nvolt,					\
		.linear_ranges = _ranges,				\
		.n_linear_ranges = ARRAY_SIZE(_ranges),			\
		.enable_reg = _en_reg,					\
		.enable_mask = BIT(_en_bit),				\
		.vsel_reg = _vsel_reg,					\
		.vsel_mask = _vsel_mask,				\
	}

#define MT6377_BUCK(_id, _match, _ranges, _nvolt)			\
	MT6377_RANGE(_id, _match, _ranges, _nvolt,			\
		     MT6377_RG_BUCK_##_id##_EN_ADDR,			\
		     MT6377_RG_BUCK_##_id##_EN_SHIFT,			\
		     MT6377_RG_BUCK_##_id##_VOSEL_ADDR,			\
		     MT6377_RG_BUCK_##_id##_VOSEL_MASK)

#define MT6377_VSRAM(_id, _match)					\
	MT6377_RANGE(_id, _match, mt6377_vsram_ranges, 128,		\
		     MT6377_RG_LDO_##_id##_EN_ADDR,			\
		     MT6377_RG_LDO_##_id##_EN_SHIFT,			\
		     MT6377_RG_LDO_##_id##_VOSEL_ADDR,			\
		     MT6377_RG_LDO_##_id##_VOSEL_MASK)

#define MT6377_LDO_OPS(_id, _match, _ops, _table, _vsel_reg, _vsel_mask) \
	[MT6377_ID_##_id] = {						\
		.name = #_id,						\
		.of_match = _match,			\
		.ops = &_ops,						\
		.type = REGULATOR_VOLTAGE,				\
		.id = MT6377_ID_##_id,					\
		.owner = THIS_MODULE,					\
		.n_voltages = ARRAY_SIZE(_table),			\
		.volt_table = _table,					\
		.enable_reg = MT6377_RG_LDO_##_id##_EN_ADDR,		\
		.enable_mask = BIT(MT6377_RG_LDO_##_id##_EN_SHIFT),	\
		.vsel_reg = _vsel_reg,					\
		.vsel_mask = _vsel_mask,				\
	}

#define MT6377_LDO(_id, _match, _table)					\
	MT6377_LDO_OPS(_id, _match, mt6377_table_ops, _table,		\
		       MT6377_RG_##_id##_VOSEL_ADDR,			\
		       MT6377_RG_##_id##_VOSEL_MASK)

static const struct regulator_desc mt6377_regulators[] = {
	MT6377_BUCK(VBUCK1, "vbuck1", mt6377_vbuck_ranges, 192),
	MT6377_BUCK(VBUCK2, "vbuck2", mt6377_vbuck_ranges, 192),
	MT6377_BUCK(VBUCK3, "vbuck3", mt6377_vbuck_ranges, 192),
	MT6377_BUCK(VBUCK4, "vbuck4", mt6377_vbuck_ranges, 192),
	MT6377_BUCK(VBUCK5, "vbuck5", mt6377_vbuck_ranges, 192),
	MT6377_BUCK(VBUCK6, "vbuck6", mt6377_vbuck_ranges, 192),
	MT6377_BUCK(VS1, "vs1", mt6377_vs1_ranges, 177),
	MT6377_BUCK(VS2, "vs2", mt6377_vs2_ranges, 129),
	MT6377_BUCK(VPA, "vpa", mt6377_vpa_ranges, 63),
	MT6377_VSRAM(VSRAM_MD, "vsram-md"),
	MT6377_VSRAM(VSRAM_PROC1, "vsram-proc1"),
	MT6377_VSRAM(VSRAM_PROC2, "vsram-proc2"),
	MT6377_VSRAM(VSRAM_OTHERS, "vsram-others"),
	MT6377_LDO(VA12, "va12", mt6377_volt_table0),
	MT6377_LDO(VAUD18, "vaud18", mt6377_volt_table1),
	MT6377_LDO(VAUD28, "vaud28", mt6377_volt_table2),
	MT6377_LDO(VAUX18, "vaux18", mt6377_volt_table3),
	MT6377_LDO(VBIF28, "vbif28", mt6377_volt_table2),
	MT6377_LDO(VCN33_1, "vcn33-1", mt6377_volt_table4),
	MT6377_LDO(VCN33_2, "vcn33-2", mt6377_volt_table4),
	MT6377_LDO(VCN18, "vcn18", mt6377_volt_table5),
	MT6377_LDO(VRFCK, "vrfck", mt6377_volt_table6),
	MT6377_LDO(VBBCK, "vbbck", mt6377_volt_table7),
	MT6377_LDO(VXO22, "vxo22", mt6377_volt_table8),
	MT6377_LDO(VM18, "vm18", mt6377_volt_table1),
	MT6377_LDO(VEFUSE, "vefuse", mt6377_volt_table1),
	MT6377_LDO_OPS(VEMC, "vemc", mt6377_vemc_ops, mt6377_volt_table10,
		       MT6377_RG_VEMC_VOSEL_0_ADDR, MT6377_RG_VEMC_VOSEL_0_MASK),
	MT6377_LDO(VUFS, "vufs", mt6377_volt_table1),
	MT6377_LDO(VIO18, "vio18", mt6377_volt_table1),
	MT6377_LDO(VRF18, "vrf18", mt6377_volt_table1),
	MT6377_LDO(VRF12, "vrf12", mt6377_volt_table11),
	MT6377_LDO(VRF09, "vrf09", mt6377_volt_table12),
	MT6377_LDO(VRFVA12, "vrfva12", mt6377_volt_table0),
	MT6377_LDO(VRFIO18, "vrfio18", mt6377_volt_table1),
	MT6377_LDO(VMCH, "vmch", mt6377_volt_table13),
	MT6377_LDO(VMC, "vmc", mt6377_volt_table14),
	[MT6377_ID_VUSB] = {
		.name = "VUSB",
		.of_match = "vusb",
		.ops = &mt6377_fixed_ops,
		.type = REGULATOR_VOLTAGE,
		.id = MT6377_ID_VUSB,
		.owner = THIS_MODULE,
		.n_voltages = 1,
		.min_uV = 3000000,
		.fixed_uV = 3000000,
		.enable_reg = MT6377_RG_LDO_VUSB_EN_ADDR,
		.enable_mask = BIT(0),
	},
	MT6377_LDO(VIBR, "vibr", mt6377_volt_table15),
	MT6377_LDO(VIO28, "vio28", mt6377_volt_table15),
	MT6377_LDO(VFP, "vfp", mt6377_volt_table15),
	MT6377_LDO(VTP, "vtp", mt6377_volt_table15),
};

/*
 * Bring-up only: the hardware status register of each output (actual
 * enable and low-power state, which can differ from the request bits when
 * the SoC's power manager controls an output), logged with the request
 * bit and the voltage selection at probe.
 */
static const u16 mt6377_status_reg[MT6377_MAX_REGULATOR] = {
	[MT6377_ID_VBUCK1] = MT6377_DA_VBUCK1_EN_ADDR,
	[MT6377_ID_VBUCK2] = MT6377_DA_VBUCK2_EN_ADDR,
	[MT6377_ID_VBUCK3] = MT6377_DA_VBUCK3_EN_ADDR,
	[MT6377_ID_VBUCK4] = MT6377_DA_VBUCK4_EN_ADDR,
	[MT6377_ID_VBUCK5] = MT6377_DA_VBUCK5_EN_ADDR,
	[MT6377_ID_VBUCK6] = MT6377_DA_VBUCK6_EN_ADDR,
	[MT6377_ID_VS1] = MT6377_DA_VS1_EN_ADDR,
	[MT6377_ID_VS2] = MT6377_DA_VS2_EN_ADDR,
	[MT6377_ID_VSRAM_MD] = MT6377_DA_VSRAM_MD_B_LP_ADDR,
	[MT6377_ID_VSRAM_PROC1] = MT6377_DA_VSRAM_PROC1_B_LP_ADDR,
	[MT6377_ID_VSRAM_PROC2] = MT6377_DA_VSRAM_PROC2_B_LP_ADDR,
	[MT6377_ID_VSRAM_OTHERS] = MT6377_DA_VSRAM_OTHERS_B_LP_ADDR,
	[MT6377_ID_VA12] = MT6377_DA_VA12_B_LP_ADDR,
	[MT6377_ID_VAUD18] = MT6377_DA_VAUD18_B_LP_ADDR,
	[MT6377_ID_VAUD28] = MT6377_DA_VAUD28_B_LP_ADDR,
	[MT6377_ID_VAUX18] = MT6377_DA_VAUX18_B_LP_ADDR,
	[MT6377_ID_VBIF28] = MT6377_DA_VBIF28_B_LP_ADDR,
	[MT6377_ID_VCN33_1] = MT6377_DA_VCN33_1_B_LP_ADDR,
	[MT6377_ID_VCN33_2] = MT6377_DA_VCN33_2_B_LP_ADDR,
	[MT6377_ID_VCN18] = MT6377_DA_VCN18_B_LP_ADDR,
	[MT6377_ID_VRFCK] = MT6377_DA_VRFCK_B_LP_ADDR,
	[MT6377_ID_VBBCK] = MT6377_DA_VBBCK_B_LP_ADDR,
	[MT6377_ID_VXO22] = MT6377_DA_VXO22_B_LP_ADDR,
	[MT6377_ID_VM18] = MT6377_DA_VM18_B_LP_ADDR,
	[MT6377_ID_VEFUSE] = MT6377_DA_VEFUSE_B_LP_ADDR,
	[MT6377_ID_VEMC] = MT6377_DA_VEMC_B_LP_ADDR,
	[MT6377_ID_VUFS] = MT6377_DA_VUFS_B_LP_ADDR,
	[MT6377_ID_VIO18] = MT6377_DA_VIO18_B_LP_ADDR,
	[MT6377_ID_VRF18] = MT6377_DA_VRF18_B_LP_ADDR,
	[MT6377_ID_VRF12] = MT6377_DA_VRF12_B_LP_ADDR,
	[MT6377_ID_VRF09] = MT6377_DA_VRF09_B_LP_ADDR,
	[MT6377_ID_VRFVA12] = MT6377_DA_VRFVA12_B_LP_ADDR,
	[MT6377_ID_VRFIO18] = MT6377_DA_VRFIO18_B_LP_ADDR,
	[MT6377_ID_VMCH] = MT6377_DA_VMCH_B_LP_ADDR,
	[MT6377_ID_VMC] = MT6377_DA_VMC_B_LP_ADDR,
	[MT6377_ID_VUSB] = MT6377_DA_VUSB_B_LP_ADDR,
	[MT6377_ID_VIBR] = MT6377_DA_VIBR_B_LP_ADDR,
	[MT6377_ID_VIO28] = MT6377_DA_VIO28_B_LP_ADDR,
	[MT6377_ID_VFP] = MT6377_DA_VFP_B_LP_ADDR,
	[MT6377_ID_VTP] = MT6377_DA_VTP_B_LP_ADDR,
};

static void mt6377_dump_state(struct device *dev, struct regmap *regmap,
			      struct regulator_dev *rdev)
{
	const struct regulator_desc *desc = rdev->desc;
	unsigned int en = 0, vsel = 0, sta = 0, mode = 0;
	int sel = -1, uv = -1;

	regmap_read(regmap, desc->enable_reg, &en);
	if (desc->vsel_mask)
		regmap_read(regmap, desc->vsel_reg, &vsel);
	if (mt6377_status_reg[desc->id])
		regmap_read(regmap, mt6377_status_reg[desc->id], &sta);
	if (desc->ops->get_voltage_sel) {
		sel = desc->ops->get_voltage_sel(rdev);
		if (sel >= 0)
			uv = desc->ops->list_voltage(rdev, sel);
	} else if (desc->fixed_uV) {
		uv = desc->fixed_uV;
	}
	if (desc->id == MT6377_ID_VEMC)
		regmap_read(regmap, MT6377_VM_MODE_ADDR, &mode);
	dev_info(dev, "%-12s en[%04x]=%02x(%d) vsel[%04x]=%02x sel=%d %d uV sta=%02x%s\n",
		 desc->name, desc->enable_reg, en, !!(en & desc->enable_mask),
		 desc->vsel_reg, vsel, sel, uv, sta,
		 desc->id == MT6377_ID_VEMC ? (mode ? " vm_mode=1" : " vm_mode=0") : "");
}

static int mt6377_regulator_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct regulator_config config = {};
	struct regulator_dev *rdev;
	struct regmap *regmap;
	int i;

	regmap = dev_get_regmap(dev->parent, NULL);
	if (!regmap)
		return dev_err_probe(dev, -ENODEV, "no regmap from the PMIC\n");

	config.dev = dev;
	config.regmap = regmap;

	for (i = 0; i < ARRAY_SIZE(mt6377_regulators); i++) {
		rdev = devm_regulator_register(dev, &mt6377_regulators[i], &config);
		if (IS_ERR(rdev))
			return dev_err_probe(dev, PTR_ERR(rdev), "cannot register %s\n",
					     mt6377_regulators[i].name);
		mt6377_dump_state(dev, regmap, rdev);
	}

	return 0;
}

static const struct of_device_id mt6377_regulator_of_match[] = {
	{ .compatible = "mediatek,mt6377-regulator" },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6377_regulator_of_match);

static struct platform_driver mt6377_regulator_driver = {
	.probe = mt6377_regulator_probe,
	.driver = {
		.name = "mt6377-regulator",
		.probe_type = PROBE_PREFER_ASYNCHRONOUS,
		.of_match_table = mt6377_regulator_of_match,
	},
};
module_platform_driver(mt6377_regulator_driver);

MODULE_DESCRIPTION("MediaTek MT6377 PMIC regulators");
MODULE_LICENSE("GPL");
