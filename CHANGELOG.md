# TajOS 1.4.1

- Prepare a spare IDE or compatible AHCI hard disk inside TajOS from TajFiles or Terminal.
- Copy saved RAM files and the active note to the new TajData volume.

# TajOS 1.4

- Notes auto-save on writable TajData disks, including edits and deletion from Terminal.
- Existing notes on TajData v2 and standalone v1 disks remain readable.
- The bootable VirtualBox disk includes a prepared TajData v2 partition.

# TajOS 1.3.2 - Persistent Settings

- Save settings automatically on writable TajData v2, including themes, wallpapers, clock format and system options.
- Clarify unavailable storage and save-failure messages; leave unsaved Notes edits untouched.
- Provide a bootable VDI with an integrated TajData partition for fresh VirtualBox VMs.
- Wait for ATA data readiness and cache-flush completion with a longer bounded timeout.
- Require a cold-boot VDI persistence regression before release; retain the 1.44 MB floppy and separate ISO/data-disk path.

# TajOS 1.3.1 Daybreak

- **Settings redesign** provides exactly two themes, Dark and Light, with matching taskbar, menus, controls and app surfaces. Eight original colorful wallpaper designs have live thumbnails. Clock format, text smoothing, startup sound, splash, mouse speed and desktop icon visibility are adjustable. Save or Ctrl+S persists these options on TajData. Defaults restores the standard appearance.
- Existing 1.3 TajData documents and notes remain readable. Existing theme selections map to Dark and wallpaper slots map to their new equivalents. Back up the disk before upgrading. New preference records use an extended format, so older versions may ignore the updated preferences.



- **TajWeb** has three tabs with 16 history entries each, clickable link text, case-insensitive Find and up to 12 session bookmarks. Use Ctrl+L for the address bar, Ctrl+F for Find, Ctrl+D for bookmarks, and Left or Right for history when outside the address field. Type `?retro computers` to send a search to DuckDuckGo. Tabs reload on selection to save memory. Search results depend on network and site compatibility. Modern scripting still requires the optional host bridge.
- **Game Center** opens from Games in the menu. Pick Snake, Tic-Tac-Toe or Beacon. In Beacon, click a tile or use the arrows and Space to flip it and its neighbors. Switch all lights off to win. R makes a new board and M returns to the game list.
- **Read-only USB** supports a directly attached full-speed UHCI mass storage disk. Use a test VM with PS/2 input. Mounting resets the controller. Run `usbinfo`, `usbmount`, `fatls`, then `fatcat WELCOME.TXT` or `fatimport WELCOME.TXT` with a file on your stick. See [storage setup](https://github.com/andrewshadi/TajOS/blob/v1.3.1/STORAGE.md).
- **Sharper type** uses anti-aliased 12×20 glyphs in smooth 2× modes. Press S in Settings to switch rendering. The two lowest resolutions retain compact 1× text.
- **Startup** adds a sailboat splash and an original four-note PC-speaker chime. Sound requires an enabled speaker or emulator audio backend.

# TajOS 1.3 — Harbor desktop

Harbor brings a classic silver taskbar, navy title bars and a hand-drawn set of 13 app icons to the 1.44 MB boot floppy.

- Open **Menu** and type to find an app. Click a running task to minimize or restore it.
- Click the monitor beside the clock to show the desktop. Click the time to open Clock.
- Higher resolutions smooth diagonal edges by default. Press **S** in Settings to switch between smooth and sharp 2× rendering for this session. The 640×480 and 800×600 modes stay at native 1×.
- Check the top bar for **TajData**, **RAM only** or **Disk error** before saving.

# TajOS 1.2 — Persistent storage and hardware compatibility

- 64-file TajFS v2 on a dedicated 1 MiB disk; checksummed dual-copy commits and deletion records recover from interrupted sector writes. Legacy 12-file volumes remain readable and writable without migration.
- Save Notes, theme, wallpaper and clock format from Ctrl+S, toolbar Save or `settings save`.
- Scrollable TajFiles list with keyboard and buttons.
- All four legacy IDE drive positions and a limited native PCI AHCI SATA DMA driver (first BIOS-configured controller, ports 0–7).
- FAT12, FAT16 and FAT32 read support, including packed FAT12 entries crossing sector boundaries and nested directories; FAT writes remain restricted to the marked FAT32 demo disk.
- Disk enumeration and explicit FAT mount selection. No automatic formatting and no writes to unmarked system drives.
- Cold reboot guest tests for secondary IDE and SATA/AHCI; simulated power-interruption regression at each sector of a v2 save.
- Boot image remains 1,474,560 bytes. Native UEFI, NVMe, USB mass storage/HID and broad physical PC validation remain future work.

# TajOS 1.1.1 — Input compatibility hotfix

- Bounded PS/2 initialization, ACK retry, bad controller/input status handling.
- F9 keyboard pointer and mouseinfo diagnostics.
- Validate VBE framebuffer geometry and prefer valid VBE 3 linear pitch/color fields.
- On-screen kernel exception diagnostics with EIP and error code.
- Real QEMU mouse motion checks; native USB HID and the reported physical kernel fault remain unverified.

# TajOS 1.1 — Display and USB Update

- BIOS USB-HDD boot image alongside the original 1.44 MB floppy and ISO.
- Boot-time display selection: seven resolutions from 640×480 to 1920×1080, subject to VBE support.
- Native Paint canvas viewport, continuous strokes and top-aligned terminal history.
- F11 fullscreen, Escape restore, and guest framebuffer tests.
- Physical hardware support remains experimental; native UEFI and USB device drivers are not included.

## 1.3 — release preparation

- Responsive native client layouts, drag-to-resize normal windows, F11 fullscreen, and browser text reflow; Escape restores.
- Clean TajWeb home and connection labels.
- Explicit dedicated MBR partition storage on primary ATA, with marker checks and empty-region initialization.
- User-reported 16 MiB RAM / 9 MiB VRAM tests on previous Web Update; final build host tests pass, guest retest pending.

## 1.3 — TajWeb image update

- Native baseline JPEG via TJpgDec R0.03; direct image preview; up to 12 images and image redirects; longer image URLs; larger PNG/GIF/BMP input; basic lazy data-src handling.
- Duktape source and a host-only prototype included; no guest JavaScript yet.

## 1.3 integrated upgrade

- Native GIF/BMP, improved URL resolution, HTTPS default.
- Read-only native application input and SDK example; integer-only native mode.
- Restricted FAT32 text copy; expanded PCM WAV formats and duration.
- Host regression tests pass; guest execution remains unverified.

## 1.3 consolidated build

- Native C SDK, bounded text/canvas/timer syscalls; external demos.
- Experimental Intel AC97 PCM output and bounded WAV playback.
- PCI/USB controller discovery, DNS and ICMP diagnostics.
- FAT32 text display and marked-volume root rename.
- Larger web render/link buffers.
- Host tests passed; VM boot/hardware paths still unverified.

## 1.3 Expanded (development build)

- Two-stage BIOS loader, high-memory kernel, checksum and 2,875-sector kernel budget.
- Relocated paging and BSS; minimum 16 MiB BIOS-reported RAM.
- Bounded embedded CSS, 256 KiB Hubbub input, 4 MiB parser arena.
- Host tests pass; actual VM boot pending. See EXPANDED.md.

# TajOS 1.0 — Advanced Systems Preview

- Native TNA1 x86 applications, CPL3, bounded segments, paging, limited syscall ABI and watchdog; VM testing pending.
- FAT32 directory traversal and guarded new-file export to marked demo disk.
- Native gzip decoding and explicit plain HTTP framing.
- Extended sanitizer and QEMU smoke coverage; QEMU not available locally.

# TajOS 1.0 — Systems Preview

- Read-only FAT32 on primary IDE slave; ASCII text import to TajWrite.
- External TJB1 bytecode interpreter with bounded execution.
- CPU exception diagnostics and timer-driven PC-speaker tone.
- Larger Hubbub tokenizer input limit; retained native TLS and existing apps.
- Sanitized host tests and ISO validation pass; VM and physical hardware validation pending.

# TajOS 1.2 — Native Web Edition

- Eight selectable wallpapers (seven new), independent of six themes.
- Native TLS 1.2 via BearSSL, 45 trust roots, 2 MiB HTTP response buffer, upstream Hubbub tokenizer.
- Default launchers require no external web helper. JavaScript and full NetSurf rendering remain unsupported.
- Host regression tests and ISO structure verified; final VM boot and physical hardware remain unverified.

## TLS Lab — larger responses

- Increase HTTP(S) download buffer to 2 MiB.
- Expand selected public trust roots to 45.
- Improve TLS failure diagnostics and read timeout.
- Keep boot image at 1.44 MB.

## 1.1 native graphics preview

- Native PNG decoder and HTTP image fetching; limited inline CSS colors and horizontal rules.
- HTTP redirects (HTTPS destination reported as unsupported), chunked body decoding and longer receive timeout.
- Offline `taj://demo` renderer self-test. No host helper in the standard launcher.
- Host-side tests pass; live image transfer and physical boot unverified.

# Changelog

## 1.1 — Standalone networking preview

- Native DHCPv4 lease configuration and subnet-aware IPv4/DNS routing, removing hard-coded guest NAT addresses for native HTTP.
- Native HTML heading/list/link layout and clear HTTPS unsupported message.
- Default launchers no longer start Chromium or Python helpers; previous host-assisted mode is opt-in.
- Host packet/parser/routing and GUI regression tests added; live network and real-hardware tests pending.

## 1.1 — Office Edition

- Minimal centered `TajOS` wallpaper wordmark.
- Decode both Windows/Super PS/2 keys for the launcher, ignore repeats and releases, disable F9, retain Alt+Space and APPS as fallbacks.

- Added native TajWrite, TajSheets and TajFiles.
- Added marked optional TajData IDE storage, host export and regression tests.
- Expanded bootloader kernel capacity across 64 KiB boundaries; floppy image unchanged.
- Retained graphical browser and other existing applications.

### Browser and system improvements
- Added optional host Chromium visual HTTPS mode with real HTML/CSS and images, screenshot compression, scrolling and clickable link hit-testing.
- Retained text-only mode and native HTTP; no JavaScript, video, forms or logins.
- Increased response buffer and added bounds-checked 216-color decoder.
- Updated internal version to 1.1 and retained shutdown and TajFetch.
- Local rendering and host regression tests pass. Full VM graphical transfer and live sites unverified.

### Power and system information
- Added desktop Power button and shutdown confirmation, plus shutdown/poweroff commands.
- Renamed the native hardware command to `tajfetch`.
- Added optional host-assisted HTTPS text browsing with a loopback Python gateway; native HTTP remains available.
- Host tests pass; VM boot, power-off and live internet remain unverified.

## 1.0 — Initial public release candidate

- Custom 32-bit x86 BIOS bootloader and freestanding C/assembly kernel.
- Graphical 1280×1024 desktop with fallback, six themes, dirty-region rendering and window controls.
- Three preemptive kernel threads, searchable launcher and ten built-in applications including Snake and Tic-Tac-Toe.
- Hardware RTC clock, native tajfetch hardware report, command history and diagnostics.
- TajWeb experimental plain HTTP browser with RTL8139 and Intel 82540EM drivers.
- Bootable floppy image and El Torito ISO, QEMU launch scripts and VirtualBox setup documentation.
- Automated host tests and QEMU CI configuration. VM integration testing remains pending.

## Native TLS lab
- Experimental native BearSSL TLS 1.2 with limited public CA roots, UTC RTC and RDRAND requirements.
- Retains Hubbub and limited native graphics. No full NetSurf port.

