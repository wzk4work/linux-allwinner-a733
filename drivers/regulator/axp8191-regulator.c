// SPDX-License-Identifier: GPL-2.0-only
/* Minimal AXP8191 regulator support for A733 early boot. */
#include <linux/linear_range.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/regulator/driver.h>

#define AXP8191_DCDC_CTL1	0x10

static const struct regulator_ops axp8191_dcdc_ops = {
	.list_voltage = regulator_list_voltage_linear_range,
	.get_voltage_sel = regulator_get_voltage_sel_regmap,
	.set_voltage_sel = regulator_set_voltage_sel_regmap,
	.set_voltage_time_sel = regulator_set_voltage_time_sel,
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
};

static const struct regulator_ops axp8191_ldo_ops = {
	.list_voltage = regulator_list_voltage_linear,
	.get_voltage_sel = regulator_get_voltage_sel_regmap,
	.set_voltage_sel = regulator_set_voltage_sel_regmap,
	.set_voltage_time_sel = regulator_set_voltage_time_sel,
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
};

static const struct regulator_ops axp8191_fixed_ops = {};

static const struct regulator_ops axp8191_switch_ops = {
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
};

static const struct linear_range axp8191_dcdc1_ranges[] = {
	REGULATOR_LINEAR_RANGE(1000000, 0x00, 0x1c, 100000),
};
static const struct linear_range axp8191_dcdc2_ranges[] = {
	REGULATOR_LINEAR_RANGE(500000, 0x00, 0x46, 10000),
	REGULATOR_LINEAR_RANGE(1220000, 0x47, 0x57, 20000),
};
/* DCDC3, 4, 5 and 7 share DCDC2's voltage selector layout. */
static const struct linear_range axp8191_dcdc6_ranges[] = {
	REGULATOR_LINEAR_RANGE(500000, 0x00, 0x46, 10000),
	REGULATOR_LINEAR_RANGE(1220000, 0x47, 0x57, 20000),
	REGULATOR_LINEAR_RANGE(1800000, 0x58, 0x67, 20000),
	REGULATOR_LINEAR_RANGE(2440000, 0x68, 0x70, 40000),
};
static const struct linear_range axp8191_dcdc8_ranges[] = {
	REGULATOR_LINEAR_RANGE(500000, 0x00, 0x46, 10000),
	REGULATOR_LINEAR_RANGE(1220000, 0x47, 0x57, 20000),
	REGULATOR_LINEAR_RANGE(1900000, 0x58, 0x67, 100000),
};

#define AXP8191_DCDC(_id, _ranges, _n_voltages, _reg, _enable_reg, _bit) { \
	.name = "dcdc" #_id, .of_match = of_match_ptr("dcdc" #_id), \
	.regulators_node = of_match_ptr("regulators"), .id = _id, \
	.ops = &axp8191_dcdc_ops, .type = REGULATOR_VOLTAGE, \
	.owner = THIS_MODULE, .n_voltages = _n_voltages, \
	.linear_ranges = _ranges, .n_linear_ranges = ARRAY_SIZE(_ranges), \
	.vsel_reg = _reg, .vsel_mask = GENMASK(6, 0), \
	.enable_reg = _enable_reg, .enable_mask = BIT(_bit), \
}

#define AXP8191_SWITCH(_id, _bit) { \
	.name = "dc1sw" #_id, .of_match = of_match_ptr("dc1sw" #_id), \
	.regulators_node = of_match_ptr("regulators"), .id = 8 + _id, \
	.ops = &axp8191_switch_ops, .type = REGULATOR_VOLTAGE, \
	.owner = THIS_MODULE, .enable_reg = 0x11, .enable_mask = BIT(_bit), \
}

#define AXP8191_LDO(_name, _id, _min, _max, _step, _reg, _mask, _ereg, _bit) { \
	.name = _name, .of_match = of_match_ptr(_name), \
	.regulators_node = of_match_ptr("regulators"), .id = _id, \
	.ops = &axp8191_ldo_ops, .type = REGULATOR_VOLTAGE, \
	.owner = THIS_MODULE, .n_voltages = ((_max - _min) / _step) + 1, \
	.min_uV = _min, .uV_step = _step, .vsel_reg = _reg, \
	.vsel_mask = _mask, .enable_reg = _ereg, \
	.enable_mask = BIT(_bit), \
}

static const struct regulator_desc axp8191_regulators[] = {
	AXP8191_DCDC(1, axp8191_dcdc1_ranges, 0x1d, 0x12, 0x10, 0),
	AXP8191_DCDC(2, axp8191_dcdc2_ranges, 0x58, 0x13, 0x10, 1),
	AXP8191_DCDC(3, axp8191_dcdc2_ranges, 0x58, 0x14, 0x10, 2),
	AXP8191_DCDC(4, axp8191_dcdc2_ranges, 0x58, 0x15, 0x10, 3),
	AXP8191_DCDC(5, axp8191_dcdc2_ranges, 0x58, 0x16, 0x10, 4),
	AXP8191_DCDC(6, axp8191_dcdc6_ranges, 0x71, 0x17, 0x10, 5),
	AXP8191_DCDC(7, axp8191_dcdc2_ranges, 0x58, 0x18, 0x10, 6),
	AXP8191_DCDC(8, axp8191_dcdc8_ranges, 0x69, 0x19, 0x10, 7),
	AXP8191_DCDC(9, axp8191_dcdc8_ranges, 0x68, 0x1a, 0x11, 0),
	AXP8191_SWITCH(1, 3),
	AXP8191_SWITCH(2, 4),
	AXP8191_LDO("aldo1", 11, 500000, 3400000, 100000, 0x24, 0x1f, 0x20, 0),
	AXP8191_LDO("aldo2", 12, 500000, 3400000, 100000, 0x25, 0x1f, 0x20, 1),
	AXP8191_LDO("aldo3", 13, 500000, 3400000, 100000, 0x26, 0x1f, 0x20, 2),
	AXP8191_LDO("aldo4", 14, 500000, 3400000, 100000, 0x27, 0x1f, 0x20, 3),
	AXP8191_LDO("aldo5", 15, 500000, 3400000, 100000, 0x28, 0x1f, 0x20, 4),
	AXP8191_LDO("aldo6", 16, 500000, 3400000, 100000, 0x29, 0x1f, 0x20, 5),
	AXP8191_LDO("bldo1", 17, 500000, 3400000, 100000, 0x2a, 0x1f, 0x20, 6),
	AXP8191_LDO("bldo2", 18, 500000, 3400000, 100000, 0x2b, 0x1f, 0x20, 7),
	AXP8191_LDO("bldo3", 19, 500000, 3400000, 100000, 0x2c, 0x1f, 0x21, 0),
	AXP8191_LDO("bldo4", 20, 500000, 3400000, 100000, 0x2d, 0x1f, 0x21, 1),
	AXP8191_LDO("bldo5", 21, 500000, 3400000, 100000, 0x2e, 0x1f, 0x21, 2),
	AXP8191_LDO("cldo1", 22, 500000, 3400000, 100000, 0x2f, 0x1f, 0x21, 3),
	AXP8191_LDO("cldo2", 23, 500000, 3400000, 100000, 0x30, 0x1f, 0x21, 4),
	AXP8191_LDO("cldo3", 24, 500000, 3400000, 100000, 0x31, 0x1f, 0x21, 5),
	AXP8191_LDO("cldo4", 25, 500000, 3400000, 100000, 0x32, 0x1f, 0x21, 6),
	AXP8191_LDO("cldo5", 26, 500000, 3400000, 100000, 0x33, 0x1f, 0x21, 7),
	AXP8191_LDO("dldo1", 27, 500000, 3400000, 100000, 0x34, 0x1f, 0x22, 0),
	AXP8191_LDO("dldo2", 28, 500000, 3400000, 100000, 0x35, 0x1f, 0x22, 1),
	AXP8191_LDO("dldo3", 29, 500000, 3400000, 100000, 0x36, 0x1f, 0x22, 2),
	AXP8191_LDO("dldo4", 30, 500000, 3400000, 100000, 0x37, 0x1f, 0x22, 3),
	AXP8191_LDO("dldo5", 31, 500000, 3400000, 100000, 0x38, 0x1f, 0x22, 4),
	AXP8191_LDO("dldo6", 32, 500000, 3400000, 100000, 0x39, 0x1f, 0x22, 5),
	AXP8191_LDO("eldo1", 33, 500000, 1500000, 25000, 0x3a, 0x3f, 0x22, 6),
	AXP8191_LDO("eldo2", 34, 500000, 1500000, 25000, 0x3b, 0x3f, 0x22, 7),
	AXP8191_LDO("eldo3", 35, 500000, 1500000, 25000, 0x3c, 0x3f, 0x23, 0),
	AXP8191_LDO("eldo4", 36, 500000, 1500000, 25000, 0x3d, 0x3f, 0x23, 1),
	AXP8191_LDO("eldo5", 37, 500000, 1500000, 25000, 0x3e, 0x3f, 0x23, 2),
	AXP8191_LDO("eldo6", 38, 500000, 1500000, 25000, 0x3f, 0x3f, 0x23, 3),
	{
		.name = "rtcldo", .of_match = of_match_ptr("rtcldo"),
		.regulators_node = of_match_ptr("regulators"), .id = 39,
		.ops = &axp8191_fixed_ops, .type = REGULATOR_VOLTAGE,
		.owner = THIS_MODULE, .n_voltages = 1, .fixed_uV = 1800000,
	},
};

static int axp8191_regulator_probe(struct platform_device *pdev)
{
	struct regulator_config config = {
		.dev = pdev->dev.parent,
		.regmap = dev_get_regmap(pdev->dev.parent, NULL),
	};
	unsigned int i;

	if (!config.regmap)
		return dev_err_probe(&pdev->dev, -ENODEV,
				     "parent PMIC has no regmap\n");

	for (i = 0; i < ARRAY_SIZE(axp8191_regulators); i++) {
		struct regulator_dev *rdev;

		rdev = devm_regulator_register(&pdev->dev,
					       &axp8191_regulators[i], &config);
		if (IS_ERR(rdev))
			return dev_err_probe(&pdev->dev, PTR_ERR(rdev),
					     "failed to register %s\n",
					     axp8191_regulators[i].name);
	}

	return 0;
}

static struct platform_driver axp8191_regulator_driver = {
	.probe = axp8191_regulator_probe,
	.driver.name = "axp8191-regulator",
};
module_platform_driver(axp8191_regulator_driver);

MODULE_DESCRIPTION("X-Powers AXP8191 regulator driver");
MODULE_LICENSE("GPL");
