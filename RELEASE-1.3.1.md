# TajOS 1.3.1 Daybreak

The floppy still fits in 1.44 MB. Start with **TajOS-1.3.1.zip** for the images, source, launch scripts and blank data disk. For a quick BIOS VM session use **TajOS-1.3.1.iso**. Back up your existing TajData.img and extract the ZIP into a fresh directory.

## What's new

- **Settings redesign** provides exactly two themes, Dark and Light, with matching taskbar, menus, controls and app surfaces. Eight original colorful wallpaper designs have live thumbnails. Clock format, text smoothing, startup sound, splash, mouse speed and desktop icon visibility are adjustable. Save or Ctrl+S persists these options on TajData. Defaults restores the standard appearance.
- Existing 1.3 TajData documents and notes remain readable. Existing theme selections map to Dark and wallpaper slots map to their new equivalents. Back up the disk before upgrading. New preference records use an extended format, so older versions may ignore the updated preferences.

- **TajWeb** has three tabs with 16 history entries each, clickable link text, case-insensitive Find and up to 12 session bookmarks. Use Ctrl+L for the address bar, Ctrl+F for Find, Ctrl+D for bookmarks, and Left or Right for history when outside the address field. Type `?retro computers` to send a search to DuckDuckGo. Tabs reload on selection to save memory. Search results depend on network and site compatibility. Modern scripting still requires the optional host bridge.
- **Game Center** opens from Games in the menu. Pick Snake, Tic-Tac-Toe or Beacon. In Beacon, click a tile or use the arrows and Space to flip it and its neighbors. Switch all lights off to win. R makes a new board and M returns to the game list.
- **Read-only USB** supports a directly attached full-speed UHCI mass storage disk. Use a test VM with PS/2 input. Mounting resets the controller. Run `usbinfo`, `usbmount`, `fatls`, then `fatcat WELCOME.TXT` or `fatimport WELCOME.TXT` with a file on your stick. See [storage setup](https://github.com/andrewshadi/TajOS/blob/v1.3.1/STORAGE.md).
- **Sharper type** uses anti-aliased 12×20 glyphs in smooth 2× modes. Press S in Settings to switch rendering. The two lowest resolutions retain compact 1× text.
- **Startup** adds a sailboat splash and an original four-note PC-speaker chime. Sound requires an enabled speaker or emulator audio backend.

## Compatibility

Legacy BIOS x86 and VBE graphics. Physical hardware and audible playback remain unverified. No native UEFI, xHCI, USB HID, USB writes, hubs, hot swapping or NVMe. The USB boot image is separate from the new USB file reader.

## Preview

Rendered by the host GUI test harness.

![Dark Settings](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.1/screenshots/1.3.1-131-dark.png)
![Light Settings](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.1/screenshots/1.3.1-131-light.png)
![Wallpaper collection](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.1/screenshots/1.3.1-wallpapers.png)

![TajOS day-web](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.1/screenshots/1.3.1-day-web.png)
![TajOS day-games](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.1/screenshots/1.3.1-day-games.png)
![TajOS day-beacon](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.1/screenshots/1.3.1-day-beacon.png)
![TajOS daybreak](https://raw.githubusercontent.com/andrewshadi/TajOS/v1.3.1/screenshots/1.3.1-daybreak.png)
