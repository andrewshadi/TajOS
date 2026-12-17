## Persistent Settings

This maintenance update fixes the confusing experience of losing settings after rebooting an ISO-only VM.

- Automatic saving of wallpaper, theme, clock format, smoothing, sound, splash, mouse speed and desktop icons on writable TajData v2.
- Clear storage and save status in Settings, with `settings status` in Terminal.
- A separate **TajOS-1.3.2-VM.vdi** with bootable BIOS OS and preconfigured persistent storage. The floppy image remains exactly 1,474,560 bytes.
- Notes and office files continue to use explicit Save/Ctrl+S. Changing settings does not commit unsaved notes.

### VirtualBox

For a fresh VM, choose the VDI as the existing normal writable hard disk. Use legacy BIOS (EFI off), IDE or compatible SATA/AHCI and PS/2 input. Boot from that hard disk without the ISO or another TajData drive. Restart after changing settings to confirm persistence. Keep the same VDI and avoid reverting snapshots.

For upgrades with existing saved files, back up and retain your existing TajData disk and boot the new ISO. ISO-only boots are still RAM-only. No arbitrary disk is formatted.

### Downloads

- VM.vdi: ready-to-use VM hard disk with a 1 MiB TajData partition.
- ISO: boot CD, attach separate prepared storage for persistence.
- IMG: original 1.44 MB floppy format.
- USB.img: BIOS USB-HDD boot image for disposable media.
- Data.img: blank separate TajData v2 disk.
- ZIP: sources, boot images and helpers.
- Source.zip and Checksums.txt: reproducible source and SHA-256 checksums.

The VDI is cold-boot tested with QEMU; physical-PC and VirtualBox-specific behavior are not certified. See STORAGE.md for restrictions.
