# FM radio

The Wi-Fi/Bluetooth chip (MT6631) also receives FM. The cable of wired headphones is the antenna. There is no AM: the chip
cannot receive it.

**Works** (one phone, 2026-12-28): tuning, scanning 87.9-107.9 MHz in about 5 seconds, RDS station text and song titles,
sound through wired headphones and Bluetooth. Wi-Fi, Bluetooth and GPS keep working next to it.

**Stereo:** as shipped, the chip plays stereo only from about -70 dBm, and fully from about -62. The headphone cable here gave
-72 to -80, so everything was mono (Motorola's own driver does the same). The patch makes the chip's signal meter read 12 dB
more, so stereo starts earlier; reported signal values are corrected back. The driver does this in memory, the firmware files
stay as they are. Module parameter `stereo_boost`: steps of 1.5 dB, 8 by default, 0 for the shipped behaviour. Scans then also
accept more weak stations.

**Not tested:** deep sleep while the radio is on.

## Parts

1. **Sound path**, in this kernel: the chip's sound enters through the Connsys I2S and a rate converter
   (`sound/soc/mediatek/mt6835/mt6835-dai-i2s.c`) and is recorded from the `Capture_2` device, with the mixer switches
   `UL2_CH1 CONNSYS_I2S_CH1` and `UL2_CH2 CONNSYS_I2S_CH2` on.
2. **Driver**: MediaTek's `fmradio` driver (GPL-2.0), not copied here. Get tag `MMI-W3WZ36.54-93-2` of
   [vendor-mediatek-kernel_modules-connectivity-fmradio](https://github.com/MotorolaMobilityLLC/vendor-mediatek-kernel_modules-connectivity-fmradio),
   apply `fmradio-7.4.patch` with `patch -p1`, delete its `Makefile` and copy in our `Kbuild`.
3. **`wmt_drv.ko`** from [xt2575-mainline-linux](https://github.com/jimmielin/xt2575-mainline-linux) rebuilt with
   `-D CONFIG_MTK_FMRADIO=1` added to `ccflags-y` in its `Kbuild`, or it refuses to switch FM on. If you use GPS, keep
   `-D CONFIG_MTK_COMBO_GPS=1` as well.
4. **Firmware** from your own phone in `/lib/firmware`: `mt6631_fm_v1_patch.bin`, `mt6631_fm_v1_coeff.bin` and `fm_cust.cfg`.
   Not included.

## Build

`WMT` is the folder of the rebuilt `wmt_drv`, `STUBS` the `stubs/include` folder of xt2575-mainline-linux:

    make -C <this tree> O=<build dir> ARCH=arm64 LLVM=1 M=<fmradio folder> VEGAS_WMT=$WMT \
        KBUILD_EXTRA_SYMBOLS=$WMT/Module.symvers \
        KCFLAGS="-include $STUBS/connsys_compat.h -I$STUBS -Wno-strict-prototypes -Wno-missing-prototypes -Wno-error" modules

Load `fmradio_drv_mt6631_6635.ko` after `wmt_drv.ko`; `/dev/fm` appears.

Do not add `-Dsoc` (MediaTek's own build files have it): it selects a much older chip and every register reads 0.

The Radio app is in [vegas-arch-linux](https://github.com/TheRealMatthew4/vegas-arch-linux/tree/main/src/radio).
