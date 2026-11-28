// SPDX-License-Identifier: GPL-2.0
/*
 * Early A733 RTC clock provider.
 *
 * The vendor RTC CCU driver depends on its extended CCU framework.  For the
 * initial A733 bring-up, retain the firmware-programmed RTC clock topology
 * and publish the clock IDs consumed by the early CCU, CPU PLL and pinctrl.
 * Register programming beyond the firmware state is deliberately deferred.
 */

#include <linux/clk-provider.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

#include <dt-bindings/clock/sun60iw2-rtc.h>

static struct clk_hw *sun60iw2_rtc_factor(struct device *dev, const char *name,
					  struct clk_hw *parent,
					  unsigned int mult, unsigned int div)
{
	return devm_clk_hw_register_fixed_factor_parent_hw(dev, name, parent,
						    CLK_IGNORE_UNUSED, mult, div);
}

static int sun60iw2_rtc_ccu_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct clk_hw_onecell_data *clks;
	struct clk_hw *dcxo;
	struct clk_hw *iosc;
	struct clk_hw *osc32k;
	struct clk_hw *rtc32k;
	int ret;

	clks = devm_kzalloc(dev, struct_size(clks, hws, CLK_RTC_MAX_NO + 1),
				    GFP_KERNEL);
	if (!clks)
		return -ENOMEM;
	clks->num = CLK_RTC_MAX_NO + 1;

	/* dcxo24M and rc-16m are fixed-clock nodes in the A733 DTS. */
	dcxo = devm_clk_hw_register_fixed_factor(dev, "dcxo", "dcxo24M",
						  CLK_IGNORE_UNUSED, 1, 1);
	if (IS_ERR(dcxo))
		return PTR_ERR(dcxo);

	iosc = devm_clk_hw_register_fixed_factor(dev, "iosc", "rc-16m",
						  CLK_IGNORE_UNUSED, 1, 1);
	if (IS_ERR(iosc))
		return PTR_ERR(iosc);

	clks->hws[CLK_IOSC] = iosc;
	clks->hws[CLK_EXT32K_GATE] = devm_clk_hw_register_fixed_rate(dev,
			"ext32k-gate", NULL, CLK_IGNORE_UNUSED, 32768);
	if (IS_ERR(clks->hws[CLK_EXT32K_GATE]))
		return PTR_ERR(clks->hws[CLK_EXT32K_GATE]);
	clks->hws[CLK_IOSC_DIV32K] = sun60iw2_rtc_factor(dev, "iosc-div32k",
			iosc, 1, 500);
	if (IS_ERR(clks->hws[CLK_IOSC_DIV32K]))
		return PTR_ERR(clks->hws[CLK_IOSC_DIV32K]);

	/* Firmware has selected and enabled the board's 32 kHz source. */
	osc32k = devm_clk_hw_register_fixed_rate(dev, "osc32k", NULL,
						    CLK_IGNORE_UNUSED, 32768);
	if (IS_ERR(osc32k))
		return PTR_ERR(osc32k);
	rtc32k = sun60iw2_rtc_factor(dev, "rtc32k", osc32k, 1, 1);
	if (IS_ERR(rtc32k))
		return PTR_ERR(rtc32k);

	clks->hws[CLK_OSC32K] = osc32k;
	clks->hws[CLK_DCXO24M_DIV32K] = devm_clk_hw_register_fixed_rate(dev,
			"dcxo24M-div32k", NULL, CLK_IGNORE_UNUSED, 32768);
	if (IS_ERR(clks->hws[CLK_DCXO24M_DIV32K]))
		return PTR_ERR(clks->hws[CLK_DCXO24M_DIV32K]);
	clks->hws[CLK_RTC32K] = rtc32k;
	clks->hws[CLK_RTC_1K] = sun60iw2_rtc_factor(dev, "rtc-1k", rtc32k, 1, 32);
	clks->hws[CLK_RTC_32K_FANOUT] = sun60iw2_rtc_factor(dev, "rtc-32k-fanout",
								       rtc32k, 1, 1);
	clks->hws[CLK_RTC_DCXO_WAKEUP] = sun60iw2_rtc_factor(dev, "dcxo-wakeup",
								       dcxo, 1, 1);
	clks->hws[CLK_RTC_DCXO_SERDES1] = sun60iw2_rtc_factor(dev, "dcxo-serdes1",
									dcxo, 1, 1);
	clks->hws[CLK_RTC_DCXO_SERDES0] = sun60iw2_rtc_factor(dev, "dcxo-serdes0",
									dcxo, 1, 1);
	clks->hws[CLK_RTC_SPI] = sun60iw2_rtc_factor(dev, "rtc-spi", dcxo, 1, 1);
	clks->hws[CLK_DCXO] = dcxo;

	for (int i = CLK_RTC_1K; i <= CLK_RTC_SPI; i++)
		if (IS_ERR(clks->hws[i]))
			return PTR_ERR(clks->hws[i]);

	ret = devm_of_clk_add_hw_provider(dev, of_clk_hw_onecell_get, clks);
	if (ret)
		return dev_err_probe(dev, ret, "failed to register clock provider\n");

	return 0;
}

static const struct of_device_id sun60iw2_rtc_ccu_ids[] = {
	{ .compatible = "allwinner,sun60iw2-rtc-ccu" },
	{ }
};
MODULE_DEVICE_TABLE(of, sun60iw2_rtc_ccu_ids);

static struct platform_driver sun60iw2_rtc_ccu_driver = {
	.probe = sun60iw2_rtc_ccu_probe,
	.driver = {
		.name = "sun60iw2-rtc-ccu",
		.of_match_table = sun60iw2_rtc_ccu_ids,
	},
};
module_platform_driver(sun60iw2_rtc_ccu_driver);

MODULE_DESCRIPTION("Early Allwinner A733 RTC clock provider");
MODULE_LICENSE("GPL");
