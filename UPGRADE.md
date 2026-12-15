# TajOS 1.0 — integrated upgrade

This package supersedes the previous 1.3 Complete development build. The existing desktop, office apps, themes, native HTTP/TLS, FAT32 demo storage and native application architecture are retained. It is still a development build, not a verified stable release.

## New in this package

- Native first-frame GIF87a/GIF89a (including interlace, local/global palettes, transparency and bounded LZW) and uncompressed 24/32-bit BMP image decoding. Like PNG, source dimensions are limited to 512x512. GIF animation, JPEG and SVG are not implemented.
- Browser relative links handle dot segments, scheme-relative links and query-only URLs; bare hostnames now default to HTTPS. Use explicit `http://` for HTTP-only servers.
- `native INPUT.TNA DOCS/NOTES.TXT` runs the included C SDK example with an explicitly selected read-only input buffer (up to 4096 bytes). Syscall 6 returns input length; syscall 7 copies from the selected input offset ECX to user arena offset EBX, length EDX. Invalid bounds terminate the task. No arbitrary file opening or raw disk API from ring 3. Native execution remains unverified on hardware. Floating-point/SIMD access is blocked using CR0.TS during native execution; integer-only programs supported. This mitigation is not a complete security sandbox.
- `fatcopy DOCS/NOTES.TXT COPY.TXT` copies up to 4000 bytes of ASCII text into a new root TXT file on the marked demo volume. Does not overwrite, delete or modify arbitrary disks.
- Expanded WAV parser and AC97 buffer handling: integer resampling to 48 kHz stereo for 8/16-bit mono/stereo PCM at 8–48 kHz, up to four seconds per clip. No MP3, streaming or full mixer. Actual AC97 playback remains unverified.

## Run

Extract the ZIP. Mount `TajOS.iso` in a disposable legacy BIOS VirtualBox VM, 128 MiB RAM, VBoxVGA, 64 MiB video, no 3D, Intel PRO/1000 MT Desktop NAT, UTC RTC. For audio select Intel AC97. Optional `TajImport.img` must be attached as IDE primary slave (convert to VDI first using VBoxManage); `TajData.img` is IDE primary master. Preserve existing user disks separately. See MAX.md for VM steps; this document supersedes its prior limits. QEMU launch scripts use demo-disk snapshot mode. No external browser is required for native mode.

## Verification

Host compilation, ASan/UBSan GUI regression suite, real GIF fixtures, file-buffer bounds, FAT32 copy, audio resampling, boot image layout, ISO and storage-export tests passed. The new kernel is 509280 bytes, the floppy is 1474560 bytes and the link-time BSS ends below 16 MiB. QEMU and VirtualBox are not available in this environment; no live guest boot, network, CPU privilege transition or physical audio/storage tests were performed. JavaScript and functional USB device drivers remain absent. No claim of KolibriOS parity or security certification. Keep prior working build until guest testing passes.
