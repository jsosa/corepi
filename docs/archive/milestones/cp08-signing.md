# CP-08 · One disposable regtest signature

This probe automatically signs a single pinned test transaction. It has no interactive approval screen. The test passphrase is public. Use only the generated pair and keep all real wallets away. [Build and evidence](../test-results/m2-cp08.md)

## Prepare the two cards

With the Pi off, use Finder to replace only the CP-07 boot card's root `probe.gz` with the matching `waveshare13/probe.gz`. Keep the other CP-07 boot files. Eject A.

Keep B as one ordinary FAT32 volume. Copy the two files inside the matching local `Card-B` folder directly to its root. Replace only the CP-07 dummy `wallet.dat` and `input.psbt`. An old `CP07.OK` can stay. If `signed.psbt` already exists, stop and preserve it for verification. Do not flash B or copy the host files. Eject B.

## Run on the Pi Zero

1. Boot A. Check `CP08` and `CLEAN BOOT WAL 0`. Wait for `REMOVE BOOT SD` before pulling A.
2. At the import prompt insert B. Wait for `REMOVE CARD B`, then remove it. Keep the slot empty during automatic signing.
3. At the export prompt reinsert B. Wait for `REMOVE CARD B` again, then remove it. Photograph the entire final screen including timing and memory. Look for `PASS CORE STOPPED`, `LOCKED UNLOADED`, `SIGNED.PSBT OK`, `INPUTS UNCHANGED` and `VERIFY ON HOST`.
4. Disconnect power. Reinsert A and power on again. Photograph `CLEAN BOOT WAL 0` at `REMOVE BOOT SD`. Power off without starting another import. This checks for a fresh wallet directory and node, not physical RAM erasure.
5. Mount B on the Mac for verification. Keep both photos free of wallet data. Never upload files from B.

If a red failure appears, photograph it and power off before moving the card. Preserve any output, including a partial file. The probe refuses to overwrite it.

## Verify separately on the Mac

From the repository root with B mounted as COREPIDATA, use the same local build directory and verified Mac Bitcoin Core 32.1 daemon.

```sh
cd build-output/cp08
python3 ../../tests/hardware/cp08/fixture.py --bitcoind "$PWD/bitcoind" --verify /Volumes/COREPIDATA/signed.psbt
```

The verifier replays the local regtest blocks in an isolated temporary node, compares the transaction with the fixture, finalizes it and checks mempool admission and the 10,000 sat fee without broadcasting. A green Pi screen alone does not establish signature validity. Record only the outcome and device measurements.
