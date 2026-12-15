#!/bin/sh
set -eu
cd "$(dirname "$0")"
if ! command -v qemu-system-i386 >/dev/null 2>&1; then
  echo 'Install QEMU first (Debian: sudo apt install qemu-system-x86).' >&2; exit 1
fi
[ -f TajOS.img ] || { echo 'Missing TajOS.img.' >&2; exit 1; }
if [ ! -f TajData.img ] && command -v python3 >/dev/null 2>&1; then python3 make_data_disk.py; fi
if [ -f TajData.img ]; then set -- -drive file=TajData.img,format=raw,if=ide,index=0 "$@"; fi
if [ -f TajImport.img ]; then set -- -drive file=TajImport.img,format=raw,if=ide,index=1,snapshot=on "$@"; fi
exec qemu-system-i386 -cpu max -m 128M -vga std -rtc base=utc -drive file=TajOS.img,format=raw,if=floppy,snapshot=on -boot a -nic user,model=rtl8139 "$@"
