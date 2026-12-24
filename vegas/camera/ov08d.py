#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0
# OV08D (rear wide, addr 0x10): ov08d.py init|start|stop
import fcntl,os,sys
BUS=[int(b[4:]) for b in os.listdir('/sys/bus/i2c/devices') if b.startswith('i2c-') and '/11ed1000.i2c/' in os.path.realpath('/sys/bus/i2c/devices/'+b)][0]; ADDR=0x10
from sensor_tables import OV08D_PREVIEW as PREVIEW  # make-sensor-tables.py
def dev():
    fd=os.open("/dev/i2c-%d"%BUS,os.O_RDWR); fcntl.ioctl(fd,0x0706,ADDR); return fd
def w(fd,r,v): os.write(fd,bytes([r,v]))
def r(fd,reg): os.write(fd,bytes([reg])); return os.read(fd,1)[0]
def init(fd):
    for a,v in PREVIEW: w(fd,a,v)
    w(fd,0xfd,1)
def start(fd):
    for a,v in ((0xfd,0),(0x20,0x0f),(0xe7,3),(0xe7,0),(0xfd,1),(0x01,3),(0xfd,0),(0xb6,0x20),(0xa0,1),(0xfd,1)): w(fd,a,v)
def stop(fd):
    for a,v in ((0xfd,0),(0x20,0x0b),(0xb6,0x30),(0xa0,0),(0xe7,3),(0xe7,0),(0xfd,1)): w(fd,a,v)
if __name__=="__main__":
    fd=dev(); {"init":init,"start":start,"stop":stop}[sys.argv[1]](fd)
