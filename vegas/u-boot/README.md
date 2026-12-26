# Boot menu: U-Boot after Motorola's bootloader (vegas)

```
preloader → LK → U-Boot (in boot_a) → Linux or Android
```

This is **Haipeng Lin's** MT6835 U-Boot work ([jimmielin/xt2575-mainline-linux](https://github.com/jimmielin/xt2575-mainline-linux), `bootloader/`, written for the Lenovo XT2575 tablet). It was Haipeng's suggestion to use it here. The patch in this folder adds the Moto G Power 2026.

## What you get

A 2-second menu at every start. **Volume up/down** move, **power** selects.

| Entry | |
|---|---|
| Linux (default) | the kernel built into the image |
| Android | your phone's own Android, using the ramdisks and device tree LK already loaded. Nothing is written |
| Fastboot (U-Boot) | `fastboot boot Image.gz` runs a kernel once without flashing |
| USB console | U-Boot prompt on a USB serial port (Haipeng's `tools/uboot-acm.py`) |
| LK fastboot | Motorola's fastboot, for flashing |
| Restart | |

**Not working: loading kernels from the microSD card.** A kernel change still means building a new image and flashing `boot_a`. Haipeng's version loads from internal storage; that is left out here so Android's storage is not touched.

Tested on one XT2617V with an unlocked bootloader. Calls, sleep and the camera have not been retested when started this way.

## Build

You need an aarch64 cross GCC, `dtc`, `fdtoverlay`, `lz4`, `mkbootimg` and `unpack_bootimg`.

```bash
git clone https://github.com/jimmielin/xt2575-mainline-linux haipeng     # tested at c749f38
git clone https://source.denx.de/u-boot/u-boot.git && cd u-boot
git checkout -b vegas 901903cd
git am ../haipeng/bootloader/u-boot-patches/*.patch
git am /path/to/vegas/u-boot/0001-*.patch
export CROSS_COMPILE=aarch64-linux-gnu-
make O=../build mt6835_defconfig && make O=../build -j$(nproc)
```

Build the kernel with `vegas/build.sh`, then:

```bash
vegas/u-boot/mkimage-vegas.sh ../build path/to/arch/arm64/boot/Image uboot.img [your_stock_boot.img]
```

`your_stock_boot.img` must be the stock `boot` image of **your** phone's installed Android (the one you would flash to go back). Without it the Android entry does not work. Do not share an image that contains it.

## Install and recover

Keep a `boot_a` image that works before you start.

```bash
fastboot flash boot_a uboot.img
```

If the screen stays black or the phone keeps restarting, hold **power and volume down** until Motorola's fastboot appears and flash your working image back. Only `boot_a` is changed. Flash at your own risk.

Anything that writes `boot_a` (an older "Boot Android" or "Boot Arch" switcher, or an Android update) removes the menu.

## Licence

U-Boot is GPL-2.0-or-later, as are the patches and script here.
