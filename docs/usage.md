# Using the alpha

Use the [CP-10 physical review sequence](cp10-policy.md#review-and-sign) after [installation](installation.md). Hold the joystick on the left. Boot A and remove it at the prompt. Calibrate the directions. Insert B only when asked, then remove it before review. Check all addresses and amounts with the local review.txt. KEY1 advances, KEY2 goes back and KEY3 cancels. The public disposable code is 1234. Hold KEY1 for two seconds only after checking the transaction.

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
