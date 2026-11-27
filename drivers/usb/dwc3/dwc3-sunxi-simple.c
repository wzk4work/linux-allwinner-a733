// SPDX-License-Identifier: GPL-2.0
/*
 * Simple DWC3 glue wrapper for Allwinner A733 (sun60iw2) usbc2 / xhci2
 */
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/usb/typec.h>

struct dwc3_sunxi_simple {
	struct regulator *vbus;
	struct phy *u3phy;
};

static int dwc3_sunxi_simple_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct dwc3_sunxi_simple *glue;
	struct device_node *child;
	int ret;

	glue = devm_kzalloc(dev, sizeof(*glue), GFP_KERNEL);
	if (!glue)
		return -ENOMEM;

	glue->vbus = devm_regulator_get_optional(dev, "drvvbus");
	if (IS_ERR(glue->vbus)) {
		if (PTR_ERR(glue->vbus) == -EPROBE_DEFER)
			return -EPROBE_DEFER;
		glue->vbus = NULL;
	}
	if (glue->vbus) {
		ret = regulator_enable(glue->vbus);
		if (ret)
			dev_warn(dev, "failed to enable drvvbus: %d\n", ret);
	}

	child = of_get_compatible_child(dev->of_node, "snps,dwc3");
	if (child) {
		glue->u3phy = devm_of_phy_get(dev, child, "usb3-phy");
		of_node_put(child);
		if (IS_ERR(glue->u3phy)) {
			if (PTR_ERR(glue->u3phy) == -EPROBE_DEFER) {
				if (glue->vbus)
					regulator_disable(glue->vbus);
				return -EPROBE_DEFER;
			}
			glue->u3phy = NULL;
		} else {
			phy_set_mode_ext(glue->u3phy, PHY_MODE_USB_HOST_SS,
					 TYPEC_ORIENTATION_NORMAL);
		}
	}

	platform_set_drvdata(pdev, glue);
	return devm_of_platform_populate(dev);
}

static void dwc3_sunxi_simple_remove(struct platform_device *pdev)
{
	struct dwc3_sunxi_simple *glue = platform_get_drvdata(pdev);

	if (glue && glue->vbus)
		regulator_disable(glue->vbus);
}

static const struct of_device_id dwc3_sunxi_simple_match[] = {
	{ .compatible = "allwinner,sunxi-plat-dwc3" },
	{ }
};
MODULE_DEVICE_TABLE(of, dwc3_sunxi_simple_match);

static struct platform_driver dwc3_sunxi_simple_driver = {
	.probe	= dwc3_sunxi_simple_probe,
	.remove	= dwc3_sunxi_simple_remove,
	.driver	= {
		.name		= "dwc3-sunxi-simple",
		.of_match_table	= dwc3_sunxi_simple_match,
	},
};
module_platform_driver(dwc3_sunxi_simple_driver);

MODULE_DESCRIPTION("Allwinner A733 DWC3 glue driver");
MODULE_LICENSE("GPL");
