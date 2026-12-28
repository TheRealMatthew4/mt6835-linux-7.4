# Change log (vegas)

Changes this fork adds for the Motorola Moto G Power 2026. It builds on Haipeng Lin's (jimmielin) mainline MT6835 work; see `vegas/README.md` for credits.

## Known bug: USB drives can crash or freeze the phone (2026-12-27)
Plugging in a USB drive can crash or freeze the phone. It happened twice on one phone, both times on the lock screen; the drive had also mounted correctly several times before. The first crash came one second after the USB host driver loaded. The cause is not confirmed and a fix is being worked on. Until then, do not rely on USB host mode.

## 2026-12-27 (USB host)
- The USB-C port can power and use a USB drive. New driver `drivers/regulator/sc8541-otg.c` opens the fast-charge chip's input gate so the charger's 5 V reaches the socket, and the charger driver pauses charging while it powers a device. The phone cannot charge while something is plugged in.
- `xhci-mtk-hcd` is built as a module and loaded when something is plugged in (`vegas-arch-linux/src/usb-host`).
- Tried on one phone with one FAT drive: it mounted on plug-in and again after a replug. Keyboards, mice and hubs are not tried. A restart while a drive was half detected once hung the shutdown.

## 2026-12-27 (mobile data stalls)
- Fixed pages hanging and connections timing out on mobile data (`vegas/modem/ccmni`): received packets were handed to GRO, whose queue this driver never flushed. In a test on one phone, 42 of 96 page loads failed before and none of 96 after.
- Uploads are still slow (about 25 to 45 KB/s in the same tests). The cause is not known.

## 2026-12-27 (sleep with cellular on)
- Incoming mobile data no longer wakes the phone (`vegas/modem`, module parameter `data_wake`, default off). Calls and texts still do. Data is delivered at the next wake.
- With the matching sleep script in `vegas-arch-linux`, the phone goes back to sleep after the modem's own housekeeping wakes. In a 10 minute test on the cable it was asleep for 424 of 600 seconds. A text and an incoming call each woke it. Battery drain is not measured.
- A README at the top of the repository says what this tree is for.

## 2026-12-26 (video encoding)
- Hardware video encoding (`vegas/video/venc/`, device tree node): H.264 and HEVC through MediaTek's encoder driver, enough for the Camera app to record video with sound. Tried on one phone, recordings of a dark scene only.

## 2026-12-26 (video decoding, 9 V charging)
- Hardware video decoding (`vegas/video/`): H.264, HEVC and VP9 through MediaTek's decoder driver and video coprocessor. Tried on one phone; no encoder yet.
- 9 V USB-C charging through the Type-C controller (`fusb302`), with the charge guard capping input to what the charger offers. Above 9 V and the 30 W charge pump are not supported.

## 2026-12-26 (remote kernel)
- A new kernel can be tried over SSH without writing to storage (`vegas/u-boot/push-kernel.sh`): 64 MB of RAM is reserved for it and U-Boot starts it once.

## 2026-12-26 (boot menu)
- U-Boot boot menu for Linux and Android, based on Haipeng Lin's MT6835 work (`vegas/u-boot/`). Loading kernels from the microSD card does not work yet.

## 2026-12-26
- The modem stays powered through system sleep, so an incoming call can wake the phone. Tested with short sleeps only.

## 2026-12-25
- Modem (CCCI) drivers and device tree; battery reading and SPMI fixes.

## 2026-12-24
- Light, proximity and pressure sensors; NFC controller.
- Camera capture program and launcher.
- Performance modes, internal storage and switching to Android.
- GPU up to 1.1 GHz.
- Temperature sensors work again after sleep; same heat limits as the 6.19 port.
- Flashlight pin fix.

## 2026-12-23
- First publication: deep sleep, boot from microSD, Wi-Fi, Bluetooth, speakers, microphones, headset jack, battery and charger, GPU (Panfrost), buttons, vibration, flashlight, accelerometer and gyroscope, camera power and sensors.
- Known then: one unexplained crash on resume.
