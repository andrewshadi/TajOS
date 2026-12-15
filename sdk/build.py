#!/usr/bin/env python3
"""Assemble a flat 32-bit TNA1 application using GNU binutils."""
import subprocess, sys, tempfile
from pathlib import Path
if len(sys.argv)!=3:
    raise SystemExit('usage: python3 sdk/build.py program.S program.TNA')
src,out=map(Path,sys.argv[1:])
with tempfile.TemporaryDirectory() as tmp:
    obj,raw=Path(tmp)/'app.o',Path(tmp)/'app.bin'
    subprocess.check_call(['as','--32','-o',str(obj),str(src)])
    subprocess.check_call(['ld','-m','elf_i386','-Ttext=0','--oformat=binary','-o',str(raw),str(obj)])
    data=raw.read_bytes()
    if not 0<len(data)<=4092: raise SystemExit('code size must be 1..4092 bytes')
    with out.open('xb') as f:f.write(b'TNA1'+data)
