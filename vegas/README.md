# Linux 7.4 on the Motorola Moto G Power 2026 (vegas, XT2617V, MT6835)

**Most of the phone works on Linux 7.4, but it is not finished:** see
[what still needs work](https://github.com/TheRealMatthew4/mt6835-mainline#still-to-work-on). This branch adds the phone to
[Haipeng Lin's MT6835 port](https://github.com/jimmielin/xt2575-mainline-linux). Calls, texts, mobile data, the cameras,
the fingerprint reader, Bluetooth with phone calls, FM radio, GPS, video decoding and deep sleep work, with a Wayland
desktop on the Mali GPU (Panfrost) and Arch Linux on a microSD card. All of it was tried on one phone only. The apps and system scripts are in [`vegas-arch-linux`](https://github.com/TheRealMatthew4/vegas-arch-linux).

In deep sleep (s2idle) the SoC stops its 26 MHz clock, bus, PLLs and DRAM, and wakes with a correct picture, touch and
USB. Asleep it drew about 19 mA, measured before the modem was added.

## Warning: heat limits, and no warranty

**Read this before you flash.** This is experimental software, tested on one phone. It comes with **no warranty of any
kind** (see sections 11 and 12 of [`COPYING`](../COPYING)). You use it at your own risk. It can overheat, crash, lose
data, or wear out or damage your phone or its battery.

This tree uses the same heat limits as our 6.19 port:

| Limit | Value |
|---|---|
| Kernel slows the CPU | **never** |
| Kernel slows the GPU | 85 °C |
| Kernel powers the phone off | **113.5 °C** |

- Under heavy CPU load the only protection below 113.5 °C is what the phone's firmware does by itself, which we have
  not measured.
- These limits have **not been load tested on 7.4**. Our long Turbo and Ultra tests ran with the earlier, stricter
  limits (slow at 85 °C, off at 100 °C).
- The temperature sensors are restored after sleep, but we have **not tested that the hardware over-temperature reboot
  actually fires**.
- The guard in [`perf/`](perf/) only acts in Turbo and Ultra, and only if you install its service. No overheating
  warning is included here.
- Do not leave the phone busy under a pillow, in a pocket, in direct sun, or unattended on a charger.

For stricter limits, give the CPU zones a `passive` trip with a cooling map and lower the `critical` values in
`arch/arm64/boot/dts/mediatek/mt6835.dtsi`.

## Credits

**This port, by [TheRealMatthew4](https://github.com/TheRealMatthew4)**, on top of Haipeng Lin's work:

- The vegas board file: pins, supplies and devices of this phone.
- Drivers for the FT8725 panel and touchscreen and the AW99703 backlight, brought to 7.4.
- Display scan-out through this phone's hypervisor, and its restore after sleep.
- Deep sleep: the SPM driver (`mt6835-lpm.c`) and the IOMMU, SMI, power domain, USB and microSD fixes.
- Sound: the I2S3 output, the speaker and earpiece amplifiers, microphones, headset jack and the ALSA UCM profile.
- Keeping the temperature sensors working after deep sleep (they came back blank), on top of Haipeng Lin's MT6835
  support in `lvts_thermal.c`.
- The GPU, the volume-up key, compressed swap, and starting Arch from the card.
- Battery percentage and charging: the SC89890H charger, the fuel gauge brought to 7.4, and the charge guard.
- Bluetooth (`vegas_btstp`) and the Wi-Fi/Bluetooth start and sleep scripts.
- Light, proximity, pressure and compass sensors without the sensor co-processor, auto-brightness and the Compass app.
- The modem: MediaTek's CCCI driver built for 7.4, its device tree, clock and power setup, and optional standard modem
  ports for ModemManager ([`modem/wwan/`](modem/wwan/)).
- Hardware video decoding: MediaTek's coprocessor messaging, decoder and encoder drivers brought to 7.4 ([`video/`](video/)).
- 9 V USB-C charging.
- USB host mode: the SC8541 gate that powers the USB-C port, and the USB controller reset that makes switching between a
  PC and a drive safe. Tried with one USB drive, also through sleep, and one keyboard; mice and hubs are untested.
- NFC, the GPU's full speed and overclock points, performance modes, and switching between Linux and Android.

Built on:

- **Haipeng Lin** wrote the MT6835 and MT6377 support this stands on:
  [xt2575-mainline-linux](https://github.com/jimmielin/xt2575-mainline-linux), kernel branch
  [`xt2575-mainline`](https://github.com/jimmielin/linux/tree/xt2575-mainline), for the Motorola moto pad 2026.
  Those commits are kept unchanged under their author's name; ours start after `c8b79ba0405`. The board file follows
  `mt6835-lenovo-sycamore.dts`, and the panel driver follows `panel-himax-hx83102.c` with the DSC handoff from that tree.
- The GPU supply and the volume-up keypad setup follow Lenovo sycamore's board file in Haipeng Lin's tree.
- The fuel gauge in `battery/` is **MediaTek Inc.**'s driver (copyright notices kept in each file; `mt6377-gauge.c`
  names wy.chuang as module author) with **Motorola**'s changes, from the vendor's GPL kernel.
- Internal storage is enabled with the settings of Haipeng Lin's Lenovo sycamore board file.
- The sensors, NFC and GPU use the upstream kernel drivers (`stk3310`, `bmp280`, `nxp-nci`, `panfrost`), by their
  authors, unchanged apart from the Panfrost changes in this branch.
- The I2S output follows MediaTek's `mt8192-dai-i2s.c`. The sound profile started from Haipeng Lin's and follows the
  MediaTek MT8192 profile of the [ALSA project](https://github.com/alsa-project/alsa-ucm-conf).
- Wi-Fi and Bluetooth use MediaTek's GPL connectivity drivers as ported to 7.4 by Haipeng Lin (not copied here).
- The touch controller's loading steps match FocalTech's GPL driver, and the backlight chip has a GPL driver too,
  both published by Motorola in [motorola-kernel-modules](https://github.com/MotorolaMobilityLLC/motorola-kernel-modules).
- The panel's start-up commands, timing and compression settings are **not in this repository**. No published source
  for this panel was found, so `extract-panel.py` reads them from your own phone's stock module (see Building).
- The hypervisor calls that map the display's buffers (`0xbb00ffa4`/`a5`/`a7`) are the ones in MediaTek's GPL
  `mtk_iommu.c`, published by Motorola in [kernel-mtk](https://github.com/MotorolaMobilityLLC/kernel-mtk).
- The sleep firmware calls and their arguments come from the vendor's GPL `mtk-lpm` modules and the stock device tree.
- The temperature sensor start-up commands sent again after sleep are those of **MediaTek Inc.**'s GPL
  `soc_temp_lvts.c`, published by Motorola in [kernel-mtk](https://github.com/MotorolaMobilityLLC/kernel-mtk).
- The SMI, IOMMU and fuel gauge register values come from MediaTek's and Motorola's vendor kernel for this SoC.
- Our commits are tested on one phone and not reviewed for upstream.

## License

Each file's SPDX line is authoritative.

| Part | License |
|---|---|
| Kernel and drivers, `vegas/battery/`, `vegas/haptics/`, `vegas/camera/` (except the two files below), `vegas/wifi/`, `build.sh`, `init.vegas` | GPL-2.0 (see [`COPYING`](../COPYING)) |
| `vegas/camera/vegas-cam-stream.c`, `vegas/camera/vegas-cam-up` | MIT, Copyright (c) 2026 TheRealMatthew4 |
| Board device trees | as their SPDX lines say (GPL-2.0 or MIT / BSD-2-Clause) |
| `vegas/ucm2/` | BSD-3-Clause ([`ucm2/LICENSE`](ucm2/LICENSE)) |
| `vegas/charge-guard/`, the two battery and charge `.service` files | MIT ([`charge-guard/LICENSE`](charge-guard/LICENSE)) |
| `vegas/sensors/`, `vegas/nfc/`, `vegas/android-switch/`, `vegas/perf/` except `vegas_cpuoc.c` | MIT (`LICENSE` in each) |
| `vegas/perf/vegas_cpuoc.c` | GPL-2.0 |
| `vegas/video/` | GPL-2.0, as each file's SPDX line says (MediaTek Inc.'s drivers) |

**No proprietary files are included.** The panel data and the touch firmware come from your own phone (see Building).

## Status

| | |
|---|---|
| Display, backlight, touch | works, at 120, 90 and 60 Hz |
| USB gadget with a serial shell | works |
| Deep sleep: 26 MHz, bus, PLLs, DRAM, DISP and MM_INFRA off | works |
| Wake by RTC alarm and by power button, picture correct | works |
| Sleep drain | **18.9 mA** (5 minutes unplugged, one unbroken sleep, by the PMIC's charge counter). It was 85 mA before items 5 to 8 below. About 250 mA awake with the screen on |
| microSD slot | works (SDR104), and the card survives deep sleep (10 cycles). It is kept powered asleep, so do not swap it then |
| Arch Linux from microSD | works, including deep sleep. `init.vegas` switches to the first partition of the card (read its security note) |
| A whole night asleep, cellular on | **57 % to 53 % in 10 hours 50 minutes (9:12 PM to 8:02 AM), about 0.4 % an hour**, asleep 98.9 % of the time, in 21 sleeps with none failed, no restart and no kernel errors (2026-12-31, unplugged, 5G standby). Once, on one phone; the battery only reports whole percents |
| Wi-Fi | works, off during sleep. Needs extra modules, see below |
| Bluetooth | works, with music and phone calls over a headset |
| Motion sensor (LSM6DSO) | works through IIO (`lsm6dso_accel`); auto-rotate uses it |
| Speakers, earpiece, microphones | work (checked by playing a tone and recording it) |
| Headphone jack | detection and playback work; left/right separation and the headset mic are not tested |
| Sleep drain with all of the above | **19.2 mA** (10 minutes unplugged, before the GPU was enabled; not measured since) |
| Battery percentage, charging, temperature limits | work with the parts in `battery/` and `charge-guard/`, see below |
| Hardware video decoding | H.264, HEVC, VP9 work, see [`video/`](video/) |
| Hardware video encoding and camera recording | H.264, HEVC; the Camera app records video |
| USB-C fast charging | 9 V works (`fusb302`). 30 W with PPS chargers is experimental and runs from userspace: [`src/fast-charge`](https://github.com/TheRealMatthew4/vegas-arch-linux/tree/main/src/fast-charge) |
| FM radio | works with wired headphones as the antenna, in stereo, see [`fm/`](fm/) |
| Fingerprint reader | unlocks the lock screen, from userspace and with FPC's program from your own phone: [`src/fingerprint`](https://github.com/TheRealMatthew4/vegas-arch-linux/tree/main/src/fingerprint) |
| Emergency alerts | **unproven**: tested with made-up messages only, no real alert yet: [`src/phone`](https://github.com/TheRealMatthew4/vegas-arch-linux/tree/main/src/phone) |
| GPS | a position by a window with the external GPS modules; not measured further |
| Volume and power keys | work |
| Temperature sensors | read, including after deep sleep (see the warning above about the limits) |
| Compressed swap (zram) | works |
| GPU (Mali-G57, Panfrost) | works; 120 fps in es2gears under a Wayland compositor; deep sleep still works |
| Cameras | all three take pictures and preview, see [`camera/`](camera/) |
| Modem | calls with sound, texts and 5G data work with a physical SIM ([`modem/`](modem/)). Calls and texts wake a sleeping phone; mobile data does not. 4G is sometimes refused after a restart, and uploads are slow on a weak signal. With cellular on, one phone slept through a whole night, see above |

**Fixed on 2026-12-24:** the kernel crashed with a bus error (SError in `pmif_spmi_read_cmd`) while the battery gauge was
being read. After a failed read, `spmi-mtk-pmif` sent the command again without releasing the failed one, which aborts
the bus on MT6835. A tight loop of fresh readings crashed the old kernel after about 6,000; with the fix, 236,000 passed.

**Known issue, seen once (2026-12-23):** on the first wake after a boot, CPU 0 stopped answering and the phone restarted.
There was also no picture (`flip_done timed out`), because CPU 0 handles the display's interrupts. The cause is not
known. It has not come back: on 2026-12-31, 21 boots with two sleeps each were clean, and one phone's log shows about
1,500 sleeps since 2026-12-28 with no lock-up in the kernel log.

**Fixed on 2026-12-31:** once (2026-12-24), the kernel crashed 1.7 seconds into booting, while switching off unused
clocks (external abort in `clk_disable_unused`). The likely cause: the display power domain is switched off and on once
at boot, and when that times out, the driver took every power domain down. It now tries again, and leaves the domain on
if it cannot be switched off. A faked timeout crashed the old kernel in the same place and not the new one, and 20 of 20
normal boots were clean. The real timeout has not been seen again; it would now log `disp: power-off 1 of 3 failed`.

The image built here boots Arch from the microSD card, or stays at a serial shell if there is none. Debug messages are
still in the drivers.

## Battery and charging

The charger (a Southchip SC89890H) is handled by the in-kernel `bq25890` driver. The percentage comes from MediaTek's
vendor fuel gauge (GPL-2.0, with Motorola's changes), built out of tree from `vegas/battery/`, after the kernel:

    make -C <this tree> O=<build dir> ARCH=arm64 LLVM=1 M=$PWD/vegas/battery modules

On the phone, put `mt6377-battery.ko` in `/usr/local/lib/vegas-battery/$(uname -r)/` and install
`vegas-battery-gauge.service`. Install `charge-guard/vegas-charge-guard` in `/usr/local/sbin/` with its service: it
raises the input current for wall chargers and applies the stock battery temperature limits. The battery is a 4.5 V type;
the kernel and the guard must both be from 2026-12-28 (4.5 V) or later, or charging stops early at 4.34 V.

Checked: a full charge ends by itself and reads 100 %, unplugging is detected, deep sleep still works. The percentage
used to run ahead of the battery in both directions; that is fixed in a calculation test (`battery/test/`), not yet
checked over a full charge and discharge. Sleep drain with these loaded: see the whole night above. The first estimate after a boot uses the battery
voltage, corrected for the charging current. If the readings are nonsense, `upower` may decide the battery is empty and suspend the phone.

## Vibration

`haptics/` is **AWINIC Technology**'s driver for the motor chip (an AW86224) as **Motorola** publishes it under the GPL in
[motorola-kernel-modules](https://github.com/MotorolaMobilityLLC/motorola-kernel-modules) (`drivers/misc/awinic/aw862x`),
changed here to build on 7.4. Build it after the kernel (`vegas/build.sh` leaves the symbol list it needs):

    make -C <this tree> O=<build dir> ARCH=arm64 LLVM=1 M=$PWD/vegas/haptics modules

On the phone, put `aw862x.ko` in `/usr/local/lib/vegas-haptics/$(uname -r)/`, install `vegas-haptics.service`, and copy
your stock `vendor/firmware/aw862xx_haptic.bin` to `/usr/lib/firmware/aw8622x_haptic.bin`. The motor's tuning numbers
come from your own phone too: with stock Android running,

    adb shell su -c 'cat /sys/firmware/fdt' > stock.dtb
    vegas/extract-haptics.py stock.dtb arch/arm64/boot/dts/mediatek/mt6835-motorola-vegas-haptics.dtsi

then build. Control it through `/sys/class/leds/vibrator/` (`duration` in ms, then `activate`).

## Flashlight

`/sys/class/leds/white:torch/brightness`, `0` to `100`, using the SoC's PWM at 200 kHz (`pwm-mediatek`, MT7981 register
layout, channel 1). Two things the OCP8135 needs, found by measuring the light with a camera:

- Below full brightness it only lights if it was woken first: from off, write `100`, wait 20 ms, then write the level.
- Below about 20 it stays nearly dark.

Only the torch pin is driven; the camera-flash pin is held low.

## Sound under PipeWire

The PCMs do not open until a route is on, so sound servers saw no speaker. The UCM profile in `vegas/ucm2/` now sets
the routes itself. Do not start PipeWire or WirePlumber a second time from a session script: two WirePlumbers fight
over the card and use two CPU cores.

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

5. **The System Power Manager has to be switched on.** Without that, and without a PSCI state deeper than cluster-off, only
   the CPUs sleep. `drivers/soc/mediatek/mt6835-lpm.c` makes the SiP calls (`0xc2000507`) and s2idle enters the stock
   state `0x010180ff`.
6. **Two things then kept the chip half awake.** UNIVPLL never stopped, because the EMI mux is a critical clock fed by it
   (it is parked on 26 MHz while asleep; `clk_ignore_unused` has to go too). And the modem, powered off, still asserts its
   resource requests, so they are masked. A modem driver will have to undo that.
7. **USB comes back in reset** once the bus stops. The mtu3 driver now notices and sets the controller up again.
8. **The bootloader leaves the UFS device powered and active**, which costs about 13 mA. Its supplies are switched off while
   no UFS driver claims them.

To see how deep a sleep went, compare the SPM debug flags at `0x1c001960` and `0x1c001978` after waking. On this phone
`0x10000000`/`0x3` means nothing was released, and `0x100080ff`/`0x1e06f` is the full sleep. The active requests are in
`0x1c001838` to `0x1c001850` and the masks from `0x1c00181c`.

If you see a white screen and a vblank timeout after resume on another MT6835 device, check item 1 first: read
`0x1e800100` before and after sleep. Items 2, 3, 5 and 6 are limited to `motorola,vegas` and may not apply to yours.

## Sensors

Stock Android reads these through a co-processor (SCP). Its firmware is not used: the pins go to the main processor.

| Chip | Where | How |
|---|---|---|
| STK3335 light and proximity | `i2c1`, 0x46 | `stk3310` driver |
| BMP580 pressure | `i2c9`, 0x47 | `bmp280` driver |
| MMC56xx compass | `i2c9`, 0x30 | read over `/dev/i2c` by `vegas-compassd` (needs `CONFIG_I2C_CHARDEV`) |

[`sensors/`](sensors/) has auto-brightness, the Compass app and a readout tool. The light calibration comes from one
comparison with Android. Proximity has not been tested with an object near, and the compass heading not checked.

## NFC

The controller (NXP SN220E) powers up and polls; reading a tag is not tested. [`nfc/vegas-nfc-test`](nfc/vegas-nfc-test)

## GPU speed and performance modes

The GPU runs up to the SoC's 1.1 GHz. 1.5 and 1.7 GHz are overclocks at 1.05 V, off unless asked for, at your own
risk: only short stress tests on one phone. [`perf/`](perf/) has the mode switch. `vegas_cpuoc` re-programs the CPU
clocks above MediaTek's limit, but CPU overclocking was only stable with extra voltage from a module that is not
included, so the mode switch leaves the CPU alone without it.

## Switching between Linux and Android

[`android-switch/`](android-switch/): each side writes the other's boot image to `boot_a` and reboots. It overwrites
`boot_a` only, but **keep a PC with `fastboot` at hand**. On Linux, internal storage stays off; `boot-android` loads
`ufshcd-core`, `ufshcd-pltfrm` and `ufs-mediatek` from `/usr/local/lib/vegas/<release>/ufs/`. Keep them out of
`/lib/modules`, so that nothing loads them by itself (that would change sleep drain). The generic scripts here are
adapted from the ones tested on the phone and have not been run in this exact form.

## Building

Needs clang/LLVM, `mkbootimg`, Python 3, a static aarch64 busybox, and two files from **your own phone's** stock
software. With the stock system rooted, find and copy them:

```bash
adb shell su -c 'find /vendor /vendor_dlkm /lib -name "dsi-panel-mot-vdo-txd-ft8725*.ko" -o -name "focaltech_ts_fw_txd_ft8725.bin"'
```

The panel module is `STOCK_PANEL` (required: without it there is no picture, and the kernel does not build). The touch
firmware is `TOUCH_FW` (without it there is no touch). Then:

```bash
BUSYBOX=/path/to/busybox STOCK_PANEL=/path/to/panel.ko TOUCH_FW=/path/to/focaltech_ts_fw_txd_ft8725.bin vegas/build.sh ../build-vegas boot-vegas.img
```

## Android apps with Waydroid (optional)

The normal build leaves out what [Waydroid](https://waydro.id) needs. To include it, build with `WAYDROID=1`:

```bash
WAYDROID=1 BUSYBOX=... STOCK_PANEL=... TOUCH_FW=... vegas/build.sh ../build-vegas boot-vegas.img
```

This adds `arch/arm64/configs/vegas_waydroid.config`. You also need Rust, because Linux 7.4 only has the Rust version of the
binder driver: install `rustc`, its `rust-src` component and `bindgen`, then check with `make LLVM=1 rustavailable`.
The build stops with a message if Rust or one of the options is missing.

The network parts are modules. The build puts them in `../build-vegas/modules-to-install`. Copy them to the phone before you start
the new kernel, for example with the memory card in your PC, mounted at `/mnt`:

```bash
sudo cp -a ../build-vegas/modules-to-install/lib/modules/* /mnt/usr/lib/modules/
sudo depmod -b /mnt $(cat ../build-vegas/include/config/kernel.release)
```

Then flash the image as described below. To check the running kernel on the phone:

```bash
zcat /proc/config.gz | grep -E 'BINDER_IPC_RUST|CROSS_MEMORY_ATTACH|CONFIG_COMPAT='   # three lines ending in =y
sudo modprobe -a veth bridge nft_masq && echo network modules found
```

After that, install Waydroid from your distribution and run `sudo waydroid init`.
Android 13 with the MAINLINE vendor image starts and runs on the phone's GPU (Mesa, Panfrost).

What went wrong here, so you do not have to find it again:

- **Rebuild every separate module** (Wi-Fi, sound and so on) from scratch against this kernel and install it in the folders of the
  new version name, `7.4.0-vegas-wd+`. The options change the layout of kernel structures, and old object files crash the phone
  while it starts.
- **Install the kernel's own modules too** (see above), or Android has no network.
- If Android runs but no app icons appear on the Linux side, the session cannot see the binder devices. This happens when the
  `waydroid-container` service has its own private mounts: mount binderfs outside of that service.
- Without `CONFIG_COMPAT`, Android stops after 4 seconds: the image also contains 32-bit programs.
- Without `CONFIG_CROSS_MEMORY_ATTACH`, Android's system server crashes over and over during its start.
- Start Waydroid after the modem is up. An Android that starts at the same time can make the modem miss its start.
- If `/vendor` on your system points to a copy of the stock Android, hide it from the `waydroid-container` service. Waydroid
  otherwise puts the stock Mali driver over its own Mesa one, and the display part crashes.

## Wi-Fi, Bluetooth and sound

These need files on the root file system that are not all in this repository.

- **Speaker amplifiers** are modules (`make modules`) and need `aw88395_acf.bin` and `aw88166_acf.bin` from your own
  phone's firmware. They are not included. Without them the sound card does not appear.
- **ALSA profile:** copy `vegas/ucm2/conf.d` and `vegas/ucm2/MediaTek` into `/usr/share/alsa/ucm2/`.
- **Wi-Fi and Bluetooth** use Haipeng Lin's port of MediaTek's GPL connectivity drivers and the `wmt-init` helper from
  [xt2575-mainline-linux](https://github.com/jimmielin/xt2575-mainline-linux), built against this kernel, plus the radio
  firmware from your own phone. `vegas/wifi/btstp` is our Bluetooth driver on top of them,
  with the sound of calls (SCO, which the radio keeps in its own memory; not yet heard in a real call); `vegas/wifi/vegas74-wifi` with
  its service and sleep hook loads everything and powers the radio off around sleep (the chip does not sleep deeply
  while it is on).

## Flashing, at your own risk

You need an unlocked bootloader and a backup of your own stock `boot_a`. Only `boot_a` is written:

```bash
fastboot flash boot_a boot-vegas.img
```

To go back, flash your stock `boot_a`. Never write `preloader`, `lk`, `logo`, `seccfg` or the identity partitions
(`nvram`, `nvdata`, `persist`, `proinfo`). The image does not use the phone's internal storage and
switches its power off about 30 seconds after boot.

For Arch, put an [Arch Linux ARM](https://archlinuxarm.org/) aarch64 root filesystem on an ext4 first partition of a
microSD card. If Arch does not get as far as its debug shell within 4 minutes, the phone restarts.

It opens a **root shell with no password** on USB serial. It is for bring-up only.

## Testing sleep

In the serial shell:

```sh
echo 0 > /sys/class/rtc/rtc0/wakealarm; echo +20 > /sys/class/rtc/rtc0/wakealarm
echo mem > /sys/power/state
dmesg | grep -E "scpsys: (disp|mm-infra)|PM:"
```

Both domains should say OFF and then ON, and the screen should come back with a correct picture.
