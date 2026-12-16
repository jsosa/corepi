# CP-10 · Two recipients and wallet change

This regtest probe accepts a single disposable pair. Keep the CP-09 controls and use the public test code 1234 only. The [test report](../test-results/m3-cp10.md) covers the build and automated checks.

## Prepare both cards

Power off. Replace only the root `probe.gz` on the CP-09 boot card with the matching CP-10 `waveshare13/probe.gz`. Eject A.

Keep the FAT32 volume on Card B. Preserve any earlier test `signed.psbt` separately on the Mac. Replace only the previous disposable inputs with the two files inside the new `Card-B` folder. Keep `review.txt`, the policy and blocks on the Mac. CP07.OK can stay. Never use real wallet data.

## Check a refusal first

For an optional physical rejection test, leave the old CP-09 test inputs on B with no signed output. Boot CP-10 with A, remove it when prompted, calibrate and insert B at INSERT CARD B. Expect FAIL WRONG PAIR before any code request. Power off before removing B. Install the correct pair as above and start again.

## Review and sign

1. Hold the joystick on the left. Boot A, wait for REMOVE BOOT SD, remove A and follow the direction prompts. Insert and remove B only when prompted.
2. Compare all three complete addresses against the local `review.txt`. KEY1 advances. Use KEY2 once to go back and check that the address and amount match again. Cancel with KEY3 on any discrepancy.

| Page | What to check | BTC |
|---|---|---:|
| 1 | Recipient 1 | 12.34567890 |
| 2 | Verified change | 80.99990000 |
| 3 | Recipient 2 | 6.65432110 |
| 4 | Sent to recipients | 19.00000000 |
| 4 | Fee of 10,000 sat | 0.00010000 |
| 4 | Wallet debit including fee | 19.00010000 |

3. Confirm two 50 BTC inputs, three outputs and SIGHASH ALL on the totals page. Enter the disposable code using joystick clicks. Check debit and fee again before holding KEY1 for two seconds. Leave the slot empty until export.
4. Insert B for export, remove it at the prompt and photograph the final screen. On failure photograph the error and power off before moving cards. Keep wallet data and addresses out of photos.
5. Mount B on the Mac. From the matching local CP-10 build directory run the independent checks below. The verifier uses a fresh node with the 102 local regtest blocks. It never broadcasts.

```sh
cmp Card-B/input.psbt /Volumes/COREPIDATA/input.psbt
cmp Card-B/wallet.dat /Volumes/COREPIDATA/wallet.dat
python3 ../../tests/hardware/cp08/fixture.py --bitcoind "$PWD/bitcoind" --verify /Volumes/COREPIDATA/signed.psbt
```
