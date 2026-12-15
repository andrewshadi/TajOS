"""Image assembly and BIOS read-plan model. Not an x86 emulator."""
from pathlib import Path
import sys, struct, subprocess
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from build_image import build, KERNEL_LBA, MAX_SECTORS, FLOPPY_SECTORS
boot=Path('boot.bin').read_bytes(); stage2=Path('stage2.bin').read_bytes(); kernel=Path('kernel.bin').read_bytes()
def checksum(payload):
    return sum(x[0] for x in struct.iter_unpack('<I',payload))&0xffffffff
def read_plan(end):
    lba=KERNEL_LBA
    while lba<end:
        track, offset=divmod(lba,18)
        cylinder, head=divmod(track,2)
        count=min(end-lba,18-offset)
        assert 0<=cylinder<80 and head in (0,1) and 1<=offset+1<=18
        assert count>0 and count+offset<=18 and count*512<=0x10000
        assert (cylinder*2+head)*18+offset==lba
        yield lba,count
        lba+=count
for n in (1,511,512,513,13*512,13*512+1,458752,458753,len(kernel),MAX_SECTORS*512-1,MAX_SECTORS*512):
    payload=bytes((i*13+i//512)%256 for i in range(n))
    img=build(boot,stage2,payload)
    end,expected=struct.unpack_from('<HI',img,512+2048-6)
    assert len(img)==1474560 and end==KERNEL_LBA+(n+511)//512
    copied=b''.join(img[lba*512:(lba+count)*512] for lba,count in read_plan(end))
    assert copied==payload.ljust((end-KERNEL_LBA)*512,b'\0') and checksum(copied)==expected
    corrupted=bytearray(copied);corrupted[-1]^=1;assert checksum(corrupted)!=expected
for n in (0,MAX_SECTORS*512+1):
    try: build(boot,stage2,b'X'*n)
    except AssertionError: pass
    else: raise AssertionError('invalid length accepted')
actual=Path('TajOS.img').read_bytes(); assert actual==build(boot,stage2,kernel)
assert len(kernel)>458752
sym={}
for line in subprocess.check_output(['nm','-n','kernel.elf'],text=True).splitlines():
    parts=line.split()
    if len(parts)==3:sym[parts[2]]=int(parts[0],16)
assert sym['_start']==0x100000
assert 0x100000<=sym['__kernel_data_start']<=0x300000
assert sym['__bss_start']==0x300000 and sym['__bss_end']<0x1000000
assert 0x100000+MAX_SECTORS*512<sym['__bss_start']
print('PASS: floppy image assembly, old-limit crossing, exact maximum, overflow rejection, CHS read-plan boundaries, checksum and relocated ELF/BSS layout (host model)')
