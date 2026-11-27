// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/gpio/consumer.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/delay.h>

struct aic_btlpm_data {
	struct gpio_desc *bt_wake;
	struct gpio_desc *bt_hostwake;
	struct gpio_desc *bt_rst_n;
	struct proc_dir_entry *bt_dir;
	struct proc_dir_entry *sleep_dir;
	int lpm_enable;
	int btwrite_state;
};

static struct aic_btlpm_data *g_btlpm;

static int btwrite_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%d\n", g_btlpm ? g_btlpm->btwrite_state : 0);
	return 0;
}

static int btwrite_open(struct inode *inode, struct file *file)
{
	return single_open(file, btwrite_show, NULL);
}

static ssize_t btwrite_write(struct file *file, const char __user *buf,
			     size_t count, loff_t *ppos)
{
	char c;

	if (count < 1)
		return -EINVAL;
	if (copy_from_user(&c, buf, 1))
		return -EFAULT;

	if (g_btlpm) {
		int val = (c != '0') ? 1 : 0;
		g_btlpm->btwrite_state = val;
		if (g_btlpm->bt_wake)
			gpiod_set_value_cansleep(g_btlpm->bt_wake, val);
	}
	return count;
}

static const struct proc_ops btwrite_fops = {
	.proc_open = btwrite_open,
	.proc_read = seq_read,
	.proc_write = btwrite_write,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int lpm_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%d\n", g_btlpm ? g_btlpm->lpm_enable : 0);
	return 0;
}

static int lpm_open(struct inode *inode, struct file *file)
{
	return single_open(file, lpm_show, NULL);
}

static ssize_t lpm_write(struct file *file, const char __user *buf,
			 size_t count, loff_t *ppos)
{
	char c;

	if (count < 1)
		return -EINVAL;
	if (copy_from_user(&c, buf, 1))
		return -EFAULT;

	if (g_btlpm)
		g_btlpm->lpm_enable = (c != '0') ? 1 : 0;
	return count;
}

static const struct proc_ops lpm_fops = {
	.proc_open = lpm_open,
	.proc_read = seq_read,
	.proc_write = lpm_write,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int aic_btlpm_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct aic_btlpm_data *data;

	data = devm_kzalloc(dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->bt_rst_n = devm_gpiod_get_optional(dev, "bt_rst_n", GPIOD_OUT_HIGH);
	if (IS_ERR(data->bt_rst_n))
		return dev_err_probe(dev, PTR_ERR(data->bt_rst_n), "bt_rst_n gpio\n");

	if (data->bt_rst_n) {
		/* Pulse reset: assert (logical 1 = physical LOW), wait, deassert (logical 0 = physical HIGH) */
		msleep(20);
		gpiod_set_value_cansleep(data->bt_rst_n, 0);
		msleep(50);
	}

	data->bt_wake = devm_gpiod_get_optional(dev, "bt_wake", GPIOD_OUT_HIGH);
	if (IS_ERR(data->bt_wake))
		return dev_err_probe(dev, PTR_ERR(data->bt_wake), "bt_wake gpio\n");

	data->bt_hostwake = devm_gpiod_get_optional(dev, "bt_hostwake", GPIOD_IN);
	if (IS_ERR(data->bt_hostwake))
		return dev_err_probe(dev, PTR_ERR(data->bt_hostwake), "bt_hostwake gpio\n");

	data->btwrite_state = 1;
	g_btlpm = data;
	platform_set_drvdata(pdev, data);

	data->bt_dir = proc_mkdir("bluetooth", NULL);
	if (data->bt_dir) {
		data->sleep_dir = proc_mkdir("sleep", data->bt_dir);
		if (data->sleep_dir) {
			proc_create("btwrite", 0660, data->sleep_dir, &btwrite_fops);
			proc_create("lpm", 0660, data->sleep_dir, &lpm_fops);
		}
	}

	dev_info(dev, "aic8800_btlpm initialized (rst=%d wake=%d hostwake=%d)\n",
		 !!data->bt_rst_n, !!data->bt_wake, !!data->bt_hostwake);
	return 0;
}

static void aic_btlpm_remove(struct platform_device *pdev)
{
	struct aic_btlpm_data *data = platform_get_drvdata(pdev);

	if (data && data->bt_dir)
		proc_remove(data->bt_dir);
	g_btlpm = NULL;
}

static const struct of_device_id sunxi_btlpm_ids[] = {
	{ .compatible = "allwinner,sunxi-btlpm" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, sunxi_btlpm_ids);

static struct platform_driver sunxi_btlpm_driver = {
	.probe = aic_btlpm_probe,
	.remove = aic_btlpm_remove,
	.driver = {
		.name = "sunxi-btlpm",
		.of_match_table = sunxi_btlpm_ids,
	},
};
module_platform_driver(sunxi_btlpm_driver);

MODULE_DESCRIPTION("AIC8800 Bluetooth LPM driver for Linux 7.3");
MODULE_LICENSE("GPL");
