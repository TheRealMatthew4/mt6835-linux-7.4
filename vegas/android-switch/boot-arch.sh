#!/system/bin/sh
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 TheRealMatthew4
# Run on rooted Android: write the Linux boot image to boot_a and reboot.
# Put your built image at $IMG and its checksum beside it:
#   sha256sum boot-linux.img | cut -d" " -f1 > boot-linux.img.sha256
set -e
IMG=/data/local/boot-linux.img
EXPECTED=$(cat "$IMG.sha256")

SLOT=$(getprop ro.boot.slot_suffix)
[ "$SLOT" = "_a" ] || { echo "REFUSING: unexpected slot $SLOT" >&2; exit 1; }
set -- $(sha256sum "$IMG")
[ "$1" = "$EXPECTED" ] || { echo "REFUSING: SHA-256 mismatch ($1)" >&2; exit 1; }
BOOT_DEV=/dev/block/by-name/boot_a
[ -b "$BOOT_DEV" ] || { echo "REFUSING: $BOOT_DEV not found" >&2; exit 1; }

dd if="$IMG" of="$BOOT_DEV" bs=4096 conv=fsync
sync
/system/bin/svc power reboot || /system/bin/reboot
