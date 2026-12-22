#!/usr/bin/env python3
"""Export TajFS v1/v2 documents from a dedicated image. Stop the VM first."""
import argparse
from pathlib import Path
import struct

def hash32(data):
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h

def valid_record(record):
    magic, checksum, size, kind, _ = struct.unpack_from('<IIHBB', record)
    if magic != 0x31464a54 or size > 4060 or kind not in (1, 2) or hash32(record[8:]) != checksum:
        return None
    try:
        if record[35] != 0:
            return None
        name = record[12:36].split(b'\0', 1)[0].decode('ascii')
    except UnicodeDecodeError:
        return None
    if not name or any(c not in 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_- ' for c in name):
        return None
    return name + ('.txt' if kind == 1 else '.tsv'), record[36:36+size]

def v2_copy(raw, slot, bank):
    offset = (1 + (bank*65 + slot)*9)*512
    record = raw[offset:offset+4096]
    meta = raw[offset+4096:offset+4608]
    magic, gen, digest, meta_digest = struct.unpack_from('<IIII', meta)
    if magic != 0x324d4a54 or not gen or hash32(meta[:12]) != meta_digest or hash32(record) != digest:
        return None
    if not any(record):
        return gen, None  # committed deletion
    item = valid_record(record)
    return (gen, item) if item else None

def records(raw):
    if len(raw) != 2048*512 or raw[:6] not in (b'TJSD\x01\x0c', b'TJSD\x02\x40'):
        raise ValueError('Not a dedicated TajData image')
    if raw[4] == 1:
        for slot in range(12):
            item = valid_record(raw[512+slot*4096:512+(slot+1)*4096])
            if item:
                yield item
    else:
        for slot in range(64):
            a, b = v2_copy(raw, slot, 0), v2_copy(raw, slot, 1)
            newest = b if b and (not a or 0 < ((b[0]-a[0]) & 0xffffffff) < 0x80000000) else a
            if newest and newest[1]:
                yield newest[1]

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('image', type=Path, nargs='?', default=Path('TajData.img'))
    p.add_argument('output', type=Path, nargs='?', default=Path('TajExport'))
    a = p.parse_args()
    with a.image.open('rb') as image:
        found = list(records(image.read(2048*512)))
    a.output.mkdir(exist_ok=False)
    for name, data in found:
        with (a.output/name).open('xb') as f:
            f.write(data)
        print(name)
    print(f'Exported {len(found)} file(s) to {a.output}')
if __name__ == '__main__':
    main()
