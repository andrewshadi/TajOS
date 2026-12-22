#!/usr/bin/env python3
"""Make a minimal ISO9660 + El Torito 1.44MB floppy-emulation CD.
No external ISO tooling required. This ISO is BIOS-only, not UEFI/hybrid.
"""
from pathlib import Path
import struct
S=2048
p16=lambda n:struct.pack('<H',n)
p32=lambda n:struct.pack('<I',n)
b16=lambda n:struct.pack('>H',n)
b32=lambda n:struct.pack('>I',n)
both16=lambda n:p16(n)+b16(n)
both32=lambda n:p32(n)+b32(n)
img=Path('TajOS.img').read_bytes()
assert len(img)==1474560 and img[510:512]==b'\x55\xaa'
L,M,ROOT,CAT,BOOT=19,20,21,22,23
TOTAL=BOOT+len(img)//S
iso=bytearray(TOTAL*S)
def sector(n,data):
    assert len(data)<=S
    iso[n*S:n*S+len(data)]=data

def directory(extent,size,name,flags=0):
    n=len(name);r=bytearray(33+n+(n%2==0));r[0]=len(r);r[2:10]=both32(extent);r[10:18]=both32(size);r[18:25]=bytes([126,12,14,0,0,0,0]);r[25]=flags;r[28:32]=both16(1);r[32]=n;r[33:33+n]=name;return r

def path_table(big=False):
    return bytes([1,0])+(b32(ROOT)+b16(1) if big else p32(ROOT)+p16(1))+b'\0\0'

pvd=bytearray(S);pvd[:7]=b'\x01CD001\x01';pvd[8:40]=b'TAJOS'.ljust(32,b' ');pvd[40:72]=b'TAJOS_141'.ljust(32,b' ');pvd[80:88]=both32(TOTAL);pvd[120:124]=both16(1);pvd[124:128]=both16(1);pvd[128:132]=both16(S);pvd[132:140]=both32(10);pvd[140:144]=p32(L);pvd[148:152]=b32(M);pvd[156:190]=directory(ROOT,S,b'\0',2)
for i,n in [(190,128),(318,128),(446,128),(574,128),(702,37),(739,37),(776,37)]:pvd[i:i+n]=b' '*n
for i in [813,830,847,864]:pvd[i:i+17]=b'2026121400000000\x00'
pvd[881]=1;sector(16,pvd)
br=bytearray(S);br[:7]=b'\x00CD001\x01';br[7:39]=b'EL TORITO SPECIFICATION'.ljust(32,b'\0');br[71:75]=p32(CAT);sector(17,br)
sector(18,b'\xffCD001\x01');sector(L,path_table());sector(M,path_table(True));sector(ROOT,directory(ROOT,S,b'\0',2)+directory(ROOT,S,b'\1',2)+directory(CAT,S,b'BOOT.CAT;1')+directory(BOOT,len(img),b'TAJ.IMG;1'))
cat=bytearray(S);cat[0]=1;cat[4:28]=b'TajOS x86 BIOS'.ljust(24,b' ');cat[30:32]=b'\x55\xaa';cat[28:30]=p16((-sum(struct.unpack('<16H',cat[:32])))&65535);cat[32]=0x88;cat[33]=2;cat[38:40]=p16(1);cat[40:44]=p32(BOOT);sector(CAT,cat);iso[BOOT*S:]=img
assert sum(struct.unpack('<16H',cat[:32]))%65536==0
Path('TajOS.iso').write_bytes(iso)
print(f'ISO: {len(iso)} bytes, boot catalog LBA {CAT}, floppy image LBA {BOOT}')
