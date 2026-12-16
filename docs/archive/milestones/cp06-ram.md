# CP-06 · RAM boot and first removal

Use only the **disposable CP-05 boot card** on the original Pi Zero v1.3
with the Waveshare 1.3 inch LCD HAT. Keep all wallet media away. This
probe starts a fresh wallet-disabled regtest node. It never mounts the
boot partition, so there is no Linux filesystem to unmount.

1. With the Pi powered off, use the computer to replace only `probe.gz`
   at the root of the COREPI volume with the [CP-06 build](../test-results/m2-cp06.md).
   Leave it compressed. Eject the volume on the computer before unplugging it.
2. Boot the Pi with that card. Check for **COREPI CP06**. Leave the
   card in place until the green **REMOVE BOOT SD** line appears.
   If the screen stays blank, shows another ID or reports failure, power
   off with the card still in place and report what happened.
3. Only at that prompt, remove the spare boot card within five minutes
   while the Pi remains powered. Keep the slot empty. Do not insert
   another card or put the boot card back. Expect **KEEP SLOT EMPTY**.
4. Photograph the final screen and confirm whether you removed the card
   at the prompt. Look for **SD ABSENT**, **RPC AFTER 3 OK** and
   **PASS CORE STOPPED**. Report any failure or stall as seen. Power
   off before touching the slot again.

## What the prompt checks

PID 1 sets the whole disk read-only through Linux, loads both bundled
character-set modules and locks further module changes. Core must respond
to an authenticated local RPC. The probe checks zero swap, loopback alone,
RAM root and data filesystems, the mount allowlist, module list and
process references. It checks the read-only flag, zero completed writes,
zero sectors written and zero outstanding requests twice a second apart.
The prompt follows those checks. No button press can signal removal.

After the kernel drops mmcblk0, three new CLI processes must successfully
call `getblockchaininfo` with the slot detected empty before and after
each call. The probe repeats the runtime checks and requires clean daemon
shutdown. Only exit status is used. No RPC output is displayed.

These are point-in-time kernel observations. A controller fault could
also make a card disappear. A photograph and operator confirmation are
needed for the physical record. This test covers neither replacement
media nor persistent-state forensics.
