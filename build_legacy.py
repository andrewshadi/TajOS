"""Create separate forced-resolution floppy test images, preserving 1.44 MB."""
from pathlib import Path
import struct
from build_image import build

boot = Path('boot.bin').read_bytes()
kernel = Path('kernel.bin').read_bytes()
for width in (640, 800):
    stage = bytearray(Path('stage2.bin').read_bytes())
    assert stage[2038:2040] == b'\0\0'
    struct.pack_into('<H', stage, 2038, width)
    Path(f'TajOS-{width}.img').write_bytes(build(boot, stage, kernel))
