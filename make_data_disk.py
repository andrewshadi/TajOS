#!/usr/bin/env python3
"""Create a TajData image or prepare a blank VirtualBox VDI."""
import argparse
import json
import os
from pathlib import Path
import shutil
import stat
import struct
import subprocess
import tempfile

SECTOR_SIZE = 512
DATA_SECTORS = 2048
TAJFS_V1 = b'TJSD\x01\x0c'
TAJFS_V2 = b'TJSD\x02\x40'


def create_image(image, legacy, partition):
    with image.open('xb') as f:
        if partition:
            mbr = bytearray(SECTOR_SIZE)
            mbr[450] = 0xDA
            struct.pack_into('<II', mbr, 454, DATA_SECTORS, DATA_SECTORS)
            mbr[510:512] = b'\x55\xaa'
            f.write(mbr)
            f.truncate(8192 * SECTOR_SIZE)
        else:
            f.write(TAJFS_V1 if legacy else TAJFS_V2)
            f.truncate(DATA_SECTORS * SECTOR_SIZE)
    description = '4 MiB blank MBR disk' if partition else f'1 MiB; TajFS v{1 if legacy else 2}'
    print(f'Created {image} ({description}).')


def prepare_vdi(image):
    image = image.absolute()
    original = image.lstat()
    if image.suffix.lower() != '.vdi' or not stat.S_ISREG(original.st_mode):
        raise ValueError('Select a regular VirtualBox .vdi file')
    backup = image.with_name(image.name + '.before-tajdata')
    if backup.exists() or backup.is_symlink():
        raise ValueError(f'A disk backup already exists at {backup}')

    info = json.loads(subprocess.check_output(['qemu-img', 'info', '-f', 'vdi', '--output=json', image]))
    if info.get('backing-filename') or info['virtual-size'] < DATA_SECTORS * SECTOR_SIZE:
        raise ValueError('Select a standalone VDI of at least 1 MiB')
    extents = json.loads(subprocess.check_output(['qemu-img', 'map', '-f', 'vdi', '--output=json', image]))
    if not extents or any(not extent['zero'] or extent['data'] for extent in extents):
        raise ValueError('The VDI has allocated data. Select a blank dynamically allocated VDI.')

    with tempfile.TemporaryDirectory(prefix='.tajdata-', dir=image.parent) as temporary:
        directory = Path(temporary)
        prepared = directory / 'prepared.vdi'
        shutil.copy2(image, prepared)
        marker = TAJFS_V2.ljust(SECTOR_SIZE, b'\0')
        (directory / 'marker.img').write_bytes(marker)
        subprocess.run(['qemu-io', '-f', 'vdi', '-c', 'write -q -s marker.img 0 512',
                        '-c', 'flush', prepared.name], cwd=directory, check=True)
        subprocess.run(['qemu-img', 'dd', '-f', 'vdi', 'if=prepared.vdi', 'of=check.img',
                        'bs=512', 'count=1'], cwd=directory, check=True)
        if (directory / 'check.img').read_bytes() != marker:
            raise ValueError('Could not verify the TajData marker')
        with prepared.open('rb') as f:
            os.fsync(f.fileno())

        current = image.lstat()
        if (not os.path.samestat(original, current) or current.st_size != original.st_size
                or current.st_mtime_ns != original.st_mtime_ns or current.st_ctime_ns != original.st_ctime_ns):
            raise ValueError('The VDI changed during preparation. Power off the VM and try again.')
        os.link(image, backup)
        os.replace(prepared, image)

    folder = os.open(image.parent, os.O_RDONLY)
    try:
        os.fsync(folder)
    finally:
        os.close(folder)
    print(f'Prepared {image} for TajData v2.')
    print(f'Original disk kept at {backup}.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path, nargs='?')
    parser.add_argument('--legacy', action='store_true', help='Create the old 12-file format')
    parser.add_argument('--partition', action='store_true', help='Create a blank 4 MiB MBR disk for storage init CONFIRM')
    parser.add_argument('--prepare-vdi', action='store_true', help='Prepare an existing blank VDI while its VM is powered off')
    args = parser.parse_args()
    if args.prepare_vdi and args.image is None:
        parser.error('--prepare-vdi requires the path to an existing VDI')
    if args.prepare_vdi and (args.legacy or args.partition):
        parser.error('--prepare-vdi prepares a whole TajData v2 disk')
    try:
        if args.prepare_vdi:
            prepare_vdi(args.image)
        else:
            create_image(args.image or Path('TajData.img'), args.legacy, args.partition)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'{error}\n')


if __name__ == '__main__':
    main()
