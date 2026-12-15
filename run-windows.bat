@echo off
cd /d "%~dp0"
where qemu-system-i386.exe >nul 2>&1
if errorlevel 1 (
  echo Install QEMU for Windows and add its directory to PATH.
  pause
  exit /b 1
)
if not exist TajOS.img (
  echo Missing TajOS.img.
  pause
  exit /b 1
)
set "IMPORT="
if exist TajImport.img set "IMPORT=-drive file=TajImport.img,format=raw,if=ide,index=1,snapshot=on"
if exist TajData.img (
  qemu-system-i386.exe -cpu max -drive file=TajData.img,format=raw,if=ide,index=0 -m 128M -vga std -rtc base=utc -drive file=TajOS.img,format=raw,if=floppy,snapshot=on -boot a -nic user,model=rtl8139 %IMPORT%
) else (
  qemu-system-i386.exe -cpu max -m 128M -vga std -rtc base=utc -drive file=TajOS.img,format=raw,if=floppy,snapshot=on -boot a -nic user,model=rtl8139 %IMPORT%
)
