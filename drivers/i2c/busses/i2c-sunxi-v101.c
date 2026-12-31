// SPDX-License-Identifier: GPL-2.0
/* Minimal Allwinner TWI v101 master driver for A733 bring-up. */
#include <linux/clk.h>
#include <linux/completion.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/reset.h>

#define TWI_DATA	0x08
#define TWI_CNTR	0x0c
#define TWI_STAT	0x10
#define TWI_CCR		0x14
#define TWI_SRST	0x18
#define TWI_BUS_EN	BIT(6)
#define TWI_INT_EN	BIT(7)
#define TWI_INT_FLAG	BIT(3)
#define TWI_START	BIT(5)
#define TWI_STOP	BIT(4)
#define TWI_ACK		BIT(2)

struct sunxi_v101_i2c {
	struct i2c_adapter adap;
	void __iomem *base;
	struct clk *clk;
	struct reset_control *rst;
	struct completion done;
	struct i2c_msg *msgs;
	int nmsgs, msg, pos, err;
};

static void sunxi_v101_next(struct sunxi_v101_i2c *i2c, u32 bits)
{
	writel(TWI_BUS_EN | TWI_INT_EN | bits | TWI_INT_FLAG,
	       i2c->base + TWI_CNTR);
}

static void sunxi_v101_stop(struct sunxi_v101_i2c *i2c, int err)
{
	i2c->err = err;
	writel(TWI_BUS_EN | TWI_STOP, i2c->base + TWI_CNTR);
	complete(&i2c->done);
}

static void sunxi_v101_address(struct sunxi_v101_i2c *i2c)
{
	struct i2c_msg *m = &i2c->msgs[i2c->msg];
	writel((m->addr << 1) | !!(m->flags & I2C_M_RD), i2c->base + TWI_DATA);
	sunxi_v101_next(i2c, 0);
}

static irqreturn_t sunxi_v101_irq(int irq, void *data)
{
	struct sunxi_v101_i2c *i2c = data;
	struct i2c_msg *m = &i2c->msgs[i2c->msg];
	u32 state = readl(i2c->base + TWI_STAT) & 0xff;

	switch (state) {
	case 0x08: case 0x10:
		sunxi_v101_address(i2c);
		break;
	case 0x18: case 0x28:
		if (i2c->pos < m->len) {
			writel(m->buf[i2c->pos++], i2c->base + TWI_DATA);
			sunxi_v101_next(i2c, 0);
		} else if (++i2c->msg == i2c->nmsgs) {
			sunxi_v101_stop(i2c, 0);
		} else {
			i2c->pos = 0;
			writel(TWI_BUS_EN | TWI_INT_EN | TWI_START,
			       i2c->base + TWI_CNTR);
		}
		break;
	case 0x40:
		sunxi_v101_next(i2c, m->len > 1 ? TWI_ACK : 0);
		break;
	case 0x50:
		m->buf[i2c->pos++] = readl(i2c->base + TWI_DATA);
		sunxi_v101_next(i2c, i2c->pos + 1 < m->len ? TWI_ACK : 0);
		break;
	case 0x58:
		m->buf[i2c->pos++] = readl(i2c->base + TWI_DATA);
		if (++i2c->msg == i2c->nmsgs)
			sunxi_v101_stop(i2c, 0);
		else {
			i2c->pos = 0;
			writel(TWI_BUS_EN | TWI_INT_EN | TWI_START,
			       i2c->base + TWI_CNTR);
		}
		break;
	default:
		sunxi_v101_stop(i2c, -EIO);
		break;
	}
	return IRQ_HANDLED;
}

static int sunxi_v101_xfer(struct i2c_adapter *adap, struct i2c_msg *msgs,
			   int nmsgs)
{
	struct sunxi_v101_i2c *i2c = i2c_get_adapdata(adap);
	unsigned long timeout;
	int i;

	for (i = 0; i < nmsgs; i++)
		if ((msgs[i].flags & I2C_M_TEN) || !msgs[i].len)
			return -EOPNOTSUPP;
	i2c->msgs = msgs;
	i2c->nmsgs = nmsgs;
	i2c->msg = i2c->pos = i2c->err = 0;
	reinit_completion(&i2c->done);
	writel(TWI_BUS_EN, i2c->base + TWI_CNTR);
	writel(TWI_BUS_EN | TWI_INT_EN | TWI_START, i2c->base + TWI_CNTR);
	timeout = wait_for_completion_timeout(&i2c->done, adap->timeout);
	if (!timeout)
		return -ETIMEDOUT;
	return i2c->err ?: nmsgs;
}

static u32 sunxi_v101_func(struct i2c_adapter *adap)
{
	return I2C_FUNC_I2C | I2C_FUNC_SMBUS_EMUL;
}

static const struct i2c_algorithm sunxi_v101_algo = {
	.master_xfer = sunxi_v101_xfer,
	.functionality = sunxi_v101_func,
};

static int sunxi_v101_probe(struct platform_device *pdev)
{
	struct sunxi_v101_i2c *i2c;
	u32 freq = 100000, rate, best = U32_MAX, best_m = 0, best_n = 0;
	int m, n, ret;

	i2c = devm_kzalloc(&pdev->dev, sizeof(*i2c), GFP_KERNEL);
	if (!i2c)
		return -ENOMEM;
	i2c->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(i2c->base))
		return PTR_ERR(i2c->base);
	i2c->clk = devm_clk_get(&pdev->dev, "bus");
	if (IS_ERR(i2c->clk))
		return PTR_ERR(i2c->clk);
	i2c->rst = devm_reset_control_get_optional_exclusive(&pdev->dev, NULL);
	if (IS_ERR(i2c->rst))
		return PTR_ERR(i2c->rst);
	of_property_read_u32(pdev->dev.of_node, "clock-frequency", &freq);
	ret = clk_prepare_enable(i2c->clk);
	if (ret)
		return ret;
	reset_control_reset(i2c->rst);
	rate = clk_get_rate(i2c->clk);
	for (n = 0; n < 8; n++)
		for (m = 0; m < 16; m++) {
			u32 out = rate / (10 * (m + 1) * (1U << n));
			if (out <= freq && freq - out < best) {
				best = freq - out; best_m = m; best_n = n;
			}
		}
	writel(BIT(8) | (best_m << 3) | best_n, i2c->base + TWI_CCR);
	writel(1, i2c->base + TWI_SRST);
	init_completion(&i2c->done);
	ret = devm_request_irq(&pdev->dev, platform_get_irq(pdev, 0),
			       sunxi_v101_irq, 0, dev_name(&pdev->dev), i2c);
	if (ret)
		goto err_clk;
	snprintf(i2c->adap.name, sizeof(i2c->adap.name), "sunxi-twi-v101 %s", dev_name(&pdev->dev));
	i2c->adap.owner = THIS_MODULE;
	i2c->adap.algo = &sunxi_v101_algo;
	i2c->adap.timeout = HZ;
	i2c->adap.dev.parent = &pdev->dev;
	i2c->adap.dev.of_node = pdev->dev.of_node;
	i2c_set_adapdata(&i2c->adap, i2c);
	platform_set_drvdata(pdev, i2c);
	ret = i2c_add_adapter(&i2c->adap);
	if (!ret)
		return 0;
err_clk:
	clk_disable_unprepare(i2c->clk);
	return ret;
}

static const struct of_device_id sunxi_v101_of_match[] = {
	{ .compatible = "allwinner,sunxi-twi-v101" }, { }
};
MODULE_DEVICE_TABLE(of, sunxi_v101_of_match);
static struct platform_driver sunxi_v101_driver = {
	.probe = sunxi_v101_probe,
	.driver = { .name = "sunxi-twi-v101", .of_match_table = sunxi_v101_of_match },
};
module_platform_driver(sunxi_v101_driver);
MODULE_LICENSE("GPL");
