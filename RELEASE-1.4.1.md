## Set up persistence inside TajOS

Boot the ISO, floppy image or legacy BIOS USB image. With a spare IDE or compatible AHCI SATA drive attached, open **TajFiles → Set Up Disk**. Choose the empty drive number shown in Terminal and run `storage setup N CONFIRM`. This works with an empty virtual hard drive too.

TajData reserves the first 1 MiB of the selected disk. Setup verifies that the beginning and end of the drive are empty before writing. Files already saved in RAM and the current note are copied when setup succeeds. Press Ctrl+S in TajWrite and TajSheets to save future edits. Notes automatically save.

For a new VirtualBox VM, `TajOS-1.4.1-VM.vdi` includes the boot image and a prepared data partition. Existing TajData disks can be used with the updated ISO. IDE and AHCI setup are tested in QEMU. Physical-PC compatibility has yet to be verified.
