#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (c) 2026 TheRealMatthew4
# Payload format after mkpayload.sh by Haipeng Lin (jimmielin/xt2575-mainline-linux).
#
# mkimage-vegas.sh UBOOT_BUILD Image OUT.img [your_stock_boot.img]
#
# OUT.img goes in boot_a: U-Boot, then at 4 MiB a FIT holding the Linux kernel and, if you give your
# phone's own stock boot.img, Android's kernel for the menu's "Android" entry.
# Never share an image made with a stock boot.img: that kernel is not yours to redistribute.
set -euo pipefail
[ $# -ge 3 ] || { sed -n '5,12p' "$0"; exit 1; }
B=$(realpath "$1"); img=$(realpath "$2"); out=$(realpath -m "$3")
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
lz4 -q -12 --favor-decSpeed "$img" "$t/Image.lz4"
node() { echo "$1 { description = \"$2\"; data = /incbin/(\"$3\"); type = \"kernel\"; arch = \"arm64\"; os = \"linux\"; compression = \"$4\"; load = <0x80000000>; entry = <0x80000000>; hash { algo = \"sha256\"; }; };"; }
images=$(node kernel Linux "$t/Image.lz4" lz4); confs='linux { kernel = "kernel"; };'
if [ -n "${4:-}" ]; then
	unpack_bootimg --boot_img "$4" --out "$t/a" >/dev/null
	[ "$(head -c2 "$t/a/kernel" | od -An -tx1 | tr -d ' ')" = 1f8b ] || { echo "stock kernel is not gzip" >&2; exit 1; }
	images+=$'\n'$(node android Android "$t/a/kernel" gzip); confs+=' android { kernel = "android"; };'
fi
cat > "$t/p.its" <<EOF
/dts-v1/;
/ {
	description = "vegas payload for U-Boot";
	#address-cells = <1>;
	images { $images };
	configurations { default = "linux"; $confs };
};
EOF
"$B/tools/mkimage" -q -f "$t/p.its" "$t/p.itb"
u=$(stat -c %s "$B/u-boot.bin"); [ "$u" -lt 1048576 ] || { echo "u-boot.bin too large" >&2; exit 1; }
{ cat "$B/u-boot.bin"; head -c $((4194304 - u)) /dev/zero; cat "$t/p.itb"; } > "$t/blob"
gzip -9n < "$t/blob" > "$t/blob.gz"
mkbootimg --header_version 4 --kernel "$t/blob.gz" -o "$out"
[ "$(stat -c %s "$out")" -lt $((64*1024*1024)) ] || { echo "image does not fit boot_a" >&2; exit 1; }
echo "$out: $(stat -c %s "$out") bytes"
