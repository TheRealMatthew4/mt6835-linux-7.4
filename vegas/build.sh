#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
# Copyright (c) 2026 TheRealMatthew4
# Build a boot_a image for the Motorola Moto G Power 2026 (vegas).
#   BUSYBOX=<static aarch64 busybox> STOCK_PANEL=<panel .ko> [TOUCH_FW=<file>] [WAYDROID=1] vegas/build.sh <build dir> <output image>
# STOCK_PANEL and TOUCH_FW come from your own phone's stock software. Neither is included here.
set -eo pipefail
[ $# = 2 ] && [ -f "$BUSYBOX" ] && [ -f "$STOCK_PANEL" ] || { sed -n '3,6p' "$0"; exit 1; }
src=$(realpath "$(dirname "$0")/.."); mkdir -p "$1"; out=$(realpath "$1"); img=$(realpath -m "$2")
bb=$(realpath "$BUSYBOX")
python3 "$src/vegas/extract-panel.py" "$STOCK_PANEL" "$src/drivers/gpu/drm/panel/panel-focaltech-ft8725-stock.h"
{
	echo "dir /dev 755 0 0"
	echo "nod /dev/console 600 0 0 c 5 1"
	echo "dir /vegasbin 755 0 0"
	echo "file /vegasbin/busybox $bb 755 0 0"
	echo "file /init.vegas $src/vegas/init.vegas 755 0 0"
	echo "dir /lib 755 0 0"
	echo "dir /lib/firmware 755 0 0"
	[ -z "$TOUCH_FW" ] || echo "file /lib/firmware/focaltech_ts_fw_txd_ft8725.bin $(realpath "$TOUCH_FW") 644 0 0"
} > "$out/initramfs.list"
cat "$src"/arch/arm64/configs/{xt2575,vegas}_bringup.config > "$out/allconfig"
# WAYDROID=1: also what Android in a container needs (see vegas/README.md)
[ -z "$WAYDROID" ] || cat "$src/arch/arm64/configs/vegas_waydroid.config" >> "$out/allconfig"
m() { make -C "$src" O="$out" ARCH=arm64 LLVM=1 -j"$(nproc)" "$@"; }
# without a working Rust the build would leave the binder driver out and say nothing
[ -z "$WAYDROID" ] || m rustavailable || { echo "WAYDROID=1 needs Rust: install rustc, rust-src and bindgen, see vegas/README.md"; exit 1; }
KCONFIG_ALLCONFIG="$out/allconfig" m allnoconfig
if [ -n "$WAYDROID" ]; then
	missing=$(grep '^CONFIG_' "$src/arch/arm64/configs/vegas_waydroid.config" | grep -vxFf "$out/.config" || true)
	[ -z "$missing" ] || { echo "These Waydroid options did not get into the kernel:"; echo "$missing"; exit 1; }
fi
m mediatek/mt6835-motorola-vegas.dtb
m Image.gz
m modules    # writes Module.symvers, which the out of tree modules in vegas/ build against
mkbootimg --header_version 4 --kernel "$out/arch/arm64/boot/Image.gz" -o "$img"
if [ -n "$WAYDROID" ]; then
	rm -rf "$out/modules-to-install"
	m INSTALL_MOD_PATH="$out/modules-to-install" INSTALL_MOD_STRIP=1 modules_install
	echo "copy to /usr/lib/modules on the phone: $out/modules-to-install/lib/modules/$(cat "$out/include/config/kernel.release")"
fi
echo "built $img"
