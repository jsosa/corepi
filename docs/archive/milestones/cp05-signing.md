# CP-05 — Pi Zero v1.3 signing benchmark

This is an unattended, disposable regtest experiment. Installing the CP-05 probe and booting the spare card starts three fixed signing cases. It has no wallet import, user transaction input or broadcast function. Never insert a wallet card or use real data.

## Running on the CP-04 Waveshare card

1. With power disconnected, put the spare CP-04 card in your computer. Save the previous probe.gz outside the card if you want to repeat CP-04.
2. Replace only `probe.gz` at the root of COREPI with the verified CP-05 file. Leave it compressed. The successful CP-04 HAT settings already select the display. Wait for the copy to finish, then eject.
3. Insert the card, leave the USB data port empty and power on. Check that the title reads **COREPI CP05**. No buttons or credentials are required. Display updates can be slow. Wait for **PASS VERIFIED** or **FAILED**.
4. Photograph the entire final display, including all three timing and memory rows. Record test date, board revision and package digest. Send only these results. If it stalls, report the last stage and elapsed time. Power off after the final report. A new boot generates a different disposable wallet.

## What the display means

| Field | Meaning |
|---|---|
| RESTORE | Time for Core to restore the encrypted backup, in ms |
| N | Number of native SegWit inputs in the fixture |
| UNLOCK | Time for walletpassphrase in ms |
| SIGN | Time for walletprocesspsbt including finalization of inputs, in ms |
| PEAK | Signing daemon lifetime VmHWM in KiB through the sample, cumulative across rows |
| AVAIL | System MemAvailable in KiB immediately after relock and lock verification, with both nodes running |
| LOCK OK | Wrong password and locked signing rejected. Lock state checked after each case |
| NO OOM | Linux oom_kill count unchanged during the benchmark |

These are single RPC round trips including cookie access, transport and JSON processing. The clock is monotonic. Display updates and independent verification are outside the timed signing call. This test measures neither isolated cryptography cost nor worst-case system memory. The second node contributes to the system load.

## Test design and boundaries

The [platform](../../../tests/hardware/cp05/platform.c) runs as PID 1 with a fresh 160 MiB tmpfs limit for all data and no persistent mount. It disables core dumps and checks zero swap and loopback-only interfaces. A clock floor handles the lack of an RTC. The [benchmark](../../../tests/hardware/cp05/benchmark.cpp) starts two stock Core 32.1 processes with separate directories, P2P off, cookie-authenticated RPC on 127.0.0.1 ports 19443 and 19444 and wallet broadcast disabled. The processes share a kernel and privileges. Their separation is for functional verification only.

The verifier creates an encrypted descriptor wallet with a fresh in-memory password, backs it up and generates 150 local regtest blocks paying a single native SegWit address. It unloads this wallet. The signer restores the backup at height zero and verifies ownership. A different disposable wallet provides the single destination. There is no change. Each input spends a mature 50 BTC regtest coinbase. The fee is exactly 10,000 satoshis. The three cases reuse unspent fixture inputs since no transaction is submitted.

Core creates, updates and decodes PSBT v0. Before unlocking, the harness checks the expected outpoints, uniqueness, witness amounts and address, recipient and amount, fee, absence of signatures and default or explicit ALL sighash. Only internally generated fixtures are supported. Negative tests require Core errors -14 for a wrong password, -22 for malformed data and -13 for signing while locked. The signer requests a 60-second maximum unlock and calls walletlock immediately after each signing attempt. Core's decoded unsigned transaction must remain identical. The verifier runs finalizepsbt and testmempoolaccept, compares the final txid and checks its mempool remains empty.

PASS requires three accepted cases, an unchanged signer height, successful unload, clean process exits, the isolation and OOM checks, and a successful tmpfs unmount. The HAT remains powered for the report. This does not establish secure memory erasure, SD safety, general PSBT policy or production readiness.

## Package a run

From the repository root on a host with the [CP-04 packaging tools](cp04-boot.md), use the successful [signing workflow](../../../.github/workflows/pi-sign.yml) run ID and its uncompressed newc digest. The executable artifact expires after seven days.

```sh
packager="$PWD/scripts/cp04/prepare.sh"
work=$(mktemp -d)
(cd "$work" && bash "$packager" "$RUN_ID" "$ARCHIVE_SHA256" --cp05 --waveshare13)
echo "$work/waveshare13/probe.gz"
```

For a fresh spare card, the same command creates corepi-cp05.img. Flashing the full image erases the selected card. Record the exact file digest for the physical run.
