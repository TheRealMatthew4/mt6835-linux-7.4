#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0
# MOT_ORLANDO_S5KKDS (front, addr 0x2d): s5kkds.py init|start|stop
import fcntl, os, sys, time
BUS=[int(b[4:]) for b in os.listdir('/sys/bus/i2c/devices') if b.startswith('i2c-') and '/11ed2000.i2c/' in os.path.realpath('/sys/bus/i2c/devices/'+b)][0]
ADDR = 0x2d
from sensor_tables import S5KKDS_PRE_INIT as PRE_INIT, S5KKDS_INIT_8 as INIT_8, S5KKDS_INIT_16 as INIT_16  # make-sensor-tables.py

def dev():
    fd = os.open(f"/dev/i2c-{BUS}", os.O_RDWR)
    fcntl.ioctl(fd, 0x0706, ADDR)
    return fd

def w8(fd, r, v):
    os.write(fd, bytes([(r >> 8) & 0xff, r & 0xff, v & 0xff]))

def w16(fd, r, v):
    os.write(fd, bytes([(r >> 8) & 0xff, r & 0xff, (v >> 8) & 0xff, v & 0xff]))

def init(fd):
    w16(fd, 0x6010, 0x0001)
    time.sleep(0.01)
    for a, v in PRE_INIT: w16(fd, a, v)
    for a, v in INIT_8: w8(fd, a, v)
    for a, v in INIT_16: w16(fd, a, v)

def start(fd):
    w16(fd, 0x0202, 0x0c00)
    w16(fd, 0x0204, 0x0100)
    w8(fd, 0x0100, 0x01)

def stop(fd):
    w8(fd, 0x0100, 0x00)

if __name__ == "__main__":
    fd = dev()
    {"init": init, "start": start, "stop": stop}[sys.argv[1]](fd)
