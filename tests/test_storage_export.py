import sys, struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from export_files import records
raw=bytearray(2048*512);raw[:6]=b'TJSD\x01\x0c'
r=bytearray(4096);struct.pack_into('<IIHBB',r,0,0x31464a54,0,5,1,0);r[12:16]=b'Test';r[36:41]=b'Hello';h=2166136261
for b in r[8:]: h=((h^b)*16777619)&0xffffffff
struct.pack_into('<I',r,4,h);raw[512:4608]=r
assert list(records(raw))==[('Test.txt',b'Hello')]
raw[550]^=1;assert list(records(raw))==[]
print('PASS: TajFS export and corrupt record rejection')


from export_files import hash32
raw=bytearray(2048*512);raw[:6]=b'TJSD\x02\x40'
def write_copy(slot, bank, generation, record):
    off=(1+(bank*65+slot)*9)*512
    raw[off:off+4096]=record
    meta=struct.pack('<III',0x324d4a54,generation,hash32(record))
    raw[off+4096:off+4112]=meta+struct.pack('<I',hash32(meta))
write_copy(63,0,1,r)
assert list(records(raw))==[('Test.txt',b'Hello')]
write_copy(63,1,2,bytes(4096))
assert list(records(raw))==[]
raw[(1+(65+63)*9)*512+4096+12]^=1
assert list(records(raw))==[('Test.txt',b'Hello')]
print('PASS: TajFS v2 newest record, deletion and corrupt-commit fallback')
