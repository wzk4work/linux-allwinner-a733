// SPDX-License-Identifier: GPL-2.0-only
/* Allwinner sun60iw2 RTC CCU driver adapted for mainline sunxi-ng */

#include <linux/clk-provider.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>

#include "ccu_common.h"
#include "ccu_div.h"
#include "ccu_gate.h"
#include "ccu_mux.h"

#include "ccu-sun60iw2-rtc.h"
#include "ccu-sun60iw2-compat.h"

static SUNXI_CCU_GATE(iosc_clk, "iosc", "rc-16m", 0x160, BIT(0), CLK_IGNORE_UNUSED);

static SUNXI_CCU_GATE_WITH_KEY(ext32k_gate_clk, "ext32k-gate",
			       "ext-32k", 0x0,
			       KEY_FIELD_MAGIC_NUM_RTC,
			       BIT(4), CLK_IGNORE_UNUSED);

static CLK_FIXED_FACTOR(iosc_div32k_clk, "iosc-div32k", "iosc", 500, 1, 0);

static const char * const osc32k_parents[] = { "iosc-div32k", "ext32k-gate" };
static SUNXI_CCU_MUX_WITH_GATE_KEY(osc32k_clk, "osc32k", osc32k_parents,
				   0x0, 0, 1,
				   KEY_FIELD_MAGIC_NUM_RTC, 0, CLK_IGNORE_UNUSED);

static CLK_FIXED_FACTOR(dcxo24M_div32k_clk, "dcxo24M-div32k", "ext-32k", 1, 1, 0);

static const char * const rtc32k_clk_parents[] = { "osc32k", "dcxo24M-div32k" };
static SUNXI_CCU_MUX_WITH_GATE_KEY(rtc32k_clk, "rtc32k", rtc32k_clk_parents,
				   0x0, 1, 1,
				   KEY_FIELD_MAGIC_NUM_RTC, 0, CLK_IGNORE_UNUSED);

static CLK_FIXED_FACTOR(rtc_1k_clk, "rtc-1k", "rtc32k", 32, 1, 0);

static const char * const rtc_32k_fanout_clk_parents[] = { "rtc32k", "osc32k", "dcxo24M-div32k" };
static SUNXI_CCU_MUX_WITH_GATE(rtc_32k_fanout_clk, "rtc-32k-fanout",
			       rtc_32k_fanout_clk_parents, 0x60, 1,
			       2, BIT(0), 0);

static const char * const dcxo_parents[] = { "dcxo24M", "dcxo19_2M", "dcxo26M", "dcxo24M" };
static SUNXI_CCU_MUX(dcxo_clk, "dcxo",
		     dcxo_parents, 0x160,
		     14, 2,
		     CLK_SET_RATE_NO_REPARENT | CLK_IGNORE_UNUSED);

static CLK_FIXED_FACTOR(dcxo_wakeup_clk, "dcxo-wakeup", "dcxo", 1, 1, CLK_IGNORE_UNUSED);

static SUNXI_CCU_GATE(dcxo_serdes1_clk, "dcxo-serdes1", "r-ahb", 0x16c, BIT(5), CLK_IGNORE_UNUSED);
static SUNXI_CCU_GATE(dcxo_serdes0_clk, "dcxo-serdes0", "r-ahb", 0x16c, BIT(4), CLK_IGNORE_UNUSED);
static SUNXI_CCU_GATE(rtc_spi_clk, "rtc-spi", "r-ahb", 0x310, BIT(31), CLK_IGNORE_UNUSED);

static struct ccu_common *sun60iw2_rtc_ccu_clks[] = {
	&iosc_clk.common,
	&ext32k_gate_clk.common,
	&osc32k_clk.common,
	&rtc32k_clk.common,
	&rtc_32k_fanout_clk.common,
	&dcxo_serdes1_clk.common,
	&dcxo_serdes0_clk.common,
	&rtc_spi_clk.common,
	&dcxo_clk.common,
};

static struct clk_hw_onecell_data sun60iw2_rtc_ccu_hw_clks = {
	.hws = {
		[CLK_IOSC]		= &iosc_clk.common.hw,
		[CLK_EXT32K_GATE]	= &ext32k_gate_clk.common.hw,
		[CLK_IOSC_DIV32K]	= &iosc_div32k_clk.hw,
		[CLK_OSC32K]		= &osc32k_clk.common.hw,
		[CLK_DCXO24M_DIV32K]	= &dcxo24M_div32k_clk.hw,
		[CLK_RTC32K]		= &rtc32k_clk.common.hw,
		[CLK_RTC_1K]		= &rtc_1k_clk.hw,
		[CLK_RTC_32K_FANOUT]	= &rtc_32k_fanout_clk.common.hw,
		[CLK_RTC_DCXO_WAKEUP]	= &dcxo_wakeup_clk.hw,
		[CLK_RTC_DCXO_SERDES1]	= &dcxo_serdes1_clk.common.hw,
		[CLK_RTC_DCXO_SERDES0]	= &dcxo_serdes0_clk.common.hw,
		[CLK_RTC_SPI]		= &rtc_spi_clk.common.hw,
		[CLK_DCXO]		= &dcxo_clk.common.hw,
	},
	.num = CLK_RTC_MAX_NO,
};

static const struct sunxi_ccu_desc sun60iw2_rtc_ccu_desc = {
	.ccu_clks	= sun60iw2_rtc_ccu_clks,
	.num_ccu_clks	= ARRAY_SIZE(sun60iw2_rtc_ccu_clks),
	.hw_clks	= &sun60iw2_rtc_ccu_hw_clks,
};

static int sun60iw2_rtc_ccu_probe(struct platform_device *pdev)
{
	struct resource *res;
	void __iomem *reg;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return -EINVAL;

	/* Shared with RTC driver; do not claim exclusive region */
	reg = devm_ioremap(&pdev->dev, res->start, resource_size(res));
	if (!reg)
		return -ENOMEM;

	return devm_sunxi_ccu_probe(&pdev->dev, reg, &sun60iw2_rtc_ccu_desc);
}

static const struct of_device_id sun60iw2_rtc_ccu_ids[] = {
	{ .compatible = "allwinner,sun60iw2-rtc-ccu" },
	{ }
};
MODULE_DEVICE_TABLE(of, sun60iw2_rtc_ccu_ids);

static struct platform_driver sun60iw2_rtc_ccu_driver = {
	.probe	= sun60iw2_rtc_ccu_probe,
	.driver	= {
		.name	= "sun60iw2-ccu-rtc",
		.of_match_table	= sun60iw2_rtc_ccu_ids,
	},
};

static int __init sun60iw2_rtc_ccu_init(void)
{
	return platform_driver_register(&sun60iw2_rtc_ccu_driver);
}
core_initcall(sun60iw2_rtc_ccu_init);

MODULE_IMPORT_NS("SUNXI_CCU");
MODULE_DESCRIPTION("Allwinner sun60iw2 RTC CCU driver");
MODULE_LICENSE("GPL");
