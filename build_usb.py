#!/usr/bin/env python3
"""Wrap the unchanged-size TajOS floppy payload in a BIOS USB-HDD disk.
The active MBR partition contains the raw TajOS boot payload, not FAT.
Requires BIOS INT 13h EDD (AH=42h); not a UEFI image.
"""
from pathlib import Path
import struct

START = 2048
SECTORS = 2880
DISK_SECTORS = 32768

def chs(lba):
    cyl, rem = divmod(lba, 255 * 63)
    head, sector = divmod(rem, 63)
    return bytes((head, sector + 1 | ((cyl >> 2) & 0xc0), cyl & 0xff))

def build(floppy):
    if len(floppy) != SECTORS * 512 or floppy[510:512] != b'\x55\xaa':
        raise ValueError('Expected a 1.44 MB TajOS floppy image')
    if any(floppy[446:510]):
        raise ValueError('Bootloader overlaps the MBR partition table')
    mbr = bytearray(floppy[:512])
    # 0x7f: alternative OS/raw partition; intentionally not a TajData DA partition.
    entry = b'\x80' + chs(START) + b'\x7f' + chs(START + SECTORS - 1)
    mbr[446:462] = entry + struct.pack('<II', START, SECTORS)
    disk = bytearray(DISK_SECTORS * 512)
    disk[:512] = mbr
    disk[START * 512:(START + SECTORS) * 512] = floppy
    assert struct.unpack_from('<II', disk, 454) == (START, SECTORS)
    assert disk[START * 512:(START + SECTORS) * 512] == floppy
    return disk

if __name__ == '__main__':
    image = build(Path('TajOS.img').read_bytes())
    Path('TajOS-USB.img').write_bytes(image)
    print(f'USB-HDD: {len(image)} bytes; active MBR partition at LBA {START}')
