# TajOS 1.3 — Harbor desktop

Harbor brings a classic silver taskbar, navy title bars and a hand-drawn set of 13 app icons to the 1.44 MB boot floppy.

- Open **Menu** and type to find an app. Click a running task to minimize or restore it.
- Click the monitor beside the clock to show the desktop. Click the time to open Clock.
- Higher resolutions smooth diagonal edges by default. Press **S** in Settings to switch between smooth and sharp 2× rendering for this session. The 640×480 and 800×600 modes stay at native 1×.
- Check the top bar for **TajData**, **RAM only** or **Disk error** before saving.

## Downloads

Start with **TajOS-1.3.zip** for the boot images, source, launch scripts and blank data disk. Extract into a fresh folder. **Back up your existing TajData.img and attach it to keep your saves.** The bundled disk is blank.

Use the ISO for a quick BIOS VM boot or the IMG as a 1.44 MB floppy. The USB image targets legacy BIOS. The standalone Data image is optional. See [storage setup](https://github.com/andrewshadi/TajOS/blob/v1.3.0/STORAGE.md).

Use a BIOS x86 VM with VBE graphics and PS/2 input. Physical hardware remains unverified. Native UEFI, USB HID and NVMe are unsupported.

## Preview

Rendered from the desktop code by the host test harness.

![Harbor menu](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.0/screenshots/1.3-menu.png)
![Terminal and Clock](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.0/screenshots/1.3-windows.png)
