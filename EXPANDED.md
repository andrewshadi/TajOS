# TajOS 1.0 Expanded — development build

## Boot architecture

Stage 1 reads four stage-2 sectors at LBA 1–4 into physical 0x8000. Stage 2 reads the kernel starting at LBA 5. BIOS CHS requests never cross an 18-sector track; each request uses a low-memory bounce buffer at 0x10000, then a temporary protected-mode copy writes the data above 1 MiB. The loader returns to real mode for BIOS calls. It checks the A20 gate, requires at least 16 MiB of BIOS-reported RAM, rejects invalid sector counts, and compares a 32-bit additive checksum of the sector-padded kernel. The checksum detects ordinary corruption, not malicious changes. VBE setup precedes final protected-mode entry at 0x100000. The kernel's BSS starts at 0x300000 and is cleared by entry.S. The 16 MiB low paging map covers the new kernel and BSS. The BIOS boot path remains experimental until actually booted in a VM.

The kernel payload budget is 2,875 sectors = 1,472,000 bytes; 2,560 bytes are reserved for both boot stages. The floppy remains exactly 1,474,560 bytes. There is no general floppy filesystem or dynamically loadable driver system yet. The main C translation unit uses -O2; third-party libraries retain size-focused flags. No speed benchmark has been performed.

## Browser

Hubbub accepts up to 256 KiB input with a 4 MiB parser arena. Embedded stylesheets support basic tag, class and ID selectors (including comma-separated lists), color and background-color, and simple cascade specificity and inline overrides for existing block rendering. Limits: 64 rules, 16 KiB per style block. No full CSS layout, external stylesheets, JavaScript, DOM or video. Native TLS and gzip remain in place; live network tests are still needed.

## VirtualBox

Use a copy of the known-good VM, existing BIOS/VBoxVGA/PS2 settings, 128 MiB RAM, NAT and Intel PRO/1000 MT Desktop NIC. Attach the new ISO and boot. Open Terminal and enter `bootinfo`: expected output reports the two-stage loader and the sector-padded kernel size, above 458752. Try TajWeb `taj://demo`, then Google/Wikipedia. To verify native apps and FAT32, attach a disposable copy of the Advanced demo disk as IDE primary slave and follow ADVANCED.md. If boot fails, note any text error before the desktop and revert to the old ISO. No UEFI support.

## Tests and limitations

`make all iso test` and `python3 tests/test_boot_layout.py` exercise image assembly, full-capacity synthetic payloads, CHS planning, checksum arithmetic, ELF relocation, paging table construction, HTML/CSS rendering and the existing host regression suite. These tests do not execute the BIOS stage or x86 privilege transitions. `make smoke` requires QEMU, not installed in the current build environment. Physical hardware, live web and VirtualBox checks remain unverified. USB, PCM audio, full FAT32 operations, full JavaScript/CSS and general app multitasking remain pending.
