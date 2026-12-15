# Latest integrated 1.3 upgrade

See [UPGRADE.md](UPGRADE.md) for the current capabilities, limits and testing status. Earlier sections describe previous development stages.

# TajOS 1.0 — consolidated development build

**Read [MAX.md](MAX.md) first for current capabilities, setup and verification status.** The notes below document earlier development stages.

> **Expanded build:** See [EXPANDED.md](EXPANDED.md) for the new two-stage loader, 16 MiB memory map, embedded CSS and verification status.

> **TLS / NetSurf laboratory:** This build links BearSSL 0.6 for experimental native TLS 1.2 and retains the upstream Hubbub HTML tokenizer. It is not a full NetSurf browser. See [TLS-LAB.md](TLS-LAB.md) for requirements and test limits.

# TajOS 1.0 — Advanced Systems Preview

**Read [ADVANCED.md](ADVANCED.md) first:** native x86 applications, ring-3 paging, FAT32 directory traversal and restricted export, and gzip networking. Host-tested; CPU and disk hardware paths await VM validation.

TajOS is a small educational x86 operating system, built from scratch in freestanding C and GNU assembly. It boots a custom kernel via legacy BIOS; it is not a Linux distribution or a desktop simulation.

![TajOS games](screenshots/games.png)

*Screenshots are rendered by the real desktop code in a host-side test harness. They use deterministic CPU, RAM and clock fixtures; they are not captures from a booted VM.*

## Quick start — no long commands

Download the release's `TajOS-1.0-Complete.zip`, extract it, and open a terminal in that folder. With QEMU installed:

```sh
sh run.sh
```

On Windows with QEMU installed and on PATH, double-click `run-windows.bat` for the VM. The standard launchers do not start a browser helper or require Python/Chromium when the supplied data disk is present. On Linux, the executable `run.sh` can also be launched from file managers that permit executing shell scripts. These launchers open the virtual floppy in snapshot mode and attach a dedicated regular-file IDE image named TajData.img if available; they do not access physical disk devices. No installation of TajOS is necessary.

Install QEMU once (use your distro's package manager):

| Host | Example installation |
|---|---|
| Debian / Ubuntu / Mint | `sudo apt install qemu-system-x86` |
| Fedora | `sudo dnf install qemu-system-x86` |
| Arch / Manjaro | `sudo pacman -S qemu-desktop` |
| openSUSE | `sudo zypper install qemu-x86` |

Package names can vary between distribution versions. See [QEMU downloads](https://www.qemu.org/download/) if a package is unavailable. On Windows, use a QEMU Windows build and add its bin folder to PATH. ARM hosts need an x86 system emulator; this guest cannot run natively on ARM.

## VirtualBox (no terminal commands)

1. Download `TajOS.iso`. Create a new VM named TajOS. Choose type **Other**, version **Other/Unknown (32-bit)**, and attach the ISO. Skip unattended installation. No virtual hard disk is needed for RAM-only operation. The office disk is enabled automatically by the QEMU launcher; VirtualBox storage has not been tested.
2. Allocate 64–128 MB RAM and one virtual CPU. Disable EFI and enable optical boot.
3. Select **VBoxVGA**, 32 MB or more video memory, and disable 3D acceleration. Choose **PS/2 Mouse** as the pointing device.
4. Under Network, use NAT and **Intel PRO/1000 MT Desktop (82540EM)**. The new driver is experimental. If networking fails, the offline desktop should still be usable; try QEMU for networking.
5. Start the VM. The bootloader tries 1280×1024 and falls back to 1024×768. VirtualBox Guest Additions, dynamic resolution, mouse integration and UEFI are not supported. Release the captured pointer with VirtualBox's Host key (typically Right Ctrl).

VirtualBox hardware settings reference: [Oracle VirtualBox manual](https://docs.oracle.com/en/virtualization/virtualbox/7.2/user/working-with-vms.html).

**Compatibility status:** the 1.3 freestanding kernel build, ISO structure, sanitized host regression tests and FAT32 fixture tests pass. New ATA I/O, exception delivery, audible PC-speaker output, VM boot and live HTTPS are not independently retested here (QEMU unavailable). The 1.2 browser was reported working by the project director. New VM integration checks are included for CI.

## New in 1.3

- Read-only FAT32 on a primary IDE slave (512-byte sectors; unpartitioned volume or primary MBR FAT32 partition; root 8.3 names; bounded scans). No USB, GPT, subdirectory navigation, long filenames or FAT writes yet.
- Import ASCII text up to 4,000 bytes into TajWrite and save it separately on the original TajData disk. Existing TajData format is unchanged.
- TJB1 external bytecode programs, loaded from the FAT32 disk and interpreted with bounded stack, output and instruction count. No arbitrary native x86 execution, filesystem writes or hardware access. This is not hardware process isolation.
- CPU exception gates for vectors 0–31; fatal error screen and serial vector/error/EIP logging after IDT installation. Not recovery from stack corruption or nested fatal faults.
- PC-speaker tone via PIT channel 2; no PCM, sound card, music or USB audio driver.
- Larger Hubbub input limit (256 KiB; tested with 214 KiB input); parser arena increased to 4 MiB. Basic embedded CSS selectors supported. Native TLS implementation retained. Full CSS/JavaScript remain unsupported.

See [SYSTEMS.md](SYSTEMS.md) for setup, commands, bytecode ABI, test status and limitations. The boot image remains 1,474,560 bytes. The separate optional FAT32 disk is not part of the floppy image.

## Features

- 1280×1024 VBE desktop (640×512 logical canvas, 2× scaling), with 1024×768 fallback. The existing dirty-span renderer remains in use.
- Minimize, maximize, restore and close buttons on all windows. F11 toggles fullscreen, retaining the title bar so you can exit; taskbar is hidden while fullscreen is focused. Maximized browser has a larger viewport. Other applications keep their fixed-size widgets.
- Snake with score, session high score, collision detection, restart, keyboard control and pause. The game pauses advancement when not focused. Two-player Tic-Tac-Toe with mouse and keyboard, win/draw detection and reset.
- TajWeb: native DHCPv4 configuration, routed DNS and HTTP, basic HTML headings, text, lists, extracted clickable links, limited inline CSS colors, and native PNG images. No host process required for native HTTP. Native TLS 1.2 is experimental, using BearSSL and a limited root store. Full CSS, JavaScript and IPv6 are not implemented. Optional legacy host-assisted HTTPS is separate. Networking is experimental; physical hardware remains untested.
- Native tajfetch: CPUID vendor, CPU brand string where available, reported logical CPU count, CPU features, hypervisor identifier when exposed, actual framebuffer dimensions, BIOS memory estimate (E801 or legacy 0x88), theme, uptime, and kernel thread count. These describe the guest-visible hardware, not necessarily the physical host.
- Eight selectable procedural wallpapers, six themes, three preemptive kernel threads, RTC and launcher. Thirteen applications in total.
- BIOS-bootable El Torito ISO, portable Linux and Windows QEMU launch scripts, tests and CI.

![Native graphics renderer test with a synthetic HTML page](screenshots/native-graphics.png)

## Wallpapers

Open Settings and choose Horizon, Minimal, Mountains, Orbit, Grid, Waves, Sunset or Stars. Press W inside Settings to cycle them. The theme and wallpaper are independent; the wallpaper uses the selected theme colors. The terminal also accepts `wallpaper list` and `wallpaper Stars`. Wallpaper selection is RAM-only.

![Wallpaper options](screenshots/wallpapers.png)

## Power

Click **Power** in the desktop top bar (or Shutdown in Settings) and confirm. The kernel attempts QEMU/VirtualBox/Bochs power-off ports, and falls back to a halted safe-to-close screen if unsupported. RAM-only state is lost.

## Controls

| Shortcut | Action |
|---|---|
| F1–F8 | Terminal, Notes, Calculator, Settings, Browser, Clock, Tasks, Paint |
| Windows (Super) / Alt+Space | Searchable launcher, including Snake and TicTacToe |
| F10 | Minimize all windows |
| F11 | Fullscreen / restore |
| Alt+Tab | Switch among opened applications |
| Esc | Dismiss launcher or minimize active app |
| Up / Down | Command history or browser scrolling |
| PgUp / PgDn | Terminal scrollback |
| Ctrl+L | Clear terminal |
| Snake | Space to play/pause, arrows or WASD to steer, R to restart |
| TicTacToe | Click squares or press 1–9; R restarts |

The top-right window controls are minimize, maximize/restore, and close. Drag an ordinary window by its title bar. Click a taskbar app to restore it. Closing a window hides it and preserves its session data until reboot; it is not process termination.

## Native browser and networking (experimental)

Boot the IMG or ISO and press F5. Connect a supported wired Ethernet adapter (RTL8139 or Intel 82540EM) to a network with DHCP. In VirtualBox choose NAT and Intel PRO/1000 MT Desktop. No host-side server is required. TajWeb obtains IPv4, subnet mask, router and DNS by DHCP on the first HTTP request; lease refresh is attempted on later requests when necessary. The terminal command `netinfo` reports current values. There is no Wi-Fi or USB Ethernet driver.

Try `http://neverssl.com/` or `http://info.cern.ch/`. The browser draws basic HTML headings, text, lists, horizontal rules, limited inline CSS foreground/background colors and up to three HTTP/HTTPS PNG images (8-bit, non-interlaced, at most 512x512 source pixels; downscaled for display). Links are collected at the bottom. It follows up to five redirects, handles chunked bodies, and refuses HTTPS-to-HTTP redirect downgrades. It does **not** implement full CSS, JPEG/GIF/SVG, JavaScript, TLS 1.3, forms or modern website compatibility. Enter `taj://demo` for an offline native renderer self-test; this is not a live website. Do not use for credentials or sensitive data. HTTPS is experimental, requires CPU RDRAND and a correct UTC RTC, and may fail on many websites. DHCP and the native renderer are covered by host-side regression tests; live DHCP, TCP and bare-metal interoperability remain unverified. Use NAT for VM tests, not bridged networking.

### Optional legacy host-assisted browsing

The previous Chromium/Python browser is kept separately for users who want it; it is not standalone. On Linux, install its dependencies with `sh setup-visual.sh` (requires Chromium and Python venv), then launch `sh run-host-web.sh` and enter `taj://host` in TajWeb to enable the legacy mode. This only targets QEMU NAT with its default host address. Enter `taj://native` to restore standalone mode. No helper runs in the standard launchers. Host mode renders read-only snapshots; no private data, logins, video or scripts. No OpenAI API is used.

### Physical boot

The raw image is exactly 1,474,560 bytes. Write it as an image to a spare 1.44 MB floppy using a trusted disk imaging utility (do not copy it as an ordinary file or overwrite a hard drive). Boot a legacy BIOS PC with a compatible VBE graphics adapter, PS/2 input, and sufficient RAM. A supported wired PCI Ethernet controller and DHCP network are required to try native HTTP. Actual vintage-PC boot, network and disk compatibility are not verified. Office files are RAM-only without a marked TajData disk; never attach valuable physical disks for experiments.

## Terminal

`help`, `tajfetch`, `sysinfo`, `date`, `uptime`, `uname`, `ps`, `perf`, `netinfo`, `apps`, `open snake`, `open tictactoe`, `open browser`, `theme Ocean`, `history`, `calc 12 * 5`, `write Hello`, `read`, `cat note.txt`, `wc note.txt`, `ls`, `rm`, `worker start`, `worker stop`, `desktop`, `shutdown`, `poweroff`, `reboot`, `halt`. Notes, drawings, high scores, wallpaper and theme state are RAM-only. TajWrite and TajSheets use the separate optional TajData filesystem described below.

![TajFetch and RTC clock](screenshots/release.png)

## Build and test

Requires GNU gcc, assembler, linker, objcopy, make and Python 3. On Debian/Ubuntu: `sudo apt install build-essential binutils python3`. No 32-bit libc needed. On other distros use their equivalent GCC/binutils/make/Python packages. Build on an x86/x86-64 host with a GCC that supports `-m32`.

```sh
make -j2
make iso
make test
make run
```

- `make` builds the raw 1.44 MB image.
- `make iso` creates an ISO9660 optical image with an El Torito floppy-emulation boot catalog.
- `make test` compiles and runs host-side ASan/UBSan tests (renderer, clock, shell, games, both GUI resolutions, window state, HTML links, scheduler logic). It produces renderer previews as PPM files.
- `make smoke` boots the actual guest in QEMU and exercises keyboard, clock, scheduler and shell; `make smoke-http` also exercises the RTL8139 network path. These need QEMU installed.
- `python3 tests/smoke_qemu.py TajOS.iso --iso` checks actual ISO boot in QEMU.
- `python3 tests/smoke_qemu.py TajOS.img --http --nic e1000` exercises the new Intel driver.

GitHub Actions runs the build, host tests and QEMU checks. It cannot substitute for actual VirtualBox testing. No VM has been booted in the release build environment. Do not promote this candidate to a stable release until emulator tests pass. The VM's actual FPS and network interoperability are not benchmarked.

## Limitations and architecture

Legacy BIOS only; no UEFI, secure boot, general-purpose filesystem, sound, USB, SMP, process isolation, modern browser engine or real-hardware support guarantees. Preemptive scheduling is between three kernel threads in a single address space; desktop applications share the UI thread. Do not use for sensitive data or as a daily-driver OS. Never flash the image to a host system drive.

The two-stage bootloader loads up to 2,875 kernel sectors at physical 0x100000, via a BIOS bounce buffer. It switches to protected mode and enters the C kernel. The scheduler uses PIT IRQ0 and the shared address space. The renderer works on an indexed software canvas and writes changed spans to the VBE framebuffer. The OS uses PS/2 input, CMOS RTC, CPUID and PCI network hardware. The Intel driver uses polled DMA descriptor rings. The ISO uses floppy emulation rather than a separate hard-drive bootloader.

## License

MIT license template; review the copyright holder and third-party font attribution before publishing. The original copyright notice is retained. See LICENSE, FONT-LICENSE and vendor/bearssl/LICENSE.txt; the Hubbub and LibParserUtils licenses are in vendor/. Native `tajfetch` (TajFetch) is an original system information command, inspired by but not a port of Fastfetch.

## Office Edition

Three new native apps (Windows (Super) launcher or desktop icons):

- **TajWrite**: plain-text document editor, up to 4,000 ASCII characters, multiline wrapping, left/right cursor movement, Backspace, New, Save, Discard and Files. Ctrl+S saves.
- **TajSheets**: 6 columns × 10 rows, 15 characters per cell. Select cells by mouse or arrows, type to replace a cell, Enter or Tab moves selection. Formulas support single integer operations (`=A1+B1`, `=10*2`, `=A1/2`) and `=SUM(A1:B3)`. Literals are limited to ±10,000, results to ±1,000,000; division truncates to integers. Invalid formulas, cycles, division by zero and excessive recursion report `#ERR`. Ctrl+S saves. No Excel/Word binary formats, formatting, or full formula engine.
- **TajFiles**: a flat file list with selection, open, rename and confirmed delete, and shortcuts to create documents and sheets. No directories or general host filesystem access. `files` and `storage` in TajShell report saved files and storage mode.

The run package includes a separate blank 1 MiB **TajData.img**. `sh run.sh` attaches it as an IDE disk and can create it if absent and Python is installed. Keep it safe: it stores up to 12 files of at most 4,060 bytes each, with record checksums. Without a marked disk the apps work in RAM only and data disappears at reboot. Do not attach real disks. The data disk is not a standard filesystem, and writes are not crash-atomic; back up the image with the VM closed. The boot image remains 1,474,560 bytes (1.44 MB floppy). To export your documents and sheets to files that can be opened in other desktop programs, close the VM and run `python3 export_files.py`; the new TajExport folder contains .txt and .tsv files. TSV files retain formula text and should be opened as text when untrusted. The script refuses to overwrite an existing output directory.

Host regression tests exercise editing, arithmetic/SUM, cyclic and invalid formulas, rename/delete, RAM fallback, checksum validation, marker protection, and simulated disk reinitialization. QEMU/VirtualBox boot and real ATA persistence for this build are unverified locally. The CI smoke test exercises the IDE disk in QEMU.

### Launcher key capture
Press the left or right Windows (Super) key inside the VM to toggle the application finder. If the host desktop intercepts the key, focus and grab the VM keyboard, or use Alt+Space or the APPS button. F9 is no longer a launcher shortcut.
