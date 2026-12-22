from pathlib import Path
import subprocess
import sys
import tempfile

SCRIPT = Path(__file__).resolve().parents[1] / 'make_data_disk.py'

with tempfile.TemporaryDirectory(prefix='taj-vdi-') as temp:
    folder = Path(temp)
    disk = folder / 'Empty VirtualBox disk.vdi'
    backup = disk.with_name(disk.name + '.before-tajdata')
    subprocess.run(['qemu-img', 'create', '-f', 'vdi', disk, '2G'], check=True)
    original = disk.read_bytes()
    prepare = [sys.executable, SCRIPT, '--prepare-vdi', disk]
    subprocess.run(prepare, check=True)
    assert backup.read_bytes() == original
    # VDI 1.1 stores the 16-byte creation UUID at byte 392.
    assert disk.read_bytes()[392:408] == original[392:408]
    first_sectors = folder / 'first-sectors.img'
    subprocess.run(['qemu-img', 'dd', '-f', 'vdi', f'if={disk}', f'of={first_sectors}',
                    'bs=512', 'count=2'], check=True)
    assert first_sectors.read_bytes() == b'TJSD\x02\x40'.ljust(1024, b'\0')
    installed = disk.read_bytes()
    assert subprocess.run(prepare, capture_output=True).returncode != 0
    assert disk.read_bytes() == installed

    used = folder / 'Used.vdi'
    subprocess.run(['qemu-img', 'create', '-f', 'vdi', used, '4M'], check=True)
    subprocess.run(['qemu-io', '-f', 'vdi', '-c', 'write -q -P 17 512 512', used], check=True)
    previous = used.read_bytes()
    refused = subprocess.run([sys.executable, SCRIPT, '--prepare-vdi', used], capture_output=True)
    assert refused.returncode != 0 and b'allocated data' in refused.stderr
    assert used.read_bytes() == previous
    assert not used.with_name(used.name + '.before-tajdata').exists()

print('PASS: blank VDI preparation, disk UUID and backup preserved, nonblank disks refused')
