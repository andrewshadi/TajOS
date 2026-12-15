# TajOS 1.1 — Display and USB Update

An independent graphical x86 operating system with a 1.44 MB floppy boot image.

## What's new
- Dedicated BIOS USB-HDD image with MBR partition table.
- Boot-time resolution selector: 640×480, 800×600, 1024×768, 1280×1024, 1280×720, 1600×900 and 1920×1080, plus automatic selection.
- F11 fullscreen and Escape restore, a pixel-addressable Paint viewport and top-aligned Terminal text.
- Existing applications, native networking, SDK and experimental ATA document storage retained.

## Downloads
- TajOS-1.1.iso: CD/VM boot.
- TajOS-1.1.img: 1.44 MB floppy.
- TajOS-1.1-USB.img: 16 MiB raw legacy BIOS USB-HDD image; flash with Etcher to a disposable drive.
- TajOS-1.1.zip: source and all five boot images.
- TajOS-1.1-Source.zip: source archive.
- TajOS-1.1-Checksums.txt: SHA-256 verification.

Legacy BIOS/VBE required; native UEFI and Secure Boot are unsupported. USB boot is not a native USB storage driver. Test on disposable media and keep backups. Physical hardware compatibility is not certified. Release packaging requires all CI jobs to pass.
