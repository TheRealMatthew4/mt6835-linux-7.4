#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0
# MOT_VEGAS_OV50D (rear main, addr 0x10, 4096x3072 4-lane GRBG): ov50d.py init|start|stop
import fcntl, os, sys, time

BUS=[int(b[4:]) for b in os.listdir('/sys/bus/i2c/devices') if b.startswith('i2c-') and '/11db3000.i2c/' in os.path.realpath('/sys/bus/i2c/devices/'+b)][0]
ADDR = 0x10
from sensor_tables import OV50D_INIT as INIT, OV50D_PREVIEW as PREVIEW  # make-sensor-tables.py

def dev():
    fd = os.open(f"/dev/i2c-{BUS}", os.O_RDWR)
    fcntl.ioctl(fd, 0x0706, ADDR)
    return fd

def w8(fd, r, v):
    os.write(fd, bytes([(r >> 8) & 0xff, r & 0xff, v & 0xff]))

def write_table(fd, tbl):
    # Coalesce consecutive register writes into I2C bursts for speed
    i = 0
    n = len(tbl)
    while i < n:
        r0, v0 = tbl[i]
        if r0 == 0x0103:
            w8(fd, r0, v0)
            time.sleep(0.005)
            i += 1
            continue
        buf = bytearray([(r0 >> 8) & 0xff, r0 & 0xff, v0 & 0xff])
        j = i + 1
        while j < n and tbl[j][0] == tbl[j - 1][0] + 1 and len(buf) < 256 and tbl[j][0] != 0x0103:
            buf.append(tbl[j][1] & 0xff)
            j += 1
        os.write(fd, bytes(buf))
        i = j

def init(fd):
    write_table(fd, INIT)
    write_table(fd, PREVIEW)

def start(fd):
    w8(fd, 0x0100, 0x01)

def stop(fd):
    w8(fd, 0x0100, 0x00)

if __name__ == "__main__":
    fd = dev()
    {"init": init, "start": start, "stop": stop}[sys.argv[1]](fd)
