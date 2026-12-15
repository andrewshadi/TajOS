# TajOS 1.0

A tiny independent x86 operating system for retro computing and OS development, with a graphical desktop, multitasking, native HTTPS, office tools and audio on a 1.44 MB floppy.

## What's new in 1.3
- Responsive fullscreen (F11), maximization, resizable windows, browser reflow, clean TajWeb home page.
- Two-stage bootloader, native x86 applications and C SDK, initial ring-3 execution and paging.
- Persistent office files on a prepared legacy ATA disk or dedicated MBR data partition; no automatic formatting.
- Improved HTML/CSS, JPEG/PNG/GIF/BMP, gzip, image redirects and up to 12 images per page.
- Restricted FAT32 operations, AC97/WAV, hardware detection, ping and DNS diagnostics.

## System requirements
- Minimum tested on previous Web Update in VirtualBox: 16 MiB RAM, 9 MiB VRAM, one x86 core, legacy BIOS, VBE graphics and PS/2 input. Exact oldest physical CPU unverified.
- Recommended: 128 MiB RAM, 64 MiB VRAM, one CPU, VBoxVGA, legacy BIOS, ICH AC97 (optional), Intel PRO/1000 MT Desktop wired adapter (NAT), UTC hardware clock. RDRAND required for HTTPS.
- Boot from the 1.44 MB image or ISO; optional prepared IDE/ATA data disk for persistent files.

Host regression tests passed. Final-build guest fullscreen and partition persistence need retesting; physical hardware remains unverified. No JavaScript, full USB, native UEFI, or general AHCI/NVMe support. Use a disposable VM and backup disks. See README and STORAGE.md.
