#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
# Copyright (c) 2026 TheRealMatthew4
# Build a boot_a image for the Motorola Moto G Power 2026 (vegas).
#   BUSYBOX=<static aarch64 busybox> [TOUCH_FW=<file>] vegas/build.sh <build dir> <output image>
# TOUCH_FW is the touch firmware from your own phone. It is not included here.
set -eo pipefail
[ $# = 2 ] && [ -f "$BUSYBOX" ] || { sed -n '3,6p' "$0"; exit 1; }
src=$(realpath "$(dirname "$0")/.."); mkdir -p "$1"; out=$(realpath "$1"); img=$(realpath -m "$2")
bb=$(realpath "$BUSYBOX")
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
m() { make -C "$src" O="$out" ARCH=arm64 LLVM=1 -j"$(nproc)" "$@"; }
KCONFIG_ALLCONFIG="$out/allconfig" m allnoconfig
m mediatek/mt6835-motorola-vegas.dtb
m Image.gz
mkbootimg --header_version 4 --kernel "$out/arch/arm64/boot/Image.gz" -o "$img"
echo "built $img"
