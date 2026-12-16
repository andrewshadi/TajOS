# TajOS 1.2 — Persistent Storage & Hardware Compatibility

TajOS is an independent graphical x86 operating system. This update focuses on keeping user data across reboots and supporting more legacy and SATA systems without increasing the core 1.44 MB boot image.

## What's new

- New TajFS v2 data disk with 64 document/spreadsheet slots (up to 4060 bytes each), double-copy commits and checksum-based recovery from interrupted saves.
- Save notes, wallpaper, theme and clock format with Ctrl+S or `settings save`.
- Scrollable TajFiles with keyboard navigation, open, rename and delete.
- Four legacy IDE positions and a limited native PCI SATA/AHCI driver with 512-byte logical sectors.
- Read FAT12, FAT16 and FAT32 disks; restricted FAT32 demo-volume export remains available.
- Legacy 12-file TajFS disks remain supported without automatic conversion.

## Downloads and setup

- `TajOS-1.2.zip`: complete bundle with boot images, source, a blank TajFS v2 disk and partition test disk.
- `TajOS-1.2.iso`: bootable BIOS CD image.
- `TajOS-1.2.img`: exactly 1,474,560 bytes (floppy image).
- `TajOS-1.2-USB.img`: larger BIOS USB-HDD boot image, not a native UEFI image.
- `TajOS-1.2-Data.img`: separate blank 1 MiB writable data disk.
- Source and SHA-256 checksums are included as separate downloads.

Attach the prepared data disk to a disposable VM and boot the ISO/floppy separately. Open Terminal and run `storage`; save documents with Ctrl+S and retain the same data disk after shutdown.

## Compatibility and validation

The release workflow requires the host regression suite, real QEMU boot tests, networking tests and cold-reboot IDE/AHCI storage integration tests before publishing. The new driver is limited to the first BIOS-configured PCI AHCI controller (ports 0–7). Physical computers are not certified; UEFI, NVMe, USB mass storage and native USB HID are not supported. Do not attach important drives or flash the data disk. Back up important files; see STORAGE.md for setup and limitations.

Earlier releases remain available.
