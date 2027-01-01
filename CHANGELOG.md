# Change log (vegas)

Changes this fork adds for the Motorola Moto G Power 2026. It builds on Haipeng Lin's (jimmielin) mainline MT6835 work; see `vegas/README.md` for credits.

## 2027-01-01 (a night asleep)
- `vegas/README.md`: one whole night asleep with cellular on: 57 % to 53 % in 10 hours 50 minutes (9:12 PM to 8:02 AM), about 0.4 % an hour, asleep 98.9 % of the time, in 21 sleeps with none failed, no restart and no kernel errors. One phone, one night, and the battery only reports whole percents.

## 2026-12-31 (first wake after a boot)
- `vegas/README.md`: the crash on the first wake is described better: CPU 0 stopped answering, and the missing picture was a result of that. The cause is still not known, and 42 sleeps after 21 fresh boots did not bring it back. Sleep with cellular on has now run for over 4 hours.

## 2026-12-31 (crash while starting up)
- **Fixed a crash during boot**, seen once on 2026-12-24. If switching the display power domain off and on at boot timed out, all power domains were taken down and the kernel then crashed on the unpowered display clocks. `mtk-pm-domains` now tries up to three times, and leaves the domain on if it cannot be switched off.
- Tested with faked timeouts (the old code crashes in the same place, the new code starts normally), 20 clean boots and 3 sleeps. The real timeout has not been seen again, so this is the likely cause and not a proven one.

## 2026-12-31 (status)
- `vegas/README.md`: the top and the status table are up to date, with the fingerprint reader and emergency alerts added, and link to the list of what still needs work. For a short time today it called the phone fully functional; that was too strong.
- `vegas/README.md`: the crash while reading the battery gauge is now listed as fixed (the fix was published on 2026-12-25).

## 2026-12-31 (90 and 60 Hz, quiet log)
- **The screen can now run at 90 and 60 Hz as well as 120.** 120 Hz stays the default. The slower rates keep the panel's clock and wait longer between frames. Counted on the phone: 60.3 and 90.5 pictures per second, no display errors. How much power this saves with the screen on has not been measured properly.
- **The log no longer fills up.** A message for every power switch of the graphics chip made about 32 lines and 100 writes to the memory card per second. It is a debug message now, and the card gets about 2 writes per second.
- **`vegas-cam-up`: a second stop could leave the camera sensor powered.** It now finishes switching off.

## 2026-12-30 (phone locks up while the GPU wakes)
- **Fixed a lock-up that ended in a restart, usually into fastboot.** If the GPU's speed was changed at the moment the GPU was waking up, each side waited for the other: setting the speed holds the clock lock and waits for the GPU's clock controller to wake, and waking it needs the same lock. Touch, memory card and everything else that needs a clock then stopped as well. Panfrost now changes the speed only while the GPU is awake, and otherwise applies it as soon as it wakes.
- It happened once here, and the kernel's crash report shows both sides waiting. With the fix, about 296,000 speed changes during 11,500 wake-ups in one minute caused no failure, and all 11 speeds were applied correctly. We did not repeat the lock-up on the old kernel on purpose.

## 2026-12-29 (easier Waydroid build)
- **The `WAYDROID=1` build now stops with a message if something is missing.** Before, it left the binder driver out without a word if Rust was not set up, and Android then could not start.
- It also collects the kernel's modules in `modules-to-install`, ready to copy to the phone. `vegas/README.md` has the commands, a check for the running kernel, and what to do if Android runs but shows no app icons.
- **The Waydroid kernel now has its own version name, `7.4.0-vegas-wd+`**, so the phone cannot load modules of the normal build by mistake. They do not fit and crash it. If you built it earlier, install your modules again under the new name.
- Tested from a fresh download: built with these instructions, started on the phone, and Android 13 came up on it.
- The normal build is unchanged.

## 2026-12-29 (Android apps, and a GPU crash)
- **New optional build for [Waydroid](https://waydro.id): `WAYDROID=1 vegas/build.sh ...`.** It adds `arch/arm64/configs/vegas_waydroid.config`: the binder driver (Rust), memory sharing, 32-bit programs, and the network options Android uses. Android 13 starts and runs on the phone's GPU. The normal build stays as it was. What you need, and what went wrong here, is in `vegas/README.md`.
- **Fixed a crash in the GPU driver.** If the GPU took longer than half a second to switch on, Panfrost's job timeout read a register of the unpowered GPU, and the phone restarted. It now waits until the GPU is on. The bug is also in Linux 7.4 itself. We checked the fix by delaying the power-on on purpose, three times.

## 2026-12-29 (charger after a USB device)
- **Fixed a cause of the phone not charging after swapping a USB drive for the charger.** If the charger sent a reset before the port had finished connecting, `tcpm` acted on the role left from the drive, switched the phone's own power output on and never switched it off again. The port now ignores a reset while nothing is attached. The bug is also in Linux 7.4 itself. It showed up once here; the cause comes from the code and matching log times, not from a repeat of the fault.

## 2026-12-29 (final Linux 7.4)
- **Updated from 7.4-rc1 to the final Linux 7.4** (5,836 upstream changes). Everything the phone did before still works in our tests: screen, touch, deep sleep, Wi-Fi, Bluetooth, calls, camera, video, sound, fingerprint and charging. FurMark runs at the same speed.
- The power cycle for `MTK_SCPD_CYCLE_AT_INIT` domains moved to where 7.4 now powers all domains on.
- `mt6377-battery` builds with the read-only name list that 7.4 expects.
- **Rebuild every separate module**: the version name changed from `7.4.0-rc1-vegas+` to `7.4.0-vegas+`, and so did the folders the modules are loaded from.

## 2026-12-29 (Wi-Fi address)
- **Fixed: the phone had a different Wi-Fi hardware address after every start**, so routers took it for a new device each time. Without the factory address, the driver makes one up from the time since power-on. `vegas/wifi/vegas74-wifi` now keeps one in `/etc/vegas-wifi-address`: put your phone's own address there, or it creates one at the first start. Kernel unchanged.

## 2026-12-29 (startup fixes)
- **The memory card is now checked for errors at every start.** The kernel was built to refuse a check of a mounted card, so the check failed every time and was skipped (`BLK_DEV_WRITE_MOUNTED`). `init.vegas` lets repairs run without questions, and the startup watchdog waits for them. A clean card adds almost no time; a full check of a 128 GB card took 11 seconds.
- **Fixed: `systemd-resolved` crashed once at every start.** The Wi-Fi driver sends a wireless event before its device is registered, which reached programs as network device number 0. The kernel now drops such early events.

## 2026-12-29 (Bluetooth calls, standard modem ports)
- **Bluetooth call sound** in `vegas_btstp`: the radio keeps the sound of calls in its own memory instead of sending it like other Bluetooth data, and the driver now passes it on as normal call sound. Not heard in a real call yet. Rebuild `vegas_btstp.ko`; kernel unchanged.
- **New `vegas/modem/wwan`:** shows the modem through Linux's WWAN framework, so ModemManager can find it with the plugin from `vegas-arch-linux`. Optional.
- README: a USB drive survives sleep, and a USB keyboard works.

## 2026-12-28 (USB drives and sleep)
- **Fixed: a USB drive plugged in during sleep hung USB, and the phone restarted itself a little later.** The host controller loses all its registers in deep sleep; `xhci-mtk` now notices that on wake and starts it again. The drive disconnects and comes back within about 2 seconds, so a file being copied at that moment is still interrupted. Checked with one 15-second sleep.

## 2026-12-28 (Bluetooth sound)
- **Fixed: choppy sound on Bluetooth headphones that connect to the phone by themselves**, as most do when switched on. The radio firmware used only small packets on such links, about 86 kbit/s, and close to half of the music was dropped. `vegas_btstp` now names the allowed packet types when the link is up. Measured with the same clip: 179 packets skipped in 9 seconds before, none after. Rebuild `vegas_btstp.ko`; kernel unchanged.

## 2026-12-28 (power supply list)
- Fixed: reading `/sys/kernel/debug/regulator/regulator_summary` locked up for good and took the charging service with it, until a forced restart. The I2C driver switched a placeholder supply for every message to the charger. It now uses a bus supply only when the device tree gives the bus one, and the placeholder is gone. Checked with five reads in a row, after sleep, and while powering a USB drive.

## 2026-12-28 (graphics and sleep)
- Fixed: the kernel logged a `regulator_disable` warning each time the phone went to sleep. Panfrost never enabled its two supplies for the OPP core, which then disabled one of them. Harmless on vegas, where both are always on. Checked with a suspend rehearsal and one real sleep.

## 2026-12-28 (FM stereo)
- **FM radio plays in stereo.** The chip only switched to stereo at signals stronger than a headphone cable usually gives. The driver patch in `vegas/fm` now moves that point by 12 dB (`stereo_boost`). Measured on four stations on one phone: left and right differ, the difference follows the music on the one checked closely, and it sounds good by ear. Rebuild `fmradio_drv_mt6631_6635.ko`; kernel unchanged.

## 2026-12-28 (FM radio)
- **FM radio works**, with wired headphones as the antenna: tuning, scanning, station and song text, and sound. New Connsys I2S input in the MT6835 sound driver, and [`vegas/fm`](vegas/fm/) with a patch for MediaTek's FM driver and build notes. Mono only at first, see above. Nothing changes until you add the modules.
- `wmt_drv.ko` has to be rebuilt with FM switched on. With that version Wi-Fi and Bluetooth still work, and GPS found its position while the radio was playing.
- The rate converter's registers cause a bus error when touched with their clock off. An early version of this change crashed the phone that way; the clock is now switched on first, and the register cache no longer writes them back.

## 2026-12-28 (battery status)
- `vegas/battery`: the battery no longer reports "Full" while the 30 W charge pump is still charging it. The main charger stops when the pump does the work, and that was taken for a full battery. "Full" now also needs less than 0.6 A flowing. Only the status was wrong, not the percentage. The module loads and reports normally; it has not been watched through another fast charge yet. Rebuild `mt6377-battery.ko`; the kernel image is unchanged.

## 2026-12-28 (video memory clash, safer push-kernel.sh)
- **If you use `vegas/u-boot/push-kernel.sh`, update it and the kernel first.** Earlier kernels listed the memory it writes to as reserved but did not really keep it free, because our device tree is switched in too late for that. The script could overwrite memory in use; it froze one phone. The kernel now reserves `0xa0000000-0xa3ffffff` in `arch/arm64/kernel/setup.c`, and the script writes nothing unless `/proc/iomem` shows the range as reserved. Install this kernel over USB, not with the old script.
- **Video memory clash fixed** (`drivers/iommu/mtk_iommu.c`): the video processor's fixed address blocks are now kept out of the general pool, so buffers for recording or screen sharing can no longer land on them.
- **Too many video encoders at once** (`vegas/video/venc`): when the video processor refuses one, only that one gets an error. Before, every running encoder was cut off or hung. With 12 at 1920x1088, 10 finished and 2 were refused; before, 8 had to be killed.
- The encoder also reports an error when it runs out of memory while starting, instead of waiting forever. That exact case did not come up in testing.
- Rebuild the kernel and `vegas_venc.ko`. Decoding, encoding and the camera were checked afterwards, and `push-kernel.sh` was tested over USB.

## 2026-12-28 (charging to 4.5 V, battery percentage)
- **Charges to 4.5 V** instead of 4.34 V. The stock software and its battery table show this is a 4.5 V battery, so it never got full before. Charging now ends at about 0.27 A (Motorola: 0.28 A); one full charge was watched to the end. Use the new `vegas/charge-guard` with it. Only for the original battery type.
- **Battery percentage:** each small step was counted as a full percent too often, so the number fell too fast in use and rose too fast on the charger. It now follows the measured charge and corrects itself gradually. Checked with calculations (`vegas/battery/test/`), not yet over a real night. A start with the charger plugged in no longer reads too high.
- "Full" is only accepted above 4.4 V with little current flowing.
- Rebuild the kernel (the device tree changed) and `mt6377-battery.ko`.

## 2026-12-28 (video codec stuck after some restarts)
- **Fixed the video decoder getting stuck on some startups** (2 of 8 on one phone). Browsers then hung for about 30 seconds before opening a video or the camera, and the log showed `null ptr dev=vcp_mboxdev ipi_id=1` followed by `ack time out`.
- `vegas/video/vdec`, `vegas/video/venc`: the drivers registered their video device before the handler for the video processor's replies, so a reply was lost if udev opened the device in between. They now register it last. Rebuild and reinstall `vegas_vdec.ko` and `vegas_venc.ko`; the kernel image is unchanged.
- Four restarts in a row were clean, with decoding, encoding and the camera checked after each.

## 2026-12-28 (camera notes)
- `vegas/camera/README.md` points to the new on-demand camera service in vegas-arch-linux. No kernel change.

## 2026-12-28 (FUSE)
- FUSE is now enabled in `vegas_bringup.config`. Flatpak's document portal needs it to hand apps files from outside their sandbox. Checked on one phone by reading a shared file from inside a Flatpak app.

## 2026-12-28 (USB drive crash fixed)
- **Fixed USB drives crashing or freezing the phone.** Kernels built from this tree on 2026-12-27 have the bug; update them. The USB block's host and device sides share a DMA engine, and once one side had been used the other read and wrote at wrong addresses. Going from a PC cable to a drive corrupted memory, and going back could hang the microSD.
- `drivers/usb/mtu3`: each role switch now stops the old side and resets the whole block, and the xHCI device exists only while the port is a host. `CONFIG_USB_XHCI_MTK` is now built in.
- Tested on one phone: 11 switches between a PC and host mode without errors, 8 of them with PC traffic running, then a FAT drive used and ejected after a PC connection. Sleeping with a drive plugged in is not tested.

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
