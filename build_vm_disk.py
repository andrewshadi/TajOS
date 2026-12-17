#!/usr/bin/env python3
"""Build a fresh BIOS VM hard disk with a boot payload and a writable TajData v2 partition."""
import argparse
import struct
from pathlib import Path
from build_usb import build, chs, START, SECTORS, DISK_SECTORS

DATA_START = 8192
DATA_SECTORS = 2048

def build_vm(floppy):
    disk = build(floppy)
    assert START + SECTORS <= DATA_START and DATA_START + DATA_SECTORS <= DISK_SECTORS
    disk[462:478] = (b'\0' + chs(DATA_START) + b'\xda' +
                    chs(DATA_START + DATA_SECTORS - 1) +
                    struct.pack('<II', DATA_START, DATA_SECTORS))
    disk[DATA_START*512:DATA_START*512+6] = b'TJSD\x02\x40'
    return disk

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('floppy', type=Path)
    p.add_argument('output', type=Path)
    args = p.parse_args()
    with args.output.open('xb') as f:
        f.write(build_vm(args.floppy.read_bytes()))
