/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_SUNXI_LOG_H_
#define _LINUX_SUNXI_LOG_H_

#include <linux/device.h>
#include <linux/printk.h>

#define sunxi_err(dev, fmt, ...) \
	do { if (dev) dev_err(dev, fmt, ##__VA_ARGS__); else pr_err(fmt, ##__VA_ARGS__); } while (0)
#define sunxi_warn(dev, fmt, ...) \
	do { if (dev) dev_warn(dev, fmt, ##__VA_ARGS__); else pr_warn(fmt, ##__VA_ARGS__); } while (0)
#define sunxi_info(dev, fmt, ...) \
	do { if (dev) dev_info(dev, fmt, ##__VA_ARGS__); else pr_info(fmt, ##__VA_ARGS__); } while (0)
#define sunxi_debug(dev, fmt, ...) \
	do { if (dev) dev_dbg(dev, fmt, ##__VA_ARGS__); else pr_debug(fmt, ##__VA_ARGS__); } while (0)
#define sunxi_err_once(dev, fmt, ...) \
	do { if (dev) dev_err_once(dev, fmt, ##__VA_ARGS__); else pr_err_once(fmt, ##__VA_ARGS__); } while (0)
#define sunxi_warn_once(dev, fmt, ...) \
	do { if (dev) dev_warn_once(dev, fmt, ##__VA_ARGS__); else pr_warn_once(fmt, ##__VA_ARGS__); } while (0)
#define sunxi_info_once(dev, fmt, ...) \
	do { if (dev) dev_info_once(dev, fmt, ##__VA_ARGS__); else pr_info_once(fmt, ##__VA_ARGS__); } while (0)

#endif /* _LINUX_SUNXI_LOG_H_ */
