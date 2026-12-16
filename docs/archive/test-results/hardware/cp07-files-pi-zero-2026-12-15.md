# CP-07 physical FAT file transport — PASS

On 2026-12-15 the maintainer reported completing the [two-card procedure](../../milestones/cp07-shared.md)
on the Pi Zero v1.3 and supplied a photograph of the Waveshare LCD.
The original stays private. The final screen read

```text
COREPI CP07
PASS CORE STOPPED
LINUX 6.18.33+
FAT FILE TEST
DUMMY DATA ONLY
BOOT OUT RPC OK
ROUND 2 OF 2
INPUTS RO OK
CP07.OK SYNCED
INPUTS UNCHANGED
READBACK OK
SLOT EMPTY RPC OK
```

In round one the [probe](../../../../tests/hardware/cp07/init.c) checked both placeholders on a
read-only mount, created CP07.OK exclusively, flushed the file and
filesystem, unmounted and verified the files. On reinsertion it checked
wallet.dat, input.psbt and the receipt against their expected bytes on
a read-only mount. Core answered RPC with the slot empty and shut down
cleanly.

This run covers the three named files. FAT metadata can change during
export. No whole-card comparison, wallet restore or signing was performed
by the probe. See the [build and emulator record](../m2-cp07-files.md)
and the [earlier fixed-sector failure](cp07-shared-failure.md).
