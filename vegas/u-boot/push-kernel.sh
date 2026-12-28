#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (c) 2026 TheRealMatthew4
#
# UBOOT_BUILD=<u-boot build dir> push-kernel.sh Image root@phone
#
# Runs a new kernel on the phone once, over SSH. Nothing is written to the phone's storage: the kernel
# waits in reserved RAM, U-Boot starts it on the next start, and any later restart returns to the
# installed kernel. Needs both the U-Boot patches in vegas/u-boot/ and a kernel that really
# reserves 0xa0000000-0xa3ffffff (checked before anything is written). Extra ssh options (a key, a port) go in SSH_OPTS.
set -euo pipefail
: "${UBOOT_BUILD:?set UBOOT_BUILD to your U-Boot build directory}"
[ $# -eq 2 ] || { echo "usage: $0 Image root@phone" >&2; exit 1; }
img=$(realpath "$1"); host=$2
read -ra K <<< "${SSH_OPTS:-} -o ConnectTimeout=8"
want=$(python3 -I -c 'import re,sys; print(re.search(rb"#\d+ SMP PREEMPT [^\n\0]*?\d{4}(?=[\n\0 ])", open(sys.argv[1],"rb").read()).group().decode())' "$img")
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
lz4 -q -12 --favor-decSpeed "$img" "$t/Image.lz4"
cat > "$t/p.its" <<EOF
/dts-v1/;
/ {
	description = "vegas kernel update";
	#address-cells = <1>;
	images { kernel { description = "Linux"; data = /incbin/("$t/Image.lz4"); type = "kernel"; arch = "arm64"; os = "linux"; compression = "lz4"; load = <0x80000000>; entry = <0x80000000>; hash { algo = "sha256"; }; }; };
	configurations { default = "linux"; linux { kernel = "kernel"; }; };
};
EOF
"$UBOOT_BUILD/tools/mkimage" -q -f "$t/p.its" "$t/p.itb"
cat > "$t/stage.py" <<'PY'
import mmap, os, ctypes
data = open("/var/tmp/update.itb", "rb").read()
# The device tree node alone proves nothing: the running kernel must really keep this memory free,
# or writing here overwrites live data and can hang the phone.
def kept(start, end):
    for line in open("/proc/iomem"):
        span, _, name = line.strip().partition(" : ")
        a, b = (int(x, 16) for x in span.split("-"))
        if name == "reserved" and a <= start and b >= end:
            return True
    return False
if len(data) > 0x4000000 or not kept(0xa0000000, 0xa3ffffff):
    raise SystemExit("This kernel does not keep the memory for updates free. Nothing was written; install over USB instead.")
fd = os.open("/dev/mem", os.O_RDWR | os.O_SYNC)
m = mmap.mmap(fd, (len(data) + 0xfff) & ~0xfff, offset=0xa0000000)
m[:len(data)] = data
assert m[:len(data)] == data
f = mmap.mmap(fd, 0x1000, offset=0x4816f000)
ctypes.c_uint32.from_buffer(f, 0xff0).value = 0x58545550
os.unlink("/var/tmp/update.itb")
print("staged", len(data), "bytes")
PY
echo "sending $want"
scp -q "${K[@]}" "$t/p.itb" $host:/var/tmp/update.itb
scp -q "${K[@]}" "$t/stage.py" $host:/var/tmp/stage-update.py
ssh "${K[@]}" $host 'python3 /var/tmp/stage-update.py' || { ssh "${K[@]}" $host 'rm -f /var/tmp/update.itb'; exit 1; }
ssh "${K[@]}" $host 'sync; (sleep 1; systemctl reboot) >/dev/null 2>&1 &'
sleep 50
for i in $(seq 40); do got=$(timeout 15 ssh "${K[@]}" $host uname -v 2>/dev/null) && break; sleep 5; done
echo "phone is running: ${got:-nothing yet - hold power to get the installed kernel back}"
case "${got:-}" in "$want"*) echo "update worked";; *) echo "update did NOT take"; exit 1;; esac
