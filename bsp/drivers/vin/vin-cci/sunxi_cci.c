/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright(c) 2020 - 2023 Allwinner Technology Co.,Ltd. All rights reserved. */
/*
 *
 * Copyright (c) 2007-2017 Allwinnertech Co., Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include "sunxi_cci.h"

/*
 * The CCI hardware path (CONFIG_CSI_CCI) is not part of the trimmed
 * sun60iw2 camera stack; sensors are accessed over I2C.  Keep the
 * platform hooks as no-ops for sensor_helper.c.
 */
int sunxi_cci_platform_register(void)
{
	return 0;
}

void sunxi_cci_platform_unregister(void)
{
}
