# CP-07 · Copy two files to Card B

This [transport test](../test-results/m2-cp07-files.md) accepts only the
provided public placeholders. Keep all real wallets and PSBTs away.
The boot probe runs wallet-disabled Core on regtest.

## Card B — one ordinary FAT32 volume

Use a disposable card. The old two-partition test card needs a one-time
reformat. **This erases the selected device.** Disconnect Card A first.

1. In macOS Disk Utility select View → Show All Devices. Select the
   external SD/MMC device by capacity, above its old partitions.
2. Select Erase. For the 31.9 GB test card use MS-DOS (FAT), Master Boot
   Record and a name such as CPTEST. Use a single FAT32 partition.
   The probe expects the first partition and rejects a second partition.
   Avoid exFAT, APFS and GUID partitioning.
3. In Finder copy the two files inside `Card-B` directly to the top
   level of the volume. Keep the names `wallet.dat` and `input.psbt`.
   Do not copy the enclosing folder. Do not create CP07.OK.
4. Eject B. No Card B image or Etcher step is needed.

For another run with the same inputs, remove only the earlier test
receipt CP07.OK. The probe refuses to overwrite it. Ordinary Finder
metadata can stay on the volume.

## Card A and physical run

With the Pi off, replace only `probe.gz` on the COREPI volume with the
new compressed Waveshare file. Eject it and boot A. Confirm **FAT FILE
TEST** and **DUMMY DATA ONLY**. The old SHARED B TEST is obsolete.

1. At REMOVE BOOT SD, remove A and set it aside.
2. At INSERT CARD B, insert B. Wait through WRITING WAIT. At the green
   REMOVE CARD B prompt, remove B.
3. At the second INSERT CARD B, reinsert the same B. Remove it only at
   the next REMOVE CARD B prompt. Leave the slot empty.

Each prompt allows five minutes. Photograph the final screen. Expect
PASS CORE STOPPED, INPUTS UNCHANGED, READBACK OK and SLOT EMPTY RPC OK.
Power off before handling the slot again. On error or a stall, stop,
record the screen and power off before removing the card. A partial
receipt may remain. Never upload wallet files.

## Scope

The [probe](../../../tests/hardware/cp07/init.c) compares both files against
its RAM reference on a read-only mount. It rejects known boot markers,
missing or changed inputs and existing output. It remounts the volume
writable for export, checks again and creates CP07.OK exclusively. The
receipt is fixed public text. The probe flushes the file and filesystem,
closes, unmounts, restores block read-only protection and reads all
three files again. The second insertion is read-only. Local RPC must
work after each removal.

During export FAT metadata can change and the whole volume is writable.
The probe checks its files, not every byte of the card. It does not
authenticate a physical card, parse a PSBT or restore a wallet.
