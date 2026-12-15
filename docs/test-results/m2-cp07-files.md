# CP-07 FAT file transport — 2026-12-15

The [physical procedure](../cp07-shared.md) [passed on the Pi Zero](../../tests/hardware/cp07-files-pi-zero-2026-12-15.md). The [fixed-sector probe failed](../../tests/hardware/cp07-shared-failure.md)
its write-count check on the Pi. A successful read-only rehearsal preceded
that failure. The new run verified the receipt and both dummy inputs after reinsertion.

## Host checks

On macOS, `python3 -m unittest discover -s tests` passed 16 tests,
including exact placeholder sizes, their public markers and refusal to
overwrite an existing destination. In a temporary local working directory
with mtools on PATH, the following verified a FAT32 copy with an unrelated
Finder metadata file. ROOT is the repository checkout.

```sh
PYTHONPATH="$ROOT/tests/hardware/cp07" python3 - <<'PY'
import emulate as e
e.prepare(e.Path("test.sd"), None)
for name, content in [("wallet.dat", e.WALLET), ("input.psbt", e.REQUEST), (".DS_Store", b"unrelated")]:
    assert e.get(name) == content
PY
mdir -i test.sd@@1048576 ::/
```

The emulator creates a disposable virtual disk internally. Physical Card B
only needs the two generated files. No test wallet or transaction is
encoded in them.

## ARMv6 build and QEMU

The [workflow](../../.github/workflows/pi-swap.yml) adds Ubuntu mtools
and dosfstools on the runner. Runtime libraries, firmware and compiler
remain as documented for [CP-06](m2-cp06.md). Bootlin GCC 15.3.0 builds
ARMv6 hard-float init with [these flags](../../tests/hardware/cp06/assemble.sh).
The archive embeds 66,048 bytes of public reference data. Core 32.1 runs
wallet-disabled on loopback regtest. From a clean runner directory

```sh
gh run download 49659235570 -R jsosa/corepi -n cp06-test-executables -D previous
bash "$GITHUB_WORKSPACE/tests/hardware/cp06/assemble.sh" cp07
bash "$GITHUB_WORKSPACE/tests/hardware/cp04/emulate.sh" CP07
```

[First run](https://github.com/jsosa/corepi/actions/runs/49675289549)
passed the valid case and altered-wallet rejection. The next QEMU boot
timed out before the first prompt. The cause was undetermined. The
harness now separates serial logs, gives boot 180 seconds and permits
one retry only if there is no serial output. A guest failure, panic,
partial transcript or timeout after a prompt fails the run.

[Run 49675842369](https://github.com/jsosa/corepi/actions/runs/49675842369)
at `c35c02d` passed all six QEMU raspi0 cases without the LCD option.
Both valid insertions passed. The host checked both inputs, CP07.OK,
the unrelated .DS_Store file and fsck.fat -n. The boot disk hash stayed
unchanged. The first four rejection cases left the entire data disk
unchanged. The last case preserved the harness-modified disk on reinsertion.

| Invalid input | Observed rejection |
|---|---|
| Altered wallet placeholder | FAIL wallet.dat |
| Altered request | FAIL input.psbt |
| Existing lowercase cp07.ok | FAIL CP07.OK exists |
| Boot marker present | FAIL boot files |
| Altered receipt between insertions | FAIL receipt bytes |

## Local packaging

From the checkout with mtools on PATH during artifact retention

```sh
mkdir build-output/cp07-files
cd build-output/cp07-files
bash ../../scripts/cp04/prepare.sh 49675842369 141cc53475ff1aad31bbb34e043b79b4489297a9b322538b656796a4843f3f3b --cp07 --waveshare13
cmp waveshare13/config.txt ../cp07-shared/waveshare13/config.txt
cmp waveshare13/cmdline.txt ../cp07-shared/waveshare13/cmdline.txt
cmp waveshare13/probe.gz boot/probe.gz
```

All comparisons passed. The uncompressed archive matched the first build
and the local boot image passed FAT checks and nine file readbacks.
The image is for A only. Card B needs only the two files. Local SHA-256
values follow. Boot image metadata can vary.

```text
0625e1796b8ef924fe254c47615fc6b6ec30de766246a26c9d7289bec5722656  Card-B/input.psbt
e30b05c697a47491f1a5b9c97f8ca95594aa83f28f9caeb8efc218088dda8570  Card-B/wallet.dat
64558749568b172bf37a0c6a66ee2254d34c58689e1cf6a26e83a5c19e5b0eed  programs/bitcoin-cli
267f111f8c8f80a5ea35070980dcd4d38675cdafb245716b35d98700a161858e  programs/bitcoind
55fdcfd9661936bafa53245d84c933b736ecdc26919763513d754df4794aa0b1  programs/init
a582865738f806837c25c84dc89f8b4c1b7a79f4487970ef18a2c317a3bdcb2a  waveshare13/cmdline.txt
5897a6af657c8abe9defd45f7d2b879ec28441726675f590f72ed3410bbd34b5  waveshare13/config.txt
e5e9aa33a6c284bf0903d41d9b4520e7d7f226b700d1fda9deeaa82729036091  waveshare13/probe.gz
d7d04860f38597d394fa986fd771d12272e17b106633e030d3f80968a0d54000  modules/nls_iso8859-1.ko
7bc0c5b781ca3b000a896cd9e2ffc7983e1a6ac008e669922483480833f3515a  modules/nls_utf8.ko
8a8cdc703944835d22039e9cdc976233091dea03ab7d8e9a009ab4ed0ca5c68c  corepi-cp07.img
```
