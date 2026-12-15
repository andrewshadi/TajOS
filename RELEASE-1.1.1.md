# TajOS 1.1.1 — Input compatibility hotfix

This update hardens PS/2 mouse initialization, adds F9 keyboard pointer controls and mouse diagnostics, validates framebuffer parameters, and improves kernel fault reports. It retains BIOS USB-HDD boot, the 1.44 MB floppy, widescreen and older display modes.

**Mouse:** PS/2 or firmware USB legacy mouse emulation is required. Native USB HID/tablet and I2C touchpads are not supported. In VirtualBox select PS/2 Mouse. F9 enables arrow-key motion and Enter clicks; F9/Esc exits. Use `mouseinfo` to report input status.

**Crash:** The intermittent physical kernel fault has not been reproduced; send the on-screen vector, error code, EIP and CR2 if shown, along with the PC model. Framebuffer validation reduces one compatibility risk but does not establish the cause.

Use the ISO in a VM, the 1.44 MB IMG as a floppy, and the USB IMG for legacy BIOS flash boot. Flashing erases the selected drive. Physical hardware remains experimental; keep backups. Publication requires all CI tests to pass.
