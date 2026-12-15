# CP-07 · Shared Card B transport test

Use only the Pi Zero v1.3, the Waveshare 1.3 inch HAT and two disposable
cards. This test writes a public receipt once. No real wallet, PSBT,
passphrase or funds are involved. See the [design decision](decisions/0003-shared-card.md)
and [build record](test-results/m2-cp07-shared.md).

## Prepare

1. Power off. On the previous COREPI boot card **A**, replace only
   `probe.gz` with this build's `waveshare13/probe.gz`. Keep it compressed.
   Eject A and physically disconnect it from the computer.
2. **Flashing erases B.** Confirm you have the expendable test card
   from the read-only rehearsal. Check its capacity in Etcher before
   flashing `cp07-shared.img` to **B only**. Let validation finish.
   This 17 MiB image is data only. Decline any prompt to initialize
   or format the card. Do not add files or mount its partitions.
3. Start the Pi with A. Expect **COREPI CP07** and **SHARED B TEST**.
   The earlier **TWO CARD TEST** build cannot perform this test.

## Run

Keep power connected. Act only on the following complete prompts, within
five minutes each. Leave the card alone during WAIT and WRITING WAIT.

| Prompt | Action |
|---|---|
| REMOVE BOOT SD | Remove A and set it aside. |
| INSERT SHARED B | Insert B and wait for the green removal prompt. |
| REMOVE SHARED B | Remove B and leave the slot empty until prompted. |

Repeat the last two steps for a total of **three** insertions of B.
The first round checks import, the second writes and syncs a synthetic
receipt, and the third checks the result after physical reinsertion.
After the third removal leave the slot empty. Photograph the final
screen and confirm whether the same B completed all three rounds.
Expect **PASS CORE STOPPED**, **READBACK OK** and **SLOT EMPTY RPC OK**.
Power off before handling the slot again.

If the display reports failure or stalls, stop. Photograph the screen,
power off before touching the slot and report the round. Treat B as
potentially changed if export started. A completed image is deliberately
rejected on a fresh run. A repeat requires a fresh test image on B.

## Write boundary

The probe compares the entire 17 MiB fixture with the reference baked
into the boot archive. Both FAT16 partitions are mounted read-only in
turn and unmounted normally. B1 holds DUMMY.BIN. B2 holds REQUEST.BIN
and an empty preallocated RESULT.BIN. Each file is checked after import.
Both partitions use MBR type 0xDA to discourage desktop automounting.

For round two only, the probe checks the image again, keeps B1 read-only
and temporarily clears the disk-wide read-only flag. It uses an exclusive
B2 descriptor to write a single aligned 512-byte receipt directly into
the sector already allocated to RESULT.BIN. The offset is fixed in the
probe. This deliberately avoids filesystem metadata writes. It flushes,
closes, restores disk protection and verifies the image and files.
The kernel write counters must show exactly one sector in this round
and none in the others. After each removal Core must answer a local RPC.

The probe validates the imaged region, not any unused space beyond it.
Kernel partition discovery precedes the comparison. Disk generation
checks guard against a replacement during an operation. A byte-identical
clone can pass a later insertion. No hardware write lock, atomicity or
protection from hostile firmware is implied. Never adapt the fixed offset
to arbitrary media.
