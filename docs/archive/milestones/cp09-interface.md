# CP-09 · Two-handed regtest signing

Use only the newly generated CP-09 pair. The four digits are a public test passphrase for a disposable wallet. Never enter personal codes or use real funds. [Build and test evidence](../test-results/m3-cp09.md)

## Prepare

1. Power off. On the CP-08 boot card A replace only the root `probe.gz` with the matching CP-09 `waveshare13/probe.gz`. Eject A.
2. Keep B formatted as FAT32. Move the previous disposable `signed.psbt` off B, preserving it separately. Replace only the CP-08 test `wallet.dat` and `input.psbt` with the files inside the CP-09 `Card-B` directory. Keep host files off B. CP07.OK can stay. Eject B.
3. Hold the board joystick left. KEY1 is at the top right, KEY2 in the middle and KEY3 at the bottom. Boot with A. Wait for REMOVE BOOT SD, then remove A. Push up, down, left and right as prompted, releasing between directions. The mapping lasts one boot.
4. Insert B only at INSERT CARD B. Remove it at REMOVE CARD B and keep the slot empty during review, entry and signing.

## Exercise the controls

Use a separate boot for each stop case. Wait for SESSION STOPPED before disconnecting power. No export should occur on either stop.

- Cancel with KEY3 during entry after selecting one digit. Expect CANCELLED.
- Leave a review page idle for 90 seconds. Expect TIMED OUT.
- On the signing run compare all 44 recipient characters in three lines with the locally generated test recipient. KEY1 advances. Verify one input, one output, 49.99990000 BTC sent, 10,000 sat fee, zero change and 50 BTC total. KEY2 goes back. Cancel on any mismatch.
- The plus marks the selected digit. Press the joystick to add each digit. KEY2 deletes or backs out. Four digits open confirmation. A short KEY1 press must leave that page unchanged. Hold KEY1 for two seconds to submit. Try 1111 once and check that Core rejects it and returns to review. Three wrong submissions end the session.
- Repeat both review pages and enter the public test value 1234. Hold KEY1 for two seconds. Keep the slot empty until prompted. Insert B for export and remove when prompted. Photograph the final status only. SESSION includes user interaction and retries.

On an unexpected failure photograph the status, power off before moving cards and preserve any output. Return B to the Mac for independent verification from the matching CP-09 build directory.

```sh
cmp Card-B/input.psbt /Volumes/COREPIDATA/input.psbt
cmp Card-B/wallet.dat /Volumes/COREPIDATA/wallet.dat
python3 ../../tests/hardware/cp08/fixture.py --bitcoind "$PWD/bitcoind" --verify /Volumes/COREPIDATA/signed.psbt
```

The shared verifier prints CP08 in its result. It uses the current directory's CP-09 policy and blocks.
