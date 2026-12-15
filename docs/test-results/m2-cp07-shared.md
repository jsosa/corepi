# CP-07 shared-card transport — 2026-12-15

Historical build `6ac060b`. The [physical run failed](../../tests/hardware/cp07-shared-failure.md).
The [file-based test](m2-cp07-files.md) replaces this procedure. The [earlier physical pass](../../tests/hardware/cp07-pi-zero-2026-12-15.md)
covered read-only media only. The new exercise uses a dummy wallet file,
a synthetic request and a public receipt. Core runs regtest with wallets
disabled. No signature or wallet restore is claimed.

## Local checks

On macOS `python3 -m unittest discover -s tests` passed 16 tests including
image digest, geometry, B1 file chain and B2 output allocation. From an
empty directory with mtools on PATH and the checkout at ROOT

```sh
python3 "$ROOT/tests/hardware/cp07/fixture.py"
for i in 1 9; do
    dd if=cp07-shared.img of=p$i.fat bs=1048576 skip=$i count=8
    /sbin/fsck_msdos -n p$i.fat
    mdir -i p$i.fat ::/
done
mcopy -i p1.fat ::DUMMY.BIN wallet.test
mcopy -i p9.fat ::REQUEST.BIN request.test
mcopy -i p9.fat ::RESULT.BIN result.test
```

Both volumes passed the filesystem checks. DUMMY.BIN matched the previous
64 KiB public fixture. The request matched the padded 512-byte test string
and the result contained 512 zero bytes.

## ARM build and emulator

[Run 49671566167](https://github.com/jsosa/corepi/actions/runs/49671566167)
stopped at compile time because the SDK headers omit BLKGETDISKSEQ.
The probe now supplies the [Linux 6.18 definition](https://github.com/torvalds/linux/blob/v6.18/include/uapi/linux/fs.h#L276)
when missing. A failed ioctl still stops the test.

The [workflow](../../.github/workflows/pi-swap.yml) runs on Ubuntu 24.04
in an empty directory with the checkout at GITHUB_WORKSPACE.

```sh
gh run download 49659235570 -R jsosa/corepi -n cp06-test-executables -D previous
bash "$GITHUB_WORKSPACE/tests/hardware/cp06/assemble.sh" cp07
bash "$GITHUB_WORKSPACE/tests/hardware/cp04/emulate.sh" CP07
```

The [compiler flags](../../tests/hardware/cp06/assemble.sh), Bootlin GCC
15.3.0 ARMv6 hard-float SDK, Core 32.1 hashes, runtime libraries,
firmware and two modules follow [CP-06](m2-cp06.md). The initramfs
includes the entire public image as its reference. The probe keeps a
17 MiB comparison buffer in RAM. The QEMU raspi0 test boots the kernel
directly with an emulator-only watchdog change and no LCD option.

[Run 49671741282](https://github.com/jsosa/corepi/actions/runs/49671741282)
passed at `6ac060b`. The [emulator harness](../../tests/hardware/cp07/emulate.py)
compared both complete 128 MiB virtual disks with expected contents after
each case, including zero padding beyond the 17 MiB fixture.

| Test | Observed result |
|---|---|
| Valid image | Import, one 512-byte receipt write with sync, reinsertion, readback and Core shutdown passed. Only the designated result sector differed from the initial image. |
| Single altered B1 payload byte | Rejected before import. No guest writes. |
| Nonempty result slot | Rejected before import. No guest writes. |
| B2 FAT modified by the harness after round one | Rejected on the second insertion before export. No guest writes. |

Failures reported `FAIL image bytes`. These tests cover fixed synthetic
inputs. They do not test interrupted writes, hostile controllers or
validation of arbitrary transaction data.

## Local packaging

From the checkout with mtools on PATH during artifact retention

```sh
mkdir build-output/cp07-shared
cd build-output/cp07-shared
bash ../../scripts/cp04/prepare.sh 49671741282 37f22c32de2344ddbcd89222d8601a1c7ce35451ff2e179dce4f8deb45d034ab --cp07 --waveshare13
cmp waveshare13/config.txt ../cp07/waveshare13/config.txt
cmp waveshare13/cmdline.txt ../cp07/waveshare13/cmdline.txt
cmp waveshare13/probe.gz boot/probe.gz
cmp cp07-shared.img ../shared-check/cp07-shared.img
```

The uncompressed archive matched the CI digest. All comparisons passed.
The boot image passed FAT and partition checks and all nine files matched
on readback. The data image matched the independent local generation
above. Local SHA-256 values follow. Boot image metadata may vary.

```text
f3b94213bf37b9e517bdf632ff742056a55cda01c723caabe9331be74114823a  cp07-shared.img
64558749568b172bf37a0c6a66ee2254d34c58689e1cf6a26e83a5c19e5b0eed  programs/bitcoin-cli
267f111f8c8f80a5ea35070980dcd4d38675cdafb245716b35d98700a161858e  programs/bitcoind
794460cc114abe1ad9f789d3f57edd10b5b0b27564f704c3c043399b4ba0105f  programs/init
a582865738f806837c25c84dc89f8b4c1b7a79f4487970ef18a2c317a3bdcb2a  waveshare13/cmdline.txt
5897a6af657c8abe9defd45f7d2b879ec28441726675f590f72ed3410bbd34b5  waveshare13/config.txt
c6e2ebdfc5b633126225bfe3ec167f9e6c641039a82cbbc09d787122b5dd75ef  waveshare13/probe.gz
d7d04860f38597d394fa986fd771d12272e17b106633e030d3f80968a0d54000  modules/nls_iso8859-1.ko
7bc0c5b781ca3b000a896cd9e2ffc7983e1a6ac008e669922483480833f3515a  modules/nls_utf8.ko
a55899511b56f286ad64fd3d776c0ce010c35ada9e55e705c0c32e74065420da  corepi-cp07.img
```
