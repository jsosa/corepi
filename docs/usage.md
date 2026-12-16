# Using the alpha

After [installation](installation.md), use only the matching disposable regtest pair. The public test code is `1234`.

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

## Export and verify

Reinsert B for export, remove it when prompted and power off after the final status. The Pi verifies the output on read-only remount. Check the result again on the host after physical transfer. From the repository root on macOS, with DAEMON pointing to the verified Bitcoin Core 32.1 host daemon and the default fixture path, run:

```sh
set -eu
root=$PWD
cd build-output/alpha/fixture
cmp Card-B/input.psbt /Volumes/COREPIDATA/input.psbt
cmp Card-B/wallet.dat /Volumes/COREPIDATA/wallet.dat
python3 "$root/tests/hardware/cp08/fixture.py" --bitcoind "$DAEMON" --verify /Volumes/COREPIDATA/signed.psbt
```

Use your actual fixture and mount path. The verifier never broadcasts. If the pair is rejected, check the matching fixture and any existing output. Never disable the pair check.
