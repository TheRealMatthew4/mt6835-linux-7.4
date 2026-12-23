# Linux 7.4 on the Motorola Moto G Power 2026 (vegas, XT2617V, MT6835)

Work in progress. This branch adds the phone to Haipeng Lin's MT6835 port and gets suspend (s2idle)
working with the display and multimedia power domains really off and a correct picture after waking. Power use asleep is
not low yet, and the cause has not been found.

## Credits

- **Haipeng Lin** wrote the MT6835 and MT6377 support this stands on:
  [xt2575-mainline-linux](https://github.com/jimmielin/xt2575-mainline-linux), kernel branch
  [`xt2575-mainline`](https://github.com/jimmielin/linux/tree/xt2575-mainline), for the Motorola moto pad 2026.
  Those commits are kept unchanged under their author's name; ours start after `c8b79ba0405`. The board file follows
  `mt6835-lenovo-sycamore.dts`, and the panel driver follows `panel-himax-hx83102.c` with the DSC handoff from that tree.
- The SMI, IOMMU and fuel gauge register values come from MediaTek's and Motorola's vendor kernel for this SoC.
- Our commits were written with heavy help from Claude (Anthropic). They are tested on one phone and not reviewed for
  upstream.

## License

GPL-2.0, like the rest of the kernel (see [`COPYING`](../COPYING)). Each file's SPDX line is authoritative.

**No proprietary files are included.** The touch controller needs a firmware file from your own phone's stock
`vendor` partition (`focaltech_ts_fw_txd_ft8725.bin`). Everything except touch is expected to work without it.

## Status

| | |
|---|---|
| Display, backlight, touch | works |
| USB gadget with a serial shell | works |
| Sleep with DISP and MM_INFRA off | works |
| Wake by RTC alarm and by power button, picture correct | works |
| Sleep drain | **still high: 85 mA** (10 minutes unplugged, by the PMIC's charge counter; about 250 mA awake with the screen on) |
| microSD root, Wi-Fi, Bluetooth, sound, modem, cameras | not on 7.4 yet |

This boots to a small test shell, not a full system. Debug messages are still in the drivers.

## What sleep needed

1. **The clock gate resets behind Linux's back.** Bit 2 of the gate at `0x1e800100` (`CLK_MMINFRA_SMI`) controls access to
   the SMI and IOMMU registers. It has to stay on while DISP powers off, or DISP's bus protection times out, so the IOMMU
   driver holds it. The MM_INFRA power cycle then resets it to off while the clock framework still counts it as on. Every
   SMI and IOMMU write after resume was silently dropped and the panel came back white. The fix bounces that held
   reference first thing in the IOMMU's runtime resume (`drivers/iommu/mtk_iommu.c`).
2. **This phone's hypervisor owns the display's page table.** Each scan-out buffer is mapped with an SMC, and mapped again
   after MM_INFRA has been off (`vegas_hypmmu_*` in `drivers/gpu/drm/mediatek/mtk_plane.c`).
3. **Firmware IOMMU state** is backed up and restored with the SiP call `0xc2000514`.
4. **Two SMI sub commons** (`0x1e807000`, `0x1e808000`) between `smi_common` and memory are programmed again on resume, as
   the vendor driver does. Whether this is needed on its own was not tested.

If you see a white screen and a vblank timeout after resume on another MT6835 device, check item 1 first: read
`0x1e800100` before and after sleep. Items 2 and 3 are limited to `motorola,vegas` and may not apply to yours.

## Building

Needs clang/LLVM, `mkbootimg`, and a static aarch64 busybox:

```bash
BUSYBOX=/path/to/busybox TOUCH_FW=/path/to/focaltech_ts_fw_txd_ft8725.bin vegas/build.sh ../build-vegas boot-vegas.img
```

## Flashing, at your own risk

You need an unlocked bootloader and a backup of your own stock `boot_a`. Only `boot_a` is written:

```bash
fastboot flash boot_a boot-vegas.img
```

To go back, flash your stock `boot_a`. Never write `preloader`, `lk`, `logo`, `seccfg` or the identity partitions
(`nvram`, `nvdata`, `persist`, `proinfo`). The test image does not use the phone's internal storage.

It opens a **root shell with no password** on USB serial and on telnet over USB networking. It is for bring-up only.

## Testing sleep

In the serial shell:

```sh
echo 0 > /sys/class/rtc/rtc0/wakealarm; echo +20 > /sys/class/rtc/rtc0/wakealarm
echo mem > /sys/power/state
dmesg | grep -E "scpsys: (disp|mm-infra)|PM:"
```

Both domains should say OFF and then ON, and the screen should come back with a correct picture.
