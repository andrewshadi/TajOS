from pathlib import Path
import struct

FLOPPY_SECTORS = 2880
STAGE2_SECTORS = 4
KERNEL_LBA = 1 + STAGE2_SECTORS
MAX_SECTORS = FLOPPY_SECTORS - KERNEL_LBA

def build(boot, stage2, kernel):
    assert len(boot) == 512 and boot[-2:] == b'\x55\xaa', 'Invalid boot sector'
    assert len(stage2) == STAGE2_SECTORS * 512 and stage2[-8:] == b'TJ'+b'\0'*6, 'Invalid stage 2'
    sectors = (len(kernel) + 511) // 512
    assert 0 < sectors <= MAX_SECTORS, 'Kernel exceeds floppy capacity'
    stage2 = bytearray(stage2)
    padded = kernel.ljust(sectors*512,b'\0')
    checksum = sum(v[0] for v in struct.iter_unpack('<I', padded)) & 0xffffffff
    struct.pack_into('<HI', stage2, len(stage2)-6, KERNEL_LBA+sectors, checksum)
    return (boot + stage2 + kernel).ljust(FLOPPY_SECTORS*512,b'\0')

if __name__ == '__main__':
    kernel = Path('kernel.bin').read_bytes()
    image = build(Path('boot.bin').read_bytes(), Path('stage2.bin').read_bytes(), kernel)
    Path('TajOS.img').write_bytes(image)
    print(f'Kernel: {len(kernel)} bytes; {(len(kernel)+511)//512} sectors; limit: {MAX_SECTORS*512} bytes; image: {len(image)} bytes')
