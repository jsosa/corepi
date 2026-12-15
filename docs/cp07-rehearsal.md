# CP-07 · Two-card rehearsal

Use the existing CP-06 Waveshare boot card **A** and one expendable
microSD **B**. Label them before starting. This test only copies a
64 KiB public dummy file into RAM. Never insert a real wallet, transaction
card or untrusted media. The Linux partition and FAT drivers process
media before the byte comparison.

## Prepare one card at a time

1. Power the Pi off. On A replace only `probe.gz` on COREPI with the
   compressed CP-07 file from `waveshare13`. Eject A and disconnect it.
2. With A disconnected, check the identity and capacity of B in Etcher.
   Flash **cp07-wallet-test.img** to **B only**. This erases its existing
   partition layout. Use a disposable card with nothing you need. Let
   Etcher validate it. Eject B and decline any offer to initialize or
   format it. The small data image is intentionally nonbootable.
3. Start the Pi with A. Look for **COREPI CP07** and **TWO CARD TEST**.
   Use the [build record](test-results/m2-cp07.md) to identify the files.

## Follow the display

Keep power connected throughout the following sequence. Wait for each
complete prompt before acting. Each prompt has a five-minute timeout.

| Display | Action |
|---|---|
| REMOVE BOOT SD | Remove A and set it aside. |
| INSERT TEST SD, round 1 | Insert B. |
| REMOVE TEST SD | Remove B. |
| INSERT TEST SD, round 2 | Insert the same B again. |
| REMOVE TEST SD | Remove B and leave the slot empty. |

Leave the slot alone during WAIT. Photograph **PASS CORE STOPPED** with
both rounds, **UNMOUNT 2 OK**, **SD WRITES 0** and **SLOT EMPTY RPC OK**.
Confirm which cards you used and whether both rounds completed. Power off
before handling the slot again. On failure, a blank screen, an unexpected
prompt or a stall, stop and record what happened. Power off before
removing any card still inserted.

Each round checks the disk and partition read-only flags, mounts the first
partition read-only with execution, devices and setuid disabled, reads a
fixed-size regular file, closes it and unmounts normally. The probe checks
the bytes and disk activity before requesting removal and verifies the RAM
copy and a fresh local RPC with the slot empty. On failure, PID 1 may
retain a read-only mount until power-off.

This rehearsal exercises no signing or export. The full CP-07 test still
requires separate boot, wallet and transaction media, controlled export,
sync, unmount and checks for unexpected changes.
