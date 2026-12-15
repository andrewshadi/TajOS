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
