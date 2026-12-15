#!/usr/bin/env python3
"""Create a NEW 34 MiB marked test volume; never overwrite an existing file."""
import struct
import tempfile, subprocess, io, wave, math
import sys
from pathlib import Path
TOTAL = 69632
RES = 32
FAT = 544
DATA = RES + FAT * 2
TEXT = b'TajOS 1.0 FAT32 import test.\r\nThis text was read from a real FAT32 volume.\r\n'

PROGRAM = b"TJB1" + b"".join(struct.pack("<BI", op, arg) for op, arg in [(1, 6), (1, 7), (4, 0), (8, 0), (0, 0)])

# Flat native x86 fixtures. DEMO is built from sdk/demo.S; fault/loop cases
# intentionally test CPU-enforced boundaries and watchdog handling in the guest.
NATIVE = bytes.fromhex("544e4131bb060000006bdb07891d002000008b1d00200000b801000000cd8031c0cd80")
EXAMPLES = [(b"WELCOME TXT", TEXT), (b"DEMO    TJB", PROGRAM),
            (b"DEMO    TNA", NATIVE),
            (b"BADMEM  TNA", b"TNA1\xa1\x00\x00\x01\x00\xcd\x80"),
            (b"BADIO   TNA", b"TNA1\xe6\x80\xcd\x80"),
            (b"LOOP    TNA", b"TNA1\xeb\xfe"),
            (b"BADOP   TNA", b"TNA1\x0f\x0b")]

def build(path):
    examples=list(EXAMPLES)
    sdk=Path(__file__).resolve().parent/'sdk'
    with tempfile.TemporaryDirectory() as td:
        for source,name in [('demo_c.c',b'HELLO   TNA'),('graphics.c',b'COLOR   TNA'),('input.c',b'INPUT   TNA')]:
            dest=Path(td)/source.replace('.c','.TNA')
            subprocess.check_call([sys.executable,str(sdk/'build_c.py'),str(sdk/source),str(dest)])
            # Each small program fits a single sector in this demo fixture.
            payload=dest.read_bytes()
            assert len(payload)<=512
            examples.append((name,payload))
    boot = bytearray(512)
    boot[:11] = b'\xeb\x58\x90TAJOS   '
    struct.pack_into('<HBHBHHBHHHII', boot, 11, 512, 1, RES, 2, 0, 0, 0xf8, 0, 63, 255, 0, TOTAL)
    struct.pack_into('<IHHIHH', boot, 36, FAT, 0, 0, 2, 1, 6)
    boot[64:67] = bytes((0x80, 0, 0x29))
    struct.pack_into('<I', boot, 67, 0x54414a13)
    boot[71:90] = b'TAJ IMPORT FAT32   '
    boot[510:] = b'\x55\xaa'
    info = bytearray(512)
    struct.pack_into('<I', info, 0, 0x41615252)
    # Root cluster + file clusters + directory + nested file.
    wav=io.BytesIO()
    with wave.open(wav,'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000)
        w.writeframes(b''.join(struct.pack('<h',int(5000*math.sin(2*math.pi*440*i/48000))) for i in range(24000)))
    examples.append((b'TONE    WAV',wav.getvalue()))
    allocated = 1 + sum((len(data)+511)//512 for _,data in examples) + 2
    struct.pack_into('<III', info, 484, 0x61417272, TOTAL-DATA-allocated, 2+allocated)
    struct.pack_into('<I', info, 508, 0xaa550000)
    fat = [0x0ffffff8]+[0x0fffffff]*(allocated+1)
    root = bytearray(512)
    nested = bytearray(512)
    contents = []
    def entry(buf,i,name,attr,cluster,size):
        off=i*32
        buf[off:off+11]=name
        buf[off+11]=attr
        struct.pack_into('<HI',buf,off+26,cluster,size)
    cluster=3
    for i,(name,data) in enumerate(examples):
        entry(root,i,name,0x20,cluster,len(data))
        count=(len(data)+511)//512
        for j in range(count):
            contents.append((DATA+cluster+j-2,data[j*512:(j+1)*512]))
            if j+1<count: fat[cluster+j]=cluster+j+1
        cluster+=count
    dc=cluster
    entry(root,len(examples),b'DOCS       ',0x10,dc,0)
    entry(nested,0,b'.          ',0x10,dc,0)
    entry(nested,1,b'..         ',0x10,0,0)
    msg=b'Nested FAT32 directory test.\r\n'
    entry(nested,2,b'NOTES   TXT',0x20,dc+1,len(msg))
    contents += [(DATA+dc-2,nested),(DATA+dc-1,msg)]
    fat=struct.pack('<'+'I'*len(fat),*fat)
    with open(path, 'xb') as f:
        f.truncate(TOTAL*512)
        for sector, content in [(0,boot),(1,info),(6,boot),(7,info),(RES,fat),(RES+FAT,fat),(DATA,root)]+contents:
            f.seek(sector*512)
            f.write(content)

if __name__ == '__main__':
    build(Path(sys.argv[1] if len(sys.argv)>1 else 'TajImport.img'))
