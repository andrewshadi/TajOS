#!/usr/bin/env python3
"""Build a flat TNA1 C program using GCC and GNU binutils."""
import pathlib, subprocess, tempfile, sys
if len(sys.argv)!=3: raise SystemExit('usage: python3 sdk/build_c.py file.c file.TNA')
sdk=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
 obj,elf,raw=[pathlib.Path(tmp)/x for x in ('a.o','a.elf','a.bin')]
 subprocess.check_call(['gcc','-m32','-Os','-ffreestanding','-fno-pie','-fno-pic','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-ffunction-sections','-mno-sse','-mno-mmx','-I',str(sdk),'-c',sys.argv[1],'-o',str(obj)])
 subprocess.check_call(['ld','-m','elf_i386','-T',str(sdk/'app.ld'),'-o',str(elf),str(obj)])
 subprocess.check_call(['objcopy','-O','binary',str(elf),str(raw)])
 data=raw.read_bytes()
 if not 0<len(data)<=4092: raise SystemExit('code size must be 1..4092 bytes')
 with open(sys.argv[2],'xb') as f: f.write(b'TNA1'+data)
