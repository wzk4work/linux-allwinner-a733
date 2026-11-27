// SPDX-License-Identifier: GPL-2.0
/*
 * Allwinner A733 (sun60iw2) USB 2.0 Host PHY driver for generic EHCI/OHCI
 */
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/reset.h>

#define SUN60I_USB_PMU_IRQ_ENABLE	0x800
#define SUN60I_HCI_PHY_CTRL		0x810
#define SUN60I_OTG_PHY_CFG		0x420

#define PMU_PASSBY_BITS			(BIT(15) | BIT(11) | BIT(9) | BIT(8) | BIT(0))
#define PHY_CTRL_SIDDQ			BIT(3)
#define OTG_PHY_ROUTE_OTG		BIT(0)

struct sun60i_usb2_phy_port {
	struct phy *phy;
	void __iomem *hci_base;
	void __iomem *otg_base;
	struct clk *clk_hosc;
	struct clk *clk_sys;
	struct clk *clk_msi;
	struct reset_control *rst_phy;
	struct regulator *vbus;
	bool is_otg_port;
};

static int sun60i_usb2_phy_init(struct phy *phy)
{
	struct sun60i_usb2_phy_port *p = phy_get_drvdata(phy);
	u32 val;
	int ret;

	ret = clk_prepare_enable(p->clk_hosc);
	if (ret)
		return ret;
	ret = clk_prepare_enable(p->clk_sys);
	if (ret)
		return ret;
	ret = clk_prepare_enable(p->clk_msi);
	if (ret)
		return ret;
	ret = reset_control_deassert(p->rst_phy);
	if (ret)
		return ret;

	/* Power up USB2 PHY (clear SIDDQ) */
	val = readl(p->hci_base + SUN60I_HCI_PHY_CTRL);
	val &= ~PHY_CTRL_SIDDQ;
	writel(val, p->hci_base + SUN60I_HCI_PHY_CTRL);

	/* Route port 0 PHY from OTG to EHCI0/OHCI0 host */
	if (p->is_otg_port && p->otg_base) {
		val = readl(p->otg_base + SUN60I_OTG_PHY_CFG);
		val &= ~OTG_PHY_ROUTE_OTG;
		writel(val, p->otg_base + SUN60I_OTG_PHY_CFG);
	}

	/* Enable AHB INCR16/INCR4/align + ULPI/UTMI passby + OHCI bulk bypass */
	val = readl(p->hci_base + SUN60I_USB_PMU_IRQ_ENABLE);
	val |= PMU_PASSBY_BITS;
	writel(val, p->hci_base + SUN60I_USB_PMU_IRQ_ENABLE);

	return 0;
}

static int sun60i_usb2_phy_power_on(struct phy *phy)
{
	struct sun60i_usb2_phy_port *p = phy_get_drvdata(phy);

	if (p->vbus)
		return regulator_enable(p->vbus);
	return 0;
}

static int sun60i_usb2_phy_power_off(struct phy *phy)
{
	struct sun60i_usb2_phy_port *p = phy_get_drvdata(phy);

	if (p->vbus)
		return regulator_disable(p->vbus);
	return 0;
}

static const struct phy_ops sun60i_usb2_phy_ops = {
	.init		= sun60i_usb2_phy_init,
	.power_on	= sun60i_usb2_phy_power_on,
	.power_off	= sun60i_usb2_phy_power_off,
	.owner		= THIS_MODULE,
};

static int sun60i_usb2_phy_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct sun60i_usb2_phy_port *p;
	struct resource *res;
	struct phy_provider *provider;

	p = devm_kzalloc(dev, sizeof(*p), GFP_KERNEL);
	if (!p)
		return -ENOMEM;

	/* Use devm_ioremap (non-exclusive) because EHCI/OHCI share the same 4K page */
	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return -EINVAL;
	p->hci_base = devm_ioremap(dev, res->start, resource_size(res));
	if (!p->hci_base)
		return -ENOMEM;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 1);
	if (res) {
		p->otg_base = devm_ioremap(dev, res->start, resource_size(res));
		if (!p->otg_base)
			return -ENOMEM;
		p->is_otg_port = true;
	}

	p->clk_hosc = devm_clk_get(dev, "hosc");
	if (IS_ERR(p->clk_hosc))
		return PTR_ERR(p->clk_hosc);
	p->clk_sys = devm_clk_get(dev, "usb_sys_ahb");
	if (IS_ERR(p->clk_sys))
		return PTR_ERR(p->clk_sys);
	p->clk_msi = devm_clk_get(dev, "msi_lite");
	if (IS_ERR(p->clk_msi))
		return PTR_ERR(p->clk_msi);
	p->rst_phy = devm_reset_control_get_shared(dev, "phy");
	if (IS_ERR(p->rst_phy))
		return PTR_ERR(p->rst_phy);

	p->vbus = devm_regulator_get_optional(dev, "vbus");
	if (IS_ERR(p->vbus)) {
		if (PTR_ERR(p->vbus) == -EPROBE_DEFER)
			return -EPROBE_DEFER;
		p->vbus = NULL;
	}

	p->phy = devm_phy_create(dev, NULL, &sun60i_usb2_phy_ops);
	if (IS_ERR(p->phy))
		return PTR_ERR(p->phy);

	phy_set_drvdata(p->phy, p);
	provider = devm_of_phy_provider_register(dev, of_phy_simple_xlate);
	return PTR_ERR_OR_ZERO(provider);
}

static const struct of_device_id sun60i_usb2_phy_of_match[] = {
	{ .compatible = "allwinner,sun60i-a733-usb2-phy" },
	{ }
};
MODULE_DEVICE_TABLE(of, sun60i_usb2_phy_of_match);

static struct platform_driver sun60i_usb2_phy_driver = {
	.probe	= sun60i_usb2_phy_probe,
	.driver	= {
		.name		= "sun60i-usb2-phy",
		.of_match_table	= sun60i_usb2_phy_of_match,
	},
};
module_platform_driver(sun60i_usb2_phy_driver);

MODULE_DESCRIPTION("Allwinner A733 USB 2.0 Host PHY");
MODULE_LICENSE("GPL");
