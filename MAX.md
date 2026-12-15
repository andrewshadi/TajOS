# TajOS 1.0 — consolidated development build

## Start here

The package includes TajOS.iso (VirtualBox), TajOS.img (floppy), complete source, demo disk, SDK, logs and checksums. No host browser or Python is required to run the normal guest or its native web browser. Keep the known-working 1.2 ISO and user disks backed up. This build is not certified stable: the two-stage boot path, new paging, physical storage and AC97 audio are compiled but have not been boot-tested in this environment.

VirtualBox: legacy BIOS (EFI off), 128 MiB RAM, one CPU, VBoxVGA, 64 MiB video, 3D off, PS/2 mouse, Intel PRO/1000 MT Desktop (82540EM), NAT, UTC hardware clock. Mount TajOS.iso on the optical drive. Select Intel AC97 audio if testing sound. Optional demo disk: convert TajImport.img to VDI with `VBoxManage convertfromraw TajImport.img TajImport.vdi --format VDI` (new destination). Attach only to IDE primary slave (Device 1); the separate TajData.img is for IDE primary master. No physical disks. QEMU launch scripts use the supplied raw disks; the FAT32 demo is attached snapshot-only. Use a disposable VM for testing.

## Commands inside TajOS Terminal (F1)

- `bootinfo` / `version` / `tajfetch`: boot metadata and system info.
- `lspci`: PCI bus inventory; `usbinfo`: USB host-controller detection, optional UHCI root-port status, not USB device support.
- `dns example.com`: IPv4 DNS lookup; `ping example.com`: three ICMP echo attempts, approximate times. NAT or remote filtering can prevent replies. These diagnostics run synchronously and are not available during browser requests.
- `audio test`: half-second 48 kHz stereo AC97 PCM test tone. `beep`: original PC speaker. `soundoff`: stop sound. AC97 uses a bounded DMA buffer and only selected Intel ICH AC97 I/O controllers.
- `fatmount`, `fatls`, `fatls DOCS`, `fatcat DOCS/NOTES.TXT`: list and read the demo disk.
- `play TONE.WAV`: play the supplied half-second WAV sample. Supports PCM 16-bit 48 kHz mono/stereo, at most 32768 frames. Not a full audio player.
- `native HELLO.TNA`: run external C application; `native COLOR.TNA`: draw to a 36x14 canvas displayed in Paint on normal exit. `native DEMO.TNA`: original assembly demo. Run these only in disposable VM until protection is verified.
- `fatimport WELCOME.TXT`, `fatexport MYFILE.TXT`, `fatrename MYFILE.TXT NEW.TXT`: import/export/rename. Export and rename limited to new/root 8.3 TXT names on marked demo image; no general FAT32 writes. No overwrite or long filenames.

## Native ABI

TNA1 = 4-byte magic + flat x86 code, max 4092 bytes, zeroed 64 KiB arena, initial stack 0xfff0. One synchronous application, execution budget 100 PIT ticks, 4096 non-exit syscalls, 64 numbers, 1023 text bytes. INT 0x80: EAX=0 exit; 1 print EBX unsigned; 2 print ECX bytes from arena offset EBX (ASCII/LF); 3 read timer ticks; 4 plot at EBX,ECX color EDX 0..235; 5 clear canvas to EBX. Invalid syscall or argument aborts. Text/numeric output buffered and printed on return (not interleaved); canvas is copied into Paint only on normal exit. C SDK `sdk/build_c.py` compiles freestanding C using GCC and binutils on host; this is not an in-guest compiler. Not a POSIX ABI, no general native application filesystem API or concurrent user processes. Existing built-ins remain ring 0. CPU isolation not hardware-verified.

## Browser

Preserves native BearSSL TLS 1.2, Hubbub tokenization, PNG/gzip and basic embedded CSS. Render buffer enlarged to 512 rows, 48 links. No full DOM, JavaScript, advanced layout, external CSS or video. Duktape source retrieval failed; no placeholder engine added. Do not enter sensitive data. Live HTTPS not retested here.

## Validation

Host compilation, ASan/UBSan regression tests, boot layout model, ISO checks and storage export passed. Test transcript included. QEMU not installed and network download unavailable; no VM/bare-metal boot, real ring-3 transitions, physical ATA, AC97 playback, PCI enumeration or live network diagnostics verified here. Hardware tests included in source for further verification. Full USB stack, general writable FAT32, general native GUI toolkit, JavaScript, broader hardware and stability are still outstanding. No claim of KolibriOS parity. Current kernel file fits within 1.44 MB floppy; disk capacity is not the blocker. Verify hardware before publishing a stable release.
