// SPDX-License-Identifier: GPL-2.0
/*
 * Early A733 R-CCU bring-up driver.
 *
 * Covers the APBS buses needed by R-PIO and the three R-domain TWI gates.
 * It intentionally omits PWM, SPI, RTC and RISC-V clocks until their
 * register semantics have been independently reviewed.
 */

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include <dt-bindings/clock/sun60iw2-r-ccu.h>
#include <dt-bindings/reset/sun60iw2-r-ccu.h>

#include "ccu_common.h"
#include "ccu_div.h"
#include "ccu_gate.h"
#include "ccu_reset.h"

static const char * const r_apbs_parents[] = {
	"dcxo", "rtc32k", "iosc", "pll-peri0-200m", "pll-ref",
};

/* Firmware establishes the parent/rate before Linux probes the R-CCU. */
SUNXI_CCU_M_WITH_MUX(r_apbs0_clk, "r-apbs0", r_apbs_parents,
			     0x000c, 0, 5, 24, 3, CLK_IGNORE_UNUSED);
SUNXI_CCU_M_WITH_MUX(r_apbs1_clk, "r-apbs1", r_apbs_parents,
			     0x0010, 0, 5, 24, 3, CLK_IGNORE_UNUSED);

SUNXI_CCU_GATE(r_twi2_clk, "r-twi2", "r-apbs1", 0x019c, BIT(2), 0);
SUNXI_CCU_GATE(r_twi1_clk, "r-twi1", "r-apbs1", 0x019c, BIT(1), 0);
SUNXI_CCU_GATE(r_twi0_clk, "r-twi0", "r-apbs1", 0x019c, BIT(0), 0);

static struct ccu_common *sun60iw2_r_ccu_clks[] = {
	&r_apbs0_clk.common, &r_apbs1_clk.common,
	&r_twi0_clk.common, &r_twi1_clk.common, &r_twi2_clk.common,
};

static struct clk_hw_onecell_data sun60iw2_r_hw_clks = {
	.hws = {
		[CLK_R_APBS0] = &r_apbs0_clk.common.hw,
		[CLK_R_APBS1] = &r_apbs1_clk.common.hw,
		[CLK_R_TWI0] = &r_twi0_clk.common.hw,
		[CLK_R_TWI1] = &r_twi1_clk.common.hw,
		[CLK_R_TWI2] = &r_twi2_clk.common.hw,
		[CLK_R_NUMBER - 1] = NULL,
	},
	.num = CLK_R_NUMBER,
};

static const struct ccu_reset_map sun60iw2_r_ccu_resets[] = {
	[RST_BUS_R_TWI0] = { 0x019c, BIT(16) },
	[RST_BUS_R_TWI1] = { 0x019c, BIT(17) },
	[RST_BUS_R_TWI2] = { 0x019c, BIT(18) },
};

static const struct sunxi_ccu_desc sun60iw2_r_ccu_desc = {
	.ccu_clks = sun60iw2_r_ccu_clks,
	.num_ccu_clks = ARRAY_SIZE(sun60iw2_r_ccu_clks),
	.hw_clks = &sun60iw2_r_hw_clks,
	.resets = sun60iw2_r_ccu_resets,
	.num_resets = ARRAY_SIZE(sun60iw2_r_ccu_resets),
};

static int sun60iw2_r_ccu_probe(struct platform_device *pdev)
{
	void __iomem *reg = devm_platform_ioremap_resource(pdev, 0);

	if (IS_ERR(reg))
		return PTR_ERR(reg);

	return devm_sunxi_ccu_probe(&pdev->dev, reg, &sun60iw2_r_ccu_desc);
}

static const struct of_device_id sun60iw2_r_ccu_ids[] = {
	{ .compatible = "allwinner,sun60iw2-r-ccu" },
	{ }
};
MODULE_DEVICE_TABLE(of, sun60iw2_r_ccu_ids);

static struct platform_driver sun60iw2_r_ccu_driver = {
	.probe = sun60iw2_r_ccu_probe,
	.driver = {
		.name = "sun60iw2-r-ccu",
		.of_match_table = sun60iw2_r_ccu_ids,
	},
};
module_platform_driver(sun60iw2_r_ccu_driver);

MODULE_IMPORT_NS("SUNXI_CCU");
MODULE_DESCRIPTION("Early Allwinner A733 R-CCU support");
MODULE_LICENSE("GPL");
