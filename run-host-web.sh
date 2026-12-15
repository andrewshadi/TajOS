#!/bin/sh
set -eu
cd "$(dirname "$0")"
if ! command -v qemu-system-i386 >/dev/null 2>&1; then
  echo 'Install QEMU first (Debian: sudo apt install qemu-system-x86).' >&2; exit 1
fi
image=TajOS.img
[ -f "$image" ] || { echo 'Missing TajOS.img; run make in source folder.' >&2; exit 1; }
py=python3
[ ! -x .venv/bin/python ] || py=.venv/bin/python
if command -v "$py" >/dev/null 2>&1; then
  if ! "$py" -c 'import playwright, PIL' 2>/dev/null; then echo 'Visual mode needs setup-visual.sh; Text mode still works.'; fi
  "$py" web_bridge.py &
  bridge_pid=$!
  trap 'kill "$bridge_pid" 2>/dev/null || true; wait "$bridge_pid" 2>/dev/null || true' EXIT
  trap 'exit 130' INT
  trap 'exit 143' TERM
  sleep 1
  if ! kill -0 "$bridge_pid" 2>/dev/null; then echo 'HTTPS helper failed to start. Close any older TajWeb helper using port 8765.' >&2; exit 1; fi
else
  echo 'Python missing: only native HTTP is available.' >&2
fi
[ -f TajData.img ] || python3 make_data_disk.py
qemu-system-i386 -drive file=TajData.img,format=raw,if=ide,index=0 -m 128M -vga std -rtc base=localtime -drive "file=$image,format=raw,if=floppy,snapshot=on" -boot a -nic user,model=rtl8139 "$@"
