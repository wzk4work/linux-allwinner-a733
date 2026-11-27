// SPDX-License-Identifier: GPL-2.0
/*
 * Early A733 CCU bring-up driver.
 *
 * This intentionally covers only the always-on oscillator-derived UART and
 * TWI gates used during early board bring-up.  It is not a replacement for
 * the complete vendor CCU and must grow with validated hardware support.
 */

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include <dt-bindings/clock/sun60iw2-ccu.h>
#include <dt-bindings/reset/sun60iw2-ccu.h>

#include "ccu_common.h"
#include "ccu_div.h"
#include "ccu_gate.h"
#include "ccu_mp.h"
#include "ccu_nm.h"
#include "ccu_reset.h"

static const struct clk_parent_data hosc[] = {
	{ .fw_name = "hosc" },
};

/*
 * The storage controllers use the PERI1 PLL.  The fields and output
 * dividers below are taken from the A733 BSP CCU description, but are
 * expressed using the upstream sunxi-ng clock primitives.  Keep PERI1
 * untouched unless a consumer explicitly requests a rate: firmware has
 * already established the running PLL rate before Linux probes the CCU.
 */
static struct ccu_nm pll_peri0_clk = {
	.enable		= BIT(31),
	.lock		= BIT(28),
	.n		= _SUNXI_CCU_MULT_MIN(8, 8, 53),
	.common		= {
		.reg		= 0x00a0,
		.hw.init	= CLK_HW_INIT_PARENTS_DATA("pll-peri0", hosc,
						   &ccu_nm_ops, CLK_IGNORE_UNUSED),
	},
};

static const struct clk_hw *pll_peri0_hws[] = {
	&pll_peri0_clk.common.hw,
};

static SUNXI_CCU_M_HWS(pll_peri0_2x_clk, "pll-peri0-2x",
		       pll_peri0_hws, 0x00a0, 20, 3, 0);
static SUNXI_CCU_M_HWS(pll_peri0_800m_clk, "pll-peri0-800m",
		       pll_peri0_hws, 0x00a0, 16, 3, 0);
static SUNXI_CCU_M_HWS(pll_peri0_480m_clk, "pll-peri0-480m",
		       pll_peri0_hws, 0x00a0, 2, 3, 0);
static const struct clk_hw *pll_peri0_2x_hws[] = {
	&pll_peri0_2x_clk.common.hw,
};
static const struct clk_hw *pll_peri0_480m_hws[] = {
	&pll_peri0_480m_clk.common.hw,
};
static CLK_FIXED_FACTOR_HWS(pll_peri0_600m_clk, "pll-peri0-600m",
			    pll_peri0_2x_hws, 2, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri0_400m_clk, "pll-peri0-400m",
			    pll_peri0_2x_hws, 3, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri0_300m_clk, "pll-peri0-300m",
			    pll_peri0_2x_hws, 4, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri0_200m_clk, "pll-peri0-200m",
			    pll_peri0_2x_hws, 6, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri0_160m_clk, "pll-peri0-160m",
			    pll_peri0_480m_hws, 3, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri0_150m_clk, "pll-peri0-150m",
			    pll_peri0_2x_hws, 8, 1, 0);

static const char * const apb0_parents[] = {
	"sys24M", "osc32k", "iosc", "pll-peri0-600m",
};
static const char * const apb_uart_parents[] = {
	"sys24M", "osc32k", "iosc", "pll-peri0-600m", "pll-peri0-480m",
};

static SUNXI_CCU_M_WITH_MUX(ahb_clk, "ahb", apb0_parents,
			    0x0500, 0, 5, 24, 2, CLK_IS_CRITICAL);
static SUNXI_CCU_M_WITH_MUX(apb0_clk, "apb0", apb0_parents,
			    0x0510, 0, 5, 24, 2, CLK_IS_CRITICAL);
static SUNXI_CCU_M_WITH_MUX(apb1_clk, "apb1", apb0_parents,
			    0x0518, 0, 5, 24, 2, CLK_IS_CRITICAL);
static SUNXI_CCU_M_WITH_MUX(apb_uart_clk, "apb-uart", apb_uart_parents,
			    0x0538, 0, 5, 24, 3, CLK_IS_CRITICAL);

static struct ccu_nm pll_peri1_clk = {
	.enable		= BIT(31),
	.lock		= BIT(28),
	.n		= _SUNXI_CCU_MULT_MIN(8, 8, 53),
	.common		= {
		.reg		= 0x00c0,
		.hw.init	= CLK_HW_INIT_PARENTS_DATA("pll-peri1", hosc,
						   &ccu_nm_ops, CLK_IGNORE_UNUSED),
	},
};

static const struct clk_hw *pll_peri1_hws[] = {
	&pll_peri1_clk.common.hw,
};

static SUNXI_CCU_M_HWS(pll_peri1_2x_clk, "pll-peri1-2x",
			       pll_peri1_hws, 0x00c0, 20, 3, 0);
static SUNXI_CCU_M_HWS(pll_peri1_800m_clk, "pll-peri1-800m",
				 pll_peri1_hws, 0x00c0, 16, 3, 0);
static SUNXI_CCU_M_HWS(pll_peri1_480m_clk, "pll-peri1-480m",
				 pll_peri1_hws, 0x00c0, 2, 3, 0);
static const struct clk_hw *pll_peri1_2x_hws[] = {
	&pll_peri1_2x_clk.common.hw,
};
static const struct clk_hw *pll_peri1_480m_hws[] = {
	&pll_peri1_480m_clk.common.hw,
};
static CLK_FIXED_FACTOR_HWS(pll_peri1_600m_clk, "pll-peri1-600m",
				    pll_peri1_2x_hws, 2, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri1_400m_clk, "pll-peri1-400m",
				    pll_peri1_2x_hws, 3, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri1_300m_clk, "pll-peri1-300m",
				    pll_peri1_2x_hws, 4, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri1_200m_clk, "pll-peri1-200m",
				    pll_peri1_2x_hws, 6, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri1_160m_clk, "pll-peri1-160m",
				    pll_peri1_480m_hws, 3, 1, 0);
static CLK_FIXED_FACTOR_HWS(pll_peri1_150m_clk, "pll-peri1-150m",
				    pll_peri1_2x_hws, 8, 1, 0);

static const struct clk_parent_data smhc0_parents[] = {
	{ .fw_name = "hosc" },
	{ .hw = &pll_peri1_400m_clk.hw },
	{ .hw = &pll_peri1_300m_clk.hw },
};
static const struct clk_parent_data smhc2_parents[] = {
	{ .fw_name = "hosc" },
	{ .hw = &pll_peri1_800m_clk.common.hw },
	{ .hw = &pll_peri1_600m_clk.hw },
};

/* SMHC divider encoding matches the A523's dual-divider MMC block. */
static SUNXI_CCU_MP_MUX_GATE_POSTDIV_DUALDIV(smhc0_clk, "smhc0",
					     smhc0_parents, 0x0d00,
					     0, 5, 8, 5, 24, 3,
					     BIT(31), 2, CLK_SET_RATE_NO_REPARENT);
static SUNXI_CCU_MP_MUX_GATE_POSTDIV_DUALDIV(smhc2_clk, "smhc2",
					     smhc2_parents, 0x0d20,
					     0, 5, 8, 5, 24, 3,
					     BIT(31), 2, CLK_SET_RATE_NO_REPARENT);
SUNXI_CCU_GATE_DATA(smhc0_gate_clk, "smhc0-gate", hosc, 0x0d0c, BIT(0), 0);
SUNXI_CCU_GATE_DATA(smhc2_gate_clk, "smhc2-gate", hosc, 0x0d2c, BIT(0), 0);

/* Shared storage interconnect gates require a write-enable key. */
SUNXI_CCU_GATE_DATA(msi_lite1_clk, "msi-lite1", hosc, 0x059c, BIT(0),
			    CLK_IS_CRITICAL);
SUNXI_CCU_GATE_DATA_WITH_KEY(store_ahb_gate_clk, "store-ahb-gate", hosc,
			      0x05c0, 0x10000ff, BIT(24), CLK_IS_CRITICAL);
SUNXI_CCU_GATE_DATA_WITH_KEY(store_mbus_gate_clk, "store-mbus-gate", hosc,
			      0x05e0, 0x41055800, BIT(30), CLK_IS_CRITICAL);

static const struct clk_hw *apb_uart_hws[] = { &apb_uart_clk.common.hw };
SUNXI_CCU_GATE_HWS(uart0_clk, "uart0", apb_uart_hws, 0x0e00, BIT(0),
		   CLK_IGNORE_UNUSED);
SUNXI_CCU_GATE_DATA(twi0_clk, "twi0", hosc, 0x0e80, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi1_clk, "twi1", hosc, 0x0e84, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi2_clk, "twi2", hosc, 0x0e88, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi3_clk, "twi3", hosc, 0x0e8c, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi4_clk, "twi4", hosc, 0x0e90, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi5_clk, "twi5", hosc, 0x0e94, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi6_clk, "twi6", hosc, 0x0e98, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi7_clk, "twi7", hosc, 0x0e9c, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi8_clk, "twi8", hosc, 0x0ea0, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi9_clk, "twi9", hosc, 0x0ea4, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi10_clk, "twi10", hosc, 0x0ea8, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi11_clk, "twi11", hosc, 0x0eac, BIT(0), 0);
SUNXI_CCU_GATE_DATA(twi12_clk, "twi12", hosc, 0x0eb0, BIT(0), 0);


/* GMAC0 clocks for Gigabit Ethernet bring-up. */
static SUNXI_CCU_GATE_DATA_WITH_KEY(gmac0_mbus_clk, "gmac0-mclk", hosc,
				    0x05e4, 0x40302, BIT(11), 0);
static const char * const gmac_ptp_parents[] = {
	"sys24M", "pll-peri0-200m", "dcxo",
};
static SUNXI_CCU_M_WITH_MUX_GATE(gmac_ptp_clk, "gmac-ptp", gmac_ptp_parents,
				 0x1400, 0, 5, 24, 3, BIT(31), 0);
static const struct clk_hw *pll_peri0_150m_hws[] = {
	&pll_peri0_150m_clk.hw,
};
static SUNXI_CCU_M_HWS_WITH_GATE(gmac0_phy_clk, "gmac0-phy", pll_peri0_150m_hws,
				 0x1410, 0, 5, BIT(31), 0);
static const struct clk_hw *ahb_hws[] = { &ahb_clk.common.hw };
static SUNXI_CCU_GATE_HWS(gmac0_clk, "gmac0", ahb_hws, 0x141c, BIT(0), 0);

static struct ccu_common *sun60iw2_ccu_clks[] = {
	&pll_peri0_clk.common,
	&pll_peri0_2x_clk.common, &pll_peri0_800m_clk.common,
	&pll_peri0_480m_clk.common,
	&ahb_clk.common, &apb0_clk.common, &apb1_clk.common, &apb_uart_clk.common,
	&pll_peri1_clk.common,
	&pll_peri1_2x_clk.common, &pll_peri1_800m_clk.common,
	&pll_peri1_480m_clk.common,
	&smhc0_clk.common, &smhc0_gate_clk.common,
	&smhc2_clk.common, &smhc2_gate_clk.common,
	&msi_lite1_clk.common, &store_ahb_gate_clk.common,
	&store_mbus_gate_clk.common,
	&uart0_clk.common,
	&twi0_clk.common, &twi1_clk.common, &twi2_clk.common,
	&twi3_clk.common, &twi4_clk.common, &twi5_clk.common,
	&twi6_clk.common, &twi7_clk.common, &twi8_clk.common,
	&twi9_clk.common, &twi10_clk.common, &twi11_clk.common,
	&twi12_clk.common,
	&gmac0_mbus_clk.common, &gmac_ptp_clk.common,
	&gmac0_phy_clk.common, &gmac0_clk.common,
};

static struct clk_hw_onecell_data sun60iw2_hw_clks = {
	.hws = {
		[CLK_PLL_PERI0] = &pll_peri0_clk.common.hw,
		[CLK_PLL_PERI0_2X] = &pll_peri0_2x_clk.common.hw,
		[CLK_PLL_PERI0_800M] = &pll_peri0_800m_clk.common.hw,
		[CLK_PLL_PERI0_480M] = &pll_peri0_480m_clk.common.hw,
		[CLK_PLL_PERI0_600M] = &pll_peri0_600m_clk.hw,
		[CLK_PLL_PERI0_400M] = &pll_peri0_400m_clk.hw,
		[CLK_PLL_PERI0_300M] = &pll_peri0_300m_clk.hw,
		[CLK_PLL_PERI0_200M] = &pll_peri0_200m_clk.hw,
		[CLK_PLL_PERI0_160M] = &pll_peri0_160m_clk.hw,
		[CLK_PLL_PERI0_150M] = &pll_peri0_150m_clk.hw,
		[CLK_AHB] = &ahb_clk.common.hw,
		[CLK_APB0] = &apb0_clk.common.hw,
		[CLK_APB1] = &apb1_clk.common.hw,
		[CLK_APB_UART] = &apb_uart_clk.common.hw,
		[CLK_PLL_PERI1] = &pll_peri1_clk.common.hw,
		[CLK_PLL_PERI1_2X] = &pll_peri1_2x_clk.common.hw,
		[CLK_PLL_PERI1_800M] = &pll_peri1_800m_clk.common.hw,
		[CLK_PLL_PERI1_480M] = &pll_peri1_480m_clk.common.hw,
		[CLK_PLL_PERI1_600M] = &pll_peri1_600m_clk.hw,
		[CLK_PLL_PERI1_400M] = &pll_peri1_400m_clk.hw,
		[CLK_PLL_PERI1_300M] = &pll_peri1_300m_clk.hw,
		[CLK_PLL_PERI1_200M] = &pll_peri1_200m_clk.hw,
		[CLK_PLL_PERI1_160M] = &pll_peri1_160m_clk.hw,
		[CLK_PLL_PERI1_150M] = &pll_peri1_150m_clk.hw,
		[CLK_SMHC0] = &smhc0_clk.common.hw,
		[CLK_BUS_SMHC0] = &smhc0_gate_clk.common.hw,
		[CLK_SMHC2] = &smhc2_clk.common.hw,
		[CLK_BUS_SMHC2] = &smhc2_gate_clk.common.hw,
		[CLK_MSI_LITE1] = &msi_lite1_clk.common.hw,
		[CLK_STORE_AHB_GATE] = &store_ahb_gate_clk.common.hw,
		[CLK_MBUS_STORE_GATE] = &store_mbus_gate_clk.common.hw,
		[CLK_UART0] = &uart0_clk.common.hw,
		[CLK_TWI0] = &twi0_clk.common.hw,
		[CLK_TWI1] = &twi1_clk.common.hw,
		[CLK_TWI2] = &twi2_clk.common.hw,
		[CLK_TWI3] = &twi3_clk.common.hw,
		[CLK_TWI4] = &twi4_clk.common.hw,
		[CLK_TWI5] = &twi5_clk.common.hw,
		[CLK_TWI6] = &twi6_clk.common.hw,
		[CLK_TWI7] = &twi7_clk.common.hw,
		[CLK_TWI8] = &twi8_clk.common.hw,
		[CLK_TWI9] = &twi9_clk.common.hw,
		[CLK_TWI10] = &twi10_clk.common.hw,
		[CLK_TWI11] = &twi11_clk.common.hw,
		[CLK_TWI12] = &twi12_clk.common.hw,
		[CLK_GMAC0_MBUS] = &gmac0_mbus_clk.common.hw,
		[CLK_GMAC_PTP] = &gmac_ptp_clk.common.hw,
		[CLK_GMAC0_PHY] = &gmac0_phy_clk.common.hw,
		[CLK_GMAC0] = &gmac0_clk.common.hw,
		[CLK_MAX_NO - 1] = NULL,
	},
	.num = CLK_MAX_NO,
};

static const struct ccu_reset_map sun60iw2_ccu_resets[] = {
	[RST_BUS_SMHC0] = { 0x0d0c, BIT(16) },
	[RST_BUS_SMHC2] = { 0x0d2c, BIT(16) },
	[RST_BUS_UART0] = { 0x0e00, BIT(16) },
	[RST_BUS_TWI0] = { 0x0e80, BIT(16) },
	[RST_BUS_TWI1] = { 0x0e84, BIT(16) },
	[RST_BUS_TWI2] = { 0x0e88, BIT(16) },
	[RST_BUS_TWI3] = { 0x0e8c, BIT(16) },
	[RST_BUS_TWI4] = { 0x0e90, BIT(16) },
	[RST_BUS_TWI5] = { 0x0e94, BIT(16) },
	[RST_BUS_TWI6] = { 0x0e98, BIT(16) },
	[RST_BUS_TWI7] = { 0x0e9c, BIT(16) },
	[RST_BUS_TWI8] = { 0x0ea0, BIT(16) },
	[RST_BUS_TWI9] = { 0x0ea4, BIT(16) },
	[RST_BUS_TWI10] = { 0x0ea8, BIT(16) },
	[RST_BUS_TWI11] = { 0x0eac, BIT(16) },
	[RST_BUS_TWI12] = { 0x0eb0, BIT(16) },
	[RST_BUS_GMAC0_AXI] = { 0x141c, BIT(17) },
	[RST_BUS_GMAC0] = { 0x141c, BIT(16) },
};

static const struct sunxi_ccu_desc sun60iw2_ccu_desc = {
	.ccu_clks = sun60iw2_ccu_clks,
	.num_ccu_clks = ARRAY_SIZE(sun60iw2_ccu_clks),
	.hw_clks = &sun60iw2_hw_clks,
	.resets = sun60iw2_ccu_resets,
	.num_resets = ARRAY_SIZE(sun60iw2_ccu_resets),
};

static int sun60iw2_ccu_probe(struct platform_device *pdev)
{
	void __iomem *reg = devm_platform_ioremap_resource(pdev, 0);

	if (IS_ERR(reg))
		return PTR_ERR(reg);

	return devm_sunxi_ccu_probe(&pdev->dev, reg, &sun60iw2_ccu_desc);
}

static const struct of_device_id sun60iw2_ccu_ids[] = {
	{ .compatible = "allwinner,sun60iw2-ccu" },
	{ }
};
MODULE_DEVICE_TABLE(of, sun60iw2_ccu_ids);

static struct platform_driver sun60iw2_ccu_driver = {
	.probe = sun60iw2_ccu_probe,
	.driver = {
		.name = "sun60iw2-ccu",
		.of_match_table = sun60iw2_ccu_ids,
	},
};
module_platform_driver(sun60iw2_ccu_driver);

MODULE_IMPORT_NS("SUNXI_CCU");
MODULE_DESCRIPTION("Early Allwinner A733 CCU support");
MODULE_LICENSE("GPL");
