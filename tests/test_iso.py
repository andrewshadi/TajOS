from pathlib import Path
import struct
p=Path('TajOS.iso').read_bytes();b=Path('TajOS.img').read_bytes();S=2048
assert p[16*S+1:16*S+6]==b'CD001'
assert struct.unpack_from('<I',p,16*S+80)[0]==len(p)//S
c=struct.unpack_from('<I',p,17*S+71)[0]*S
assert p[c+30:c+34]==b'\x55\xaa\x88\x02'
assert sum(struct.unpack_from('<16H',p,c))%65536==0
start=struct.unpack_from('<I',p,c+40)[0]*S
assert p[start:start+len(b)]==b
print('PASS: ISO9660 volume, El Torito catalog, embedded floppy image')
