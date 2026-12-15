# TajOS 1.0 persistent storage

TajWrite and TajSheets save to the custom TajFS file store. A supported physical ATA drive is accessed directly by the guest kernel, not through a host helper. The boot ISO remains read-only and does not install the OS. Without prepared storage, the editors save in RAM only and files are lost on reboot.

## Safe VirtualBox test

1. Shut down the VM and back up its disks. Do not attach host physical drives.
2. Extract the release ZIP. The included `TajPartition.img` is an empty synthetic 4 MiB MBR disk image with one type-DA partition (1 MiB starting at LBA 2048). Convert it to a disposable VDI on Debian using `VBoxManage convertfromraw TajPartition.img TajPartition-test.vdi --format VDI` in the extracted folder. The destination must not exist.
3. In VirtualBox Storage, detach (do not delete) the current hard disk and attach the new VDI as IDE primary master. Keep the boot ISO on a separate IDE slot. Do not attach valuable drives.
4. Boot, open Terminal (F1), type `storage`. It should report RAM only. Type `storage init` to see the requirements. Then type `storage init CONFIRM` to mark the empty data partition. Type `storage` again: it should report a persistent ATA partition at LBA 2048.
5. Open TajWrite, type a test sentence, press Ctrl+S, shut down, restart the VM and open the saved document in TajFiles. Test a spreadsheet as well. Report the results. Keep the test VDI for repeat tests.

An existing dedicated TajData.img with a TJSD marker also remains supported. The raw image can be converted to a VDI as above; no `storage init` is needed. QEMU run.sh uses TajData.img as primary IDE master by default.

## Physical PCs (not yet verified)

A compatible legacy ATA/IDE primary-master drive with 512-byte logical sectors can use an existing dedicated TajFS disk or one explicitly reserved primary MBR partition of type 0xDA (non-filesystem data), at least 1 MiB, with its first 1 MiB all zero. Preparing such a partition on an actual disk requires external partition management and is not performed by TajOS. Do not repartition a valuable drive for this experimental feature. First test on the disposable VM image. Use a spare drive, verify backups, and seek help identifying the correct drive and partition before provisioning real hardware.

The initialization command refuses an unmarked whole disk, GPT/protective MBR, overlapping or ambiguous MBR partitions, nonzero sectors in the reserved region, and saved RAM files. It writes the marker only after explicit confirmation. It does not alter the MBR, resize partitions, format Windows/Linux partitions or enable writing to arbitrary FAT32 volumes. Each TajFS commit checks the marker and selected partition again. Access uses LBA28 (at most the first 128 GiB), legacy ATA PIO; AHCI, NVMe and USB mass storage are unsupported. No guarantee against power loss or filesystem corruption: the small checksummed store is not crash-atomic. Keep backups.

Capacity: 12 office files, 4060 bytes per file maximum. Notes, paint and theme settings are not persisted by this feature. Existing marked FAT32 demo disk operations are separate from TajFS office saves.
