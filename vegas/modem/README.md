# Modem (MediaTek CCCI) on Linux 7.4

MediaTek's GPL-2.0 CCCI drivers (`ccci_util`, `eccci`, `ccmni`, `conn_md`, `mddp`), taken from Google's mirror of the
5.15 `kernel_device_modules` tree and changed by TheRealMatthew4 (with Claude) to build and run as out-of-tree modules
on mainline 7.4. Their copyright headers are unchanged. `stubs/` has the shims added for mainline.

With a physical SIM this has given calls with sound, texts both ways and 5G data on one phone and one carrier.

## Build

    make -C <kernel> O=<build> ARCH=arm64 LLVM=1 M=$PWD/vegas/modem modules

## What else it needs

- The kernel side in this tree: the modem's reserved memory and device tree nodes, and the request switch in
  `mt6835-lpm.c` (write 1 to `/sys/module/mt6835_lpm/parameters/modem_requests` before starting the modem).
- **From your own phone, not included:** the modem firmware stays where the bootloader loads it from; starting it uses
  your Android system's `ccci_mdinit` and `ccci_rpcd` and copies of your radio partitions. Never share those.
- The userspace (start scripts, calls, texts, data) is in
  [vegas-arch-linux](https://github.com/TheRealMatthew4/vegas-arch-linux): `phone/usr/local/sbin/vegas-modem-start619`
  and `src/phone/`. Data and call sound also replay messages recorded from your own phone; see `src/phone/README.md`.

## Known problems

- One hard lockup going to sleep with cellular on. Not fixed.
- Calls and texts do not wake a sleeping phone.

## Sleep

The modem's power domain is marked as a wake-up path, so system sleep leaves it powered and an incoming
call can wake the phone. Also needed from userspace: switch the kernel's stuck-processor watchdog off
around suspend (it can mistake a processor idling in s2idle for a stuck one and panic). See
`src/sleep/vegas-sleep` in vegas-arch-linux. Tested with short sleeps only.
