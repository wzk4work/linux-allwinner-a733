# Allwinner BSP VIN/ISP/CSI stack for the A733 (sun60iw2)

This directory is a trimmed port of the Allwinner vendor VIN / ISP / CSI
drivers to the mainline-based `a733-7.4` kernel
(`wzk4work/linux-allwinner-a733`).  It brings up the A733 (sun60iw2) MIPI
CSI receiver, ISP600 and VIN video capture pipeline, including the OV13855
camera on the Orange Pi 4 Pro.

Only the build closure for the A733 camera stack is kept.  The vendor
IOMMU driver, the other SoC platform headers, ~200 untested sensors,
`vin_test/`, `vin-rp/`, the actuator / sensor-power frameworks, the CSI
CCI path and all unrelated `bsp/include` headers were removed.  The tree
contains the minimal set needed to build `vin_io.ko`, `vin_v4l2.ko` and
`ov13850_mipi.ko` for `CONFIG_ARCH_SUN60IW2=y`.

## Where the code comes from

* All files under `bsp/` are derived from the Orange Pi 6.6 BSP kernel:
  <https://github.com/orangepi-xunlong/linux-orangepi>, branch
  `orange-pi-6.6-sun60iw2` (downloaded as a tarball on 2026-12-28; branch tip
  at the time of writing: `2ac08e8c7cdc`), from `drivers/vin` and the
  `include/` headers actually needed by it.  Copyright notices and SPDX
  identifiers are kept in each file.
  `bsp/Kconfig`, `bsp/Makefile`, the Linux 7.4 API adaptations (v4l2-subdev
  `ci` argument, `format`/`crop`, void `remove`, `strscpy`, `noop_llseek`,
  `vb2_get_num_buffers`, `MODULE_IMPORT_NS("DMA_BUF")`, ...) and the fixes
  described below are new in this tree.

* `drivers/vin/vin-isp/sunxi_isp.c`: the DRAM "load image" fixup
  (`sunxi_isp_fixup_load_image()`) is written for this port.  The register
  layout follows the Allwinner 6.6 BSP (`isp600_reg_cfg.h`); the approach is
  based on `sun60i_isp_init_load_image()` in the mainline sun60i-ISP driver
  (tcmichals/linux-cubie, `drivers/media/platform/sunxi/sun60i-isp/
  sun60i_isp.c`, GPL-2.0).  The H3A statistics window programming follows
  the same mainline driver.  The black-level offset and the default WB gains
  were calibrated on the Orange Pi 4 Pro module.

  The gamma LUT is generated in the driver on first use from the standard
  gamma 2.2 formula, `y = 1023 * (i / 1023) ^ (1 / 2.2)`, in integer
  arithmetic and packed as 3 x 10-bit values per u32.  The CCM defaults to
  the identity matrix (Q8).  No third-party tuning tables are used; both can
  be disabled with the `gamma_on` / `ccm_on` module parameters.

* `drivers/vin/modules/sensor/ov13850_mipi.c`: the OV13855 register tables
  (`sensor_default_regs`, `sensor_2112x1568_60fps_regs`) are adapted from
  Rockchip's ov13855 camera driver, `drivers/media/i2c/ov13855.c`
  (Copyright (C) 2021 Rockchip Electronics Co., Ltd., GPL-2.0), via
  <https://github.com/orangepi-xunlong/linux-orangepi>, branch
  `orange-pi-6.1-rk35xx`.  The file is licensed `GPL-2.0-only` to match the
  Rockchip tables.

* `arch/arm64/boot/dts/allwinner/sun60iw2p1.dtsi`: `i2c0..i2c15` aliases
  for the TWI controllers (same numbering as the vendor 6.6 BSP board DT).
  The `vind0` (camera) nodes no longer reference the shared `mmu_aw` IOMMU
  node and the board DTS keeps `mmu_aw` enabled, so `de`, `ve`, `di` and
  `g2d` keep their IOMMU.  VIN uses physically contiguous buffers because
  the vendor IOMMU driver and the VIN IOMMU option were removed.

## Local changes beyond the mechanical port

* VIN/ISP: `sunxi_isp_fixup_load_image()` (input format/size, WB, CCM, gamma,
  BLC, H3A statistics windows, runtime WB updates in
  `sunxi_isp_frame_sync_isr()`), `sunxi_isp_sensor_type()` hook for the
  sensor driver, VIN 7.4 API updates.
* `ov13850_mipi.c`: OV13855 mode (2112x1568), `exp_val`/`gain_val` module
  parameters, I2C address handling.
* `vin.c` / `vin_core.c`: null-pointer checks in `vin_core_shutdown()`.
* GPIO: `config.c` resolves the sensor GPIOs with
  `fwnode_gpiod_get_index()` (the board DTS uses the standard
  `sensor1_reset-gpios` / `sensor1_pwdn-gpios` properties) and
  `vin_gpio_write()` / `vin_gpio_set_status()` drive them through the raw
  gpiod accessors, preserving the BSP's physical line-level convention.
  `drivers/gpio/gpiolib-of.c` is untouched; no legacy `of_get_named_gpio*`
  helpers are exported.

## License

The files keep their original SPDX identifiers (mostly `GPL-2.0-or-later`;
`ov13850_mipi.c` is `GPL-2.0-only`, matching the Rockchip tables); see the
SPDX header of each file.

## How to enable

```
CONFIG_AW_BSP=y
CONFIG_ARCH_SUN60IW2=y
CONFIG_AW_KERNEL_ORIGIN=y
CONFIG_AW_VIDEO_SUNXI_VIN=m
CONFIG_CSI_VIN=m
CONFIG_SENSOR_OV13850=m
CONFIG_FLASH=m
CONFIG_SENSOR_LIST=m
```

The board DT (`sun60i-a733-orangepi-4-pro.dts`) already contains the
`vind0` node (`sensor1: sensor@5812010` with `ov13850_mipi`, `twi_cci_id = 9`).
After loading `vin_io`, `ov13850_mipi` and `vin_v4l2` (in that order),
`/dev/video8` provides the
640x480 YU12 capture stream; `cam3a` (in the board project) reads the H3A
statistics and drives exposure / WB through the module parameters.
