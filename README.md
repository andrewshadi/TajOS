# TajOS 1.4.1

**An independent graphical x86 operating system on a 1.44 MB floppy.**

TajOS is written in freestanding C and GNU assembly, with human-directed AI-assisted development. It is intended for retro computing, operating-system education and resource-constrained machines. Its native networking needs no host browser, Linux kernel, Python helper or AI service at runtime.

![Desktop](screenshots/1.3.1-131-desktop.png)
![Dark Settings](screenshots/1.3.1-131-dark.png)
![Light Settings](screenshots/1.3.1-131-light.png)
![Wallpapers](screenshots/1.3.1-wallpapers.png)
![TajWeb](screenshots/1.3.1-day-web.png)
![Game Center](screenshots/1.3.1-day-games.png)
![Beacon](screenshots/1.3.1-day-beacon.png)

*Images are rendered by the actual GUI code in a host test harness, not live VirtualBox captures.*

## New in 1.4.1

- TajFiles includes **Set Up Disk** for a spare, empty IDE or compatible AHCI drive. Use it after booting from CD, floppy or BIOS USB on a supported PC, or with an empty virtual hard disk attached to a VM.
- Setup saves documents and spreadsheets already saved in RAM, plus the current note. Use the same drive on later boots to reopen them.

## New in 1.4

- Notes and the shell's `write` and `rm note.txt` commands save automatically when TajData is writable. Existing notes can be opened from the earlier standalone TajData v1 disk and from TajData v2.
- The bootable **TajOS-1.4-VM.vdi** includes a prepared TajData v2 partition for VirtualBox. TajWrite and TajSheets save with Ctrl+S.

## New in 1.3.2

- Settings and clock format save automatically when a writable TajData v2 volume is attached. The Settings status reports when storage is missing or a save fails.
- Fresh, self-contained 16 MiB BIOS VM disk (**TajOS-1.3.2-VM.vdi**) boots with a prepared writable 1 MiB TajData partition. Use it as a normal hard disk in VirtualBox, with no ISO or additional TajData disk.
- The ISO and 1.44 MB floppy remain available. Keep existing TajData disks when upgrading, and back them up first.
- Settings autosaves preserve the last explicitly saved note. Notes and office documents still need their own Save or Ctrl+S.

## New in 1.3.1

- **Settings redesign** provides exactly two themes, Dark and Light, with matching taskbar, menus, controls and app surfaces. Eight original colorful wallpaper designs have live thumbnails. Clock format, text smoothing, startup sound, splash, mouse speed and desktop icon visibility are adjustable. These options now auto-save on TajData v2. Defaults restores the standard appearance.
- Existing 1.3 TajData documents and notes remain readable. Existing theme selections map to Dark and wallpaper slots map to their new equivalents. Back up the disk before upgrading. New preference records use an extended format, so older versions may ignore the updated preferences.

- **TajWeb** has three tabs with 16 history entries each, clickable link text, case-insensitive Find and up to 12 session bookmarks. Use Ctrl+L for the address bar, Ctrl+F for Find, Ctrl+D for bookmarks, and Left or Right for history when outside the address field. Type `?retro computers` to send a search to DuckDuckGo. Tabs reload on selection to save memory. Search results depend on network and site compatibility. Modern scripting still requires the optional host bridge.
- **Game Center** opens from Games in the menu. Pick Snake, Tic-Tac-Toe or Beacon. In Beacon, click a tile or use the arrows and Space to flip it and its neighbors. Switch all lights off to win. R makes a new board and M returns to the game list.
- **Read-only USB** supports a directly attached full-speed UHCI mass storage disk. Use a test VM with PS/2 input. Mounting resets the controller. Run `usbinfo`, `usbmount`, `fatls`, then `fatcat WELCOME.TXT` or `fatimport WELCOME.TXT` with a file on your stick. See [storage setup](https://github.com/andrewshadi/TajOS/blob/v1.3.1/STORAGE.md).
- **Sharper type** uses anti-aliased 12×20 glyphs in smooth 2× modes. Press S in Settings to switch rendering. The two lowest resolutions retain compact 1× text.
- **Startup** adds a sailboat splash and an original four-note PC-speaker chime. Sound requires an enabled speaker or emulator audio backend.

## Harbor desktop

Harbor brings a classic taskbar, navy title bars and a hand-drawn set of 14 app icons to the 1.44 MB boot floppy.

- Open **Menu** and type to find an app. Click a running task to minimize or restore it.
- Click the monitor beside the clock to show the desktop. Click the time to open Clock.
- Higher resolutions smooth diagonal edges by default. Press **S** in Settings to switch between smooth and sharp 2× rendering. The 640×480 and 800×600 modes stay at native 1×.
- Check the top bar for **TajData**, **RAM only** or **Disk error** before saving.

## Features

- 1,474,560-byte bootable floppy image; two-stage BIOS loader and preemptive kernel multitasking.
- Widescreen VBE modes (1920×1080, 1600×900 or 1280×720 when advertised), with legacy 1280×1024/1024×768/800×600/640×480 fallback. Choose a resolution with 0–7 in the four-second boot menu (Enter/0 = automatic). Run `make legacy` for forced 640×480 and 800×600 floppy images; these use native 1× rendering. F11 fills the guest display using native client layouts; Escape or F11 restores the window. Maximize expands the actual app workspace. Paint uses a native logical-pixel viewport, retaining artwork at its original coordinates; Terminal aligns its visible history at the top when space permits. Drag the lower-right corner to resize normal windows. TajWeb reflows paragraphs and preserves clickable links.
- TajWrite, TajSheets, TajFiles, TajWeb, TajFetch, games, utilities, eight wallpapers and two themes.
- Native IPv4, DHCP, DNS, HTTP and TLS 1.2 with BearSSL certificate verification; HTML via Hubbub, basic embedded CSS, baseline JPEG, PNG, GIF, BMP and gzip.
- Clean TajWeb home page with bookmarks. Offline diagnostics remain available at `taj://images` and `taj://demo`.
- External bytecode and limited native x86 applications, C SDK, system calls, initial ring-3 execution and paging.
- TajFS v2: 64 office files, saved notes/settings, checksummed dual-copy commits and interrupted-write recovery; backward-compatible v1 support. FAT12/16/32 reads and restricted FAT32 demo-disk export.
- PC speaker, AC97 audio, limited WAV playback, PCI/USB controller discovery, ping and DNS diagnostics.

## Minimum and recommended requirements

The 16 MiB RAM and 9 MiB VRAM figures are based on user-reported VirtualBox testing of the preceding development build, not certified physical hardware requirements. This final rebuild needs its own guest retest.

| Component | Minimum / compatibility target | Recommended test configuration |
| --- | --- | --- |
| Processor | 32-bit x86 with CPUID; exact oldest CPU unverified | One x86 CPU core; RDRAND for HTTPS |
| RAM | 16 MiB (bootloader requirement; previously VM-tested) | 128 MiB |
| Graphics | VBE linear framebuffer, 1024×768 or 1280×1024 fallback; supported widescreen modes preferred; 9 MiB VRAM previously VM-tested | VBoxVGA, 64 MiB VRAM, 3D off |
| Firmware | Legacy BIOS, bootable floppy or El Torito CD | Legacy BIOS, EFI off |
| Boot storage | 1.44 MB floppy image or bootable ISO; no hard disk required | ISO plus dedicated data disk |
| Persistent storage | All four legacy IDE positions; first BIOS-configured PCI AHCI controller, ports 0–7; 512-byte logical sectors | Separate disposable IDE/SATA virtual disk, or prepared MBR type DA partition |
| Input | PS/2 keyboard and mouse or compatible emulation | PS/2 mouse; F9 keyboard pointer |
| Network (optional) | Supported wired Ethernet (RTL8139 or Intel 82540EM) | Intel PRO/1000 MT Desktop, NAT; hardware clock UTC |
| Audio (optional) | PC speaker or supported AC97 | ICH AC97 |

No native UEFI, NVMe, Wi-Fi, xHCI or full USB device stack. AHCI support is limited to the first compatible controller and 512-byte logical sectors; physical hardware remains unverified. Older CPUs without RDRAND cannot use the current native HTTPS implementation. Do not infer real-PC compatibility from VM tests.

## Try it

For upgrades, extract into a new folder and keep a backup of your existing `TajData.img`.

Download **TajOS-1.4.1.zip** or **TajOS-1.4.1.iso** from Releases. The ZIP contains `TajOS.iso`, `TajOS.img`, source, SDK, a prepared blank TajData v2 disk, and a blank partition test image. QEMU users can run `sh run.sh` in the extracted directory. For an empty hard drive, open **TajFiles → Set Up Disk** and follow the on-screen instructions.

### VirtualBox with persistent storage

For a fresh VM, download **TajOS-1.4.1-VM.vdi** from Releases and select it as an existing virtual hard disk. Use legacy BIOS (EFI off), IDE or compatible SATA/AHCI storage, standard VGA-compatible graphics and a PS/2 mouse. Start the VM from the hard disk and keep it in normal writable mode. Restoring old snapshots also restores the disk to its earlier state.

If you already boot the ISO in VirtualBox and your attached disk is blank, use the [VDI preparation helper](STORAGE.md#prepare-a-blank-disk-in-an-existing-virtualbox-vm) to add persistent storage to that VM.

For an existing VM containing saved data, prefer upgrading its ISO and retaining its existing data disk. See [storage setup](STORAGE.md).

### Input compatibility and crash reporting

Use a PS/2 mouse or firmware USB legacy mouse emulation if the PC provides it. In VirtualBox select PS/2 Mouse instead of USB Tablet. Native USB HID mice/tablets and touchpads using USB or I2C are not supported by this release. Press F9, use arrows and Enter to move/click, and press F9 or Esc to exit. `mouseinfo` displays controller readiness, coordinates, packets and input errors. If a kernel fault appears, send a photograph of the entire fault screen, including vector, error code, EIP and CR2 if displayed, and the PC/VM model.

### USB boot (legacy BIOS)

Build with `make usb` after installing the build dependencies. The resulting
`TajOS-USB.img` is a 16 MiB raw USB-HDD image with an active MBR partition
containing the original 1.44 MB payload. The separate floppy and CD formats
remain available. Flash only the USB image with Etcher, selecting a disposable
USB drive: flashing erases the selected drive. Boot with Legacy BIOS/CSM and
USB-HDD support. Native UEFI and Secure Boot are not supported. The loader
uses BIOS EDD reads. For file access after boot see [UHCI storage](STORAGE.md#read-a-usb-stick).
The partition is a raw OS partition, not a mountable FAT filesystem.
QEMU USB boot passed the full guest smoke test; physical machines are not yet verified. Widescreen and F11 changes are covered by guest framebuffer tests. VirtualBox host fullscreen is separate (Host+F); guest resolution is selected at boot, not dynamically resized.
Previous releases remain available and are not overwritten.

### Persistent documents and spreadsheets

Save in TajWrite or TajSheets with Ctrl+S. Notes auto-save on writable TajData disks, and settings auto-save on TajData v2. Run `storage` in Terminal to see whether a prepared disk is attached. TajData v2 holds 64 files of up to 4060 bytes each. Old v1 disks retain their original 12-file format. See [STORAGE.md](STORAGE.md) for storage setup and FAT volume access.

## Build and test

On Debian-like hosts, install GCC/build-essential, binutils and Python 3. Run `make -j2 all iso` and `make test`. Run `python3 tests/storage_qemu.py TajOS.img --bus ide` and `--bus ahci` for real cold-reboot storage checks. QEMU is needed for guest smoke tests. The source tree includes the C SDK, tests and GitHub Actions workflow. See [BUILD-TESTS.txt](BUILD-TESTS.txt) and [CHANGELOG.md](CHANGELOG.md).

## Status and limitations

User-reported VM tests on the preceding Web Update passed boot, basic apps, low-memory operation, network diagnostics and offline JPEG rendering. See the GitHub Actions results for host and QEMU validation of this release. Physical hardware remains unverified. Native applications, memory isolation, disk reliability and physical drivers need dedicated testing. JavaScript, SVG/WebP/progressive JPEG, full USB and advanced web compatibility remain incomplete. Do not enter sensitive information or use valuable disks. Keep backups and report bugs with exact steps and VM settings.

See [LICENSE](LICENSE), [FONT-LICENSE](FONT-LICENSE) and bundled upstream license notices.

The 1.0 release remains available; older development notes and archived screenshots may retain previous numbering.

