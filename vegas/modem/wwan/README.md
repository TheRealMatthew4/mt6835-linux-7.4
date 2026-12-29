# Standard modem ports (optional)

`ccci_wwan.ko` shows the built-in modem through Linux's own WWAN framework, so programs such as ModemManager can find it.
The modem's command channel becomes an AT port (`/dev/wwan0at0`), and the mobile data interfaces sit under the same device.

A channel is only taken while its port is open, so a program that uses `/dev/ttyC0` directly keeps working when nothing
has the AT port open.

Build after the modem modules, whose symbols it uses. The kernel's `CONFIG_WWAN` is off in this config, so `wwan_core.c`
is built as a module too, or set `CONFIG_WWAN=m`:

    make -C <kernel> O=<build> ARCH=arm64 LLVM=1 M=$PWD/vegas/modem/wwan \
         KBUILD_EXTRA_SYMBOLS="$PWD/vegas/modem/Module.symvers <wwan build>/Module.symvers" modules

ModemManager also needs the `ccci` plugin from
[vegas-arch-linux](https://github.com/TheRealMatthew4/vegas-arch-linux) (`src/modemmanager`).

**Status:** registering on the network, mobile data and the shared use with our own phone service worked on one phone.
Calls and texts through ModemManager still need testing by hand. Off by default.
