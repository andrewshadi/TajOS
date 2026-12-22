# TajOS 1.4.1 persistent storage

TajOS boots independently from the 1.44 MB image or ISO. A separate 1 MiB prepared TajData disk provides real persistence; without it, saves are RAM-only. The OS does not install itself to or format arbitrary drives.

## Set up a spare drive inside TajOS

1. On a BIOS-era PC, boot TajOS from CD, floppy or a BIOS-bootable USB drive. For a VM, boot the ISO with an empty writable virtual hard disk attached. TajData can use a detected IDE disk or a compatible BIOS-configured AHCI SATA disk with 512-byte logical sectors.
2. Open **TajFiles → Set Up Disk** or run `storage setup` in Terminal. Identify the spare drive by port and size. Enter `storage setup N CONFIRM`, using the number shown for that drive.
3. Run `storage` to check that TajData is active. Notes auto-save. In TajWrite or TajSheets, press Ctrl+S. Keep the same disk attached when you reboot.

Setup checks the first and last accessible MiB of the selected drive for existing data and reserves the first MiB for TajData. Use a spare drive. A disk with a partition table or other data in either checked region is refused. The installer writes a TajData marker and leaves the rest of the drive outside that region untouched. Any existing RAM saves and the current note are copied to the prepared disk when setup succeeds.

For a disk already used by another OS, the separate MBR partition option below requires a reserved, empty type-DA partition. Physical-PC testing remains unverified. NVMe and UEFI-only boot are outside the supported hardware scope.

## Fresh VirtualBox VM (recommended)

Download the official `TajOS-1.4.1-VM.vdi` release asset, select it as the VM's existing normal writable hard disk, use BIOS rather than EFI, and boot from the hard disk without an ISO. Its 1 MiB TajData v2 partition is prepared already. Do not attach another marked TajData disk. Use PS/2 input and IDE or compatible SATA/AHCI storage. Try a theme or wallpaper change, shut down, then boot again. Settings should report restored preferences. VirtualBox snapshots or immutable disks can discard changes.

If you already have a TajData disk with valuable files, keep it backed up and use the updated ISO with that disk instead.

## Prepare a blank disk in an existing VirtualBox VM

If a VM boots the TajOS ISO and `storage` reports RAM only, a blank VDI attached to the VM can become its TajData disk. Power off the VM. On Linux with Python 3 and `qemu-utils`, run the updated helper against the attached VDI:

```sh
python3 make_data_disk.py --prepare-vdi "$HOME/VirtualBox VMs/TajOS 1.4/TajOS 1.4.vdi"
```

The helper checks that the VDI is empty, keeps its VirtualBox disk ID, and saves the original file with a `.before-tajdata` suffix. It refuses disks with allocated data. Start the same VM and run `storage` again to verify TajData v2 is active.

## Safe VM setup

1. Download the release ZIP, extract it, and use the included blank `TajData.img` (or download `TajOS-1.4.1-Data.img` separately).
2. For QEMU run `sh run.sh` from the extracted directory. For VirtualBox, shut down the VM, detach valuable disks without deleting them, and convert the raw disk: `VBoxManage convertfromraw TajData.img TajData-test.vdi --format VDI`. Attach the VDI to a disposable VM as an IDE or SATA/AHCI hard disk. Use legacy BIOS and PS/2 input; boot the TajOS ISO or floppy separately.
3. Open Terminal (F1); enter `disks` and `storage`. A prepared disk should report format v2 and 64 slots.
4. In TajWrite or TajSheets, press Ctrl+S. In TajFiles use the arrows or Up/Down buttons to scroll and open, rename or delete files. Delete requires a second click. The maximum is 4060 bytes per file; TajWrite's editing limit is 4000 characters.
5. Notes automatically save on writable TajData disks. Settings and clock-format changes automatically save on TajData v2. In Terminal, `settings status` reports the settings save state, and `write TEXT` and `rm note.txt` update the shared note on disk.
6. Shut down and restart with the same persistent disk attached. Reopen your files and check your settings.

Never select a valuable physical drive when testing. Do not enable QEMU snapshot mode for TajData if you want changes to persist. Back up the image while the VM is off.

## Format, recovery and old data

TajFS v2 uses a 1 MiB marked disk or dedicated type-DA MBR partition. Each of 64 office records and one settings record has two independent copies. The unused copy is written first and a checksummed generation/commit sector is written last. On restart the newest valid copy is selected, including committed deletions. An interrupted write can leave the prior version available. On I/O failure further writes are refused until reboot. This does not guarantee recovery from simultaneous damage to both copies, hardware failure, or storage hardware that ignores flushes.

Legacy TajFS v1 disks retain 12 slots and their original non-atomic save format. They are not silently converted or overwritten. Use `python3 export_files.py TajData.img TajExport` to export documents from either dedicated disk format to your host; the output directory must be new. Create a fresh v2 image with `python3 make_data_disk.py NewData.img` and preserve the old disk separately.

## Optional MBR partition test

The release ZIP includes `TajPartition.img`, a synthetic 4 MiB disk with a blank 1 MiB type-DA partition at LBA 2048. You can create another using `python3 make_data_disk.py --partition NewPartition.img`. Attach it instead of the marked TajData image. Enter `storage init CONFIRM` to initialize the blank partition. This command requires one eligible partition and no saved RAM office files. It checks the partition table and writes only within the reserved partition.

## Driver scope and FAT volumes

- All four legacy IDE positions and the first compatible BIOS-configured AHCI SATA controller, ports 0–7, with 512-byte logical sectors, up to the first 128 GiB. Multiple marked TajData disks cause RAM-only mode rather than silently choosing one for writing. Hotplug is not supported.
- `disks` shows recognized devices. `fatmount` detects a FAT volume; `fatmount N` selects a specific disk number. `fatls`, `fatcat` and `fatimport` work on supported FAT12/16/32 volumes using short filenames; root and subdirectory reads are bounded. Writes via `fatexport`, `fatcopy`, `fatrename` are only allowed on the exact marked FAT32 demo volume made by `python3 make_fat_disk.py TajImport.img`; never on arbitrary FAT drives.
- NVMe, 4Kn, GPT data partitions, modern USB HID, I2C touchpads, UEFI and Secure Boot are not supported. No physical-PC certification; use disposable drives and VMs.

## Read a USB stick

Use a directly attached full-speed UHCI bulk-only SCSI disk with 512-byte sectors. Stick to a test VM and PS/2 input. Mounting resets the UHCI controller and can interrupt other USB devices on that controller. Leave the stick connected throughout the session.

In Terminal run `usbinfo`, then `usbmount`. Run `fatls` to list files, `fatcat WELCOME.TXT` to read a text file, or `fatimport WELCOME.TXT` to open up to 4,000 bytes of ASCII text in TajWrite. Save imported text separately on TajData. The USB driver has no disk write commands.

The FAT reader accepts FAT12/16/32 short filenames. The QEMU test covers a FAT32 USB stick. Hubs, hot swapping, high-speed-only devices, OHCI, EHCI and xHCI are unsupported.

The new Settings options use the same checksummed dual-copy TajData slot with a longer preference record. Legacy 132-byte preferences are imported, preserving notes, clock and wallpaper slot. Old themes map to Dark. Keep a backup for downgrades.
