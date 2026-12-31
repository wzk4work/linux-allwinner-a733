// SPDX-License-Identifier: GPL-2.0-only
/*
 * Minimal AXP8191 MFD core.
 *
 * The AXP8191 on the A733 board powers essential SoC and storage rails.
 * Keep this first upstream-porting stage deliberately small: I2C/regmap and
 * the regulator child only.  IRQ, PEK, ADC and charger support stay out of
 * the early boot path until they have individual, reviewable drivers.
 */
#include <linux/i2c.h>
#include <linux/mfd/core.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regmap.h>

#define AXP8191_MAX_REGISTER	0x7f

static bool axp8191_volatile_reg(struct device *dev, unsigned int reg)
{
	return reg >= 0x40 && reg <= 0x4b;
}

static const struct regmap_config axp8191_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = AXP8191_MAX_REGISTER,
	.volatile_reg = axp8191_volatile_reg,
	.cache_type = REGCACHE_MAPLE,
};

static const struct mfd_cell axp8191_cells[] = {
	{ .name = "axp8191-regulator" },
};

static int axp8191_probe(struct i2c_client *i2c)
{
	struct regmap *regmap;
	unsigned int chip_id;
	int ret;

	regmap = devm_regmap_init_i2c(i2c, &axp8191_regmap_config);
	if (IS_ERR(regmap))
		return dev_err_probe(&i2c->dev, PTR_ERR(regmap),
				     "failed to initialise regmap\n");

	ret = regmap_read(regmap, 0x0e, &chip_id);
	if (ret)
		return dev_err_probe(&i2c->dev, ret, "failed to read chip ID\n");

	dev_info(&i2c->dev, "AXP8191 chip ID %#x\n", chip_id);
	return devm_mfd_add_devices(&i2c->dev, PLATFORM_DEVID_AUTO,
				    axp8191_cells, ARRAY_SIZE(axp8191_cells),
				    NULL, 0, NULL);
}

static const struct of_device_id axp8191_of_match[] = {
	{ .compatible = "x-powers,axp8191" },
	{ }
};
MODULE_DEVICE_TABLE(of, axp8191_of_match);

static struct i2c_driver axp8191_driver = {
	.driver = {
		.name = "axp8191",
		.of_match_table = axp8191_of_match,
	},
	.probe = axp8191_probe,
};
module_i2c_driver(axp8191_driver);

MODULE_DESCRIPTION("X-Powers AXP8191 PMIC core");
MODULE_LICENSE("GPL");
