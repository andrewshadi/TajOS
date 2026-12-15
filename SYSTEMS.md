> Historical first 1.3 preview notes. For the current build, use [ADVANCED.md](ADVANCED.md).

# TajOS 1.0 — systems development build

## Quick start

Use the same VirtualBox BIOS, VBoxVGA, PS/2 mouse, 128 MiB RAM, NAT and Intel PRO/1000 MT Desktop (82540EM) settings as 1.2. Boot the new ISO. Keep the old ISO and your TajData disk as backups; 1.3 does not change the TajData format. Do not attach physical disks. The optional 34 MiB FAT32 import disk is separate from the boot image and does not replace TajData.

For QEMU, the Run package includes both separate disks and the launcher attaches TajData as primary IDE master and TajImport as primary IDE slave (snapshot). For VirtualBox, extract TajImport.img from the Run package, convert it to a virtual disk with `VBoxManage convertfromraw TajImport.img TajImport.vdi --format VDI` (new destination, do not overwrite). With the VM powered off, attach the VDI to **IDE Primary Device 1 (primary slave)**. The original TajData disk, if used, belongs on IDE Primary Device 0. The optical drive can use Secondary Device 0. Do not put the import disk on SATA. VM disk I/O is not yet independently validated here.

Open Terminal (F1). Commands:

```
version
fatmount
fatls
fatrun DEMO.TJB
fatimport WELCOME.TXT
```

The sample bytecode should print 42. The text import opens TajWrite; Ctrl+S saves a new document to TajData (RAM-only if no marked disk is attached). Return to Terminal (F1), and run `beep` for a 200 ms PC speaker tone, or `soundoff`. The host emulator must expose audible PC speaker sound. The FAT volume is always read-only; up to 64 root entries listed, up to 256 sectors scanned; only short filenames, ASCII text import, 512-byte sectors, FAT32 primary partition or superfloppy. The importer rejects unsupported binary text and won't overwrite unsaved TajWrite work. No FAT writes or USB support.

## TJB1 program format

An external file starts with ASCII `TJB1`, followed by fixed five-byte instructions: one opcode and one little-endian unsigned 32-bit operand. Jump operands are zero-based instruction indices. Unused operands are ignored. Arithmetic wraps modulo 2^32, comparisons are unsigned. Stack capacity 64 values, instruction budget 10,000, print budget 64, maximum file size 4,000 bytes. Malformed input, unknown opcodes, stack overflow/underflow, division by zero, invalid jump or exhausted budget abort execution. No arbitrary memory access, syscalls or hardware access. It runs synchronously in the shell; it is not a native application ABI or a security boundary for native code.

| Opcode | Operation |
|---|---|
| 0 | HALT successfully |
| 1 | PUSH operand |
| 2 | ADD |
| 3 | SUB |
| 4 | MUL |
| 5 | DIV |
| 6 | EQ |
| 7 | LT |
| 8 | PRINT top value, pop |
| 9 | JMP operand |
| 10 | JZ operand, pop condition |
| 11 | DUP |
| 12 | DROP |

`make_fat_disk.py` generates a fresh demo volume and example binary. It refuses to overwrite files. The runtime needs no Python.

## Validation and limitations

`make all iso test`, `python3 tests/test_iso.py`, and `python3 tests/test_storage_export.py` passed in the build environment. Host tests are instrumented with AddressSanitizer/UndefinedBehaviorSanitizer, use an actual generated FAT32 image through a file-backed sector reader, and include corrupted metadata, cyclic file chains, I/O failure, MBR, text import, external execution, invalid code and tone timing. The existing browser/GUI/scheduler/office tests also pass. New QEMU smoke assertions cover disk detection, import, bytecode and sound control commands, but were not run locally because QEMU is unavailable. CPU exception gates and sound hardware delivery are compiled, not VM-tested. No live web retest. Keep this a development preview until those tests pass on the target VM. No claim of parity with KolibriOS.

Next engineering milestones: USB host controllers and mass storage, full filesystem writes and directory support, ring-3 processes and paging, native application ABI, PCM audio, browser DOM/CSS/JavaScript, and broader VM/bare-metal test matrix. Do not use TajWeb for sensitive data.
