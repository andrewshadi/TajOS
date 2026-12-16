#!/usr/bin/env python3
"""Create a dedicated TajFS v2 image; never overwrite an existing file."""
import argparse
import struct
from pathlib import Path
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('image', type=Path, nargs='?', default=Path('TajData.img'))
p.add_argument('--legacy', action='store_true', help='Create the old 12-file format instead')
p.add_argument('--partition', action='store_true', help='Create a blank 4 MiB MBR disk for storage init CONFIRM')
a = p.parse_args()
with a.image.open('xb') as f:
    if a.partition:
        mbr=bytearray(512)
        mbr[450]=0xda
        struct.pack_into('<II',mbr,454,2048,2048)
        mbr[510:512]=b'\x55\xaa'
        f.write(mbr)
        f.truncate(8192*512)
    else:
        f.write(b'TJSD\x01\x0c' if a.legacy else b'TJSD\x02\x40')
        f.truncate(2048*512)
print(f'Created {a.image} ('+('4 MiB blank MBR disk).' if a.partition else f'1 MiB; TajFS v{1 if a.legacy else 2}).'))
