#!/usr/bin/env python3
"""Export TajFS .txt/.tsv files to a new host directory. Stop QEMU first."""
import argparse
from pathlib import Path
import struct

def records(raw):
    if len(raw)!=2048*512 or raw[:6]!=b'TJSD\x01\x0c':
        raise ValueError('Not a TajData image')
    for slot in range(12):
        record=raw[512+slot*4096:512+(slot+1)*4096]
        magic,checksum,size,kind,_=struct.unpack_from('<IIHBB',record)
        if magic!=0x31464a54 or size>4060 or kind not in (1,2): continue
        h=2166136261
        for b in record[8:]: h=((h^b)*16777619)&0xffffffff
        if h!=checksum: continue
        try: name=record[12:36].split(b'\0',1)[0].decode('ascii')
        except UnicodeDecodeError: continue
        if not name or any(c not in 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_- ' for c in name): continue
        yield name+('.txt' if kind==1 else '.tsv'),record[36:36+size]

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('image',type=Path,nargs='?',default=Path('TajData.img'));p.add_argument('output',type=Path,nargs='?',default=Path('TajExport'));a=p.parse_args()
    found=list(records(a.image.read_bytes()));a.output.mkdir(exist_ok=False)
    for name,data in found:
        with (a.output/name).open('xb') as f: f.write(data)
        print(name)
    print(f'Exported {len(found)} file(s) to {a.output}')
if __name__=='__main__': main()
