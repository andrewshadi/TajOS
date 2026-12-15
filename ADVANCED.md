# TajOS 1.0 — Advanced Systems Preview

This supersedes the earlier 1.3 Systems Preview. It is not a stable release: the host regression suite passes, but the new CPU and disk hardware paths have not been boot-tested in this environment. Keep the last known working ISO and data disks. Use a disposable VM only. Never attach physical disks or enter sensitive information into TajWeb.

## New features

- **TNA1 native x86 programs:** flat 32-bit binaries (maximum 4092 code bytes plus a four-byte magic), loaded into a zeroed 64 KiB arena. On first native launch, the kernel enables paging, installs ring-3 descriptors and a TSS, then uses IRET to enter CPL3. User code has bounded segments, user-accessible pages only in its arena, no port access, a dedicated privilege-transition stack, two numeric syscalls and a 100-PIT-tick timeout (about one second). One synchronous app runs at a time; desktop and network scheduling pauses during that interval. Faults from user mode return control to the shell. Output capped at 64 numbers. No native graphical/file API, no ELF/PE loader, no SMP, no general process scheduler, no security audit. No claim that hostile programs are safe.
- **Paging:** non-PAE identity mappings, 4 KiB pages below 16 MiB, 4 MiB supervisor pages above. Null page absent; kernel text and rodata read-only (CR0.WP); only the native arena has user access. Off on boot to preserve the known startup path; `paging on` or the first native program enables it until reboot. Requires x86 PSE. All other kernel code remains in a shared address space. Hardware behavior pending VM validation.
- **FAT32:** bounded 8.3 path traversal (up to 8 components, no dot traversal), directory listing and text import. New root `.TXT` export is restricted to the exact generated, marked 34 MiB TajImport superfloppy layout, never intended for general volumes. Maximum 4000 bytes; no overwrite, no delete, no subdirectory creation, no long filenames; allocates up to 8 contiguous clusters in one FAT sector and updates both FAT copies and FSInfo. Writes data, FAT then directory. Not crash atomic; a failed write can leave allocated but unreachable clusters. Use a disposable image, not a physical disk. Default QEMU attaches this disk in snapshot mode; changes are not persistent after shutdown. VirtualBox with a normal VDI can persist changes; back up first.
- **TajWeb:** native bounded single-member gzip decoding with CRC32, exact output size and 1 MiB expansion cap. Requests gzip or identity, retries identity on expanded-size overflow; unsupported encodings and corrupt data are rejected. Identity response limit remains 2 MiB. Plain HTTP now validates explicit framing and can stop at a complete response. Existing BearSSL TLS profile, 45 trust roots and Hubbub retained. No JavaScript, full CSS, DOM, HTTP/2/3 or modern multimedia.

## Quick VM test

Use the same VirtualBox BIOS, VBoxVGA, PS/2 mouse, 128 MiB RAM, NAT and Intel PRO/1000 MT Desktop settings. Boot the Advanced ISO alone first. Keep the old virtual disks unchanged. To test the new storage and program paths, use a fresh `TajImport.img` from the run bundle and convert it to a new VDI (never overwrite an existing disk):

```
VBoxManage convertfromraw TajImport.img TajImport-Advanced.vdi --format VDI
```

With the VM powered off, attach that VDI to IDE Primary Device 1 (slave). TajData, if needed, belongs on IDE Primary Device 0 (master); use a copy. Optical drive on secondary IDE. Do not use SATA for these test disks. QEMU's run bundle attaches both disposable image files automatically.

In TajOS Terminal:

```
version
fatmount
fatls
fatls DOCS
fatrun DEMO.TJB
native DEMO.TNA
paging
native BADMEM.TNA
native BADIO.TNA
native BADOP.TNA
native LOOP.TNA
native DEMO.TNA
```

Expected: bytecode and native demo print 42; paging reports active; BADMEM faults with vector 13 or 14, BADIO faults with 13, BADOP faults with 6, LOOP times out, final demo prints 42. These are **expected**, not observed VM results. If anything freezes, report the first failed command and reboot into the previous ISO.

`fatimport DOCS/NOTES.TXT` opens TajWrite. Press F1 to return to Terminal, then `fatexport TEST.TXT` and `fatls` to test standard file creation on the marked demo disk. `beep` tests the old PC speaker path. Test Google and Wikipedia in TajWeb; native gzip and HTTPS live compatibility remain unverified.

## Native SDK

```
python3 sdk/build.py sdk/demo.S MYAPP.TNA
```

GNU assembler and linker create flat 32-bit code at offset zero and the packer prepends `TNA1`. Copy the file onto the disposable FAT32 disk with host tools. At entry, code/data/stack addresses are offsets into the 64 KiB arena, stack starts at 0xfff0. `int $0x80`: EAX=1 prints unsigned EBX and returns EAX=0, EAX=0 terminates. Other values terminate with an error. No libraries or host runtime required in the guest. This ABI is provisional.

## Verification

`make all iso test` passes; host tests use ASan/UBSan. `tests/test_iso.py`, `tests/test_storage_export.py` and `tests/test_bridge.py` pass. The 32-bit standalone parser harness links but cannot execute in this sandbox. QEMU is missing and installing it was blocked by DNS. The expanded QEMU smoke test includes ring-3 execution, invalid memory/port access, invalid opcodes, timeout/recovery, paging, FAT32 export, and compressed HTTP. It has not been run. Existing compiler warnings are visible in the build log. No USB controller, PCM audio, Wi-Fi, broad physical hardware support, full FAT32 writes, stable application ABI, general process scheduler or full browser.
