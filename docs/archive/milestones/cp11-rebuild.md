# CP-11 · Rebuild the CP-10 regtest OS

This experiment ends at a local 128 MiB image. No card, flashing, signing, upload of test data or release is required. See [measurements and limitations](../test-results/m4-cp11.md).

## Build two independent sets of executables

Review the checkout and authenticate the upstream Core source checksum using the [M0 verification record](../test-results/m0-32.1.md). Use two fresh Ubuntu 24.04 x86-64 environments with the [CP-03 prerequisites](../test-results/m1-armv6.md). Run these commands from the same reviewed checkout on each. Keep the two sets separate.

```sh
set -eu
root=$PWD
work=$(mktemp -d)
mkdir "$work/core" "$work/frontend"
(cd "$work/core" && bash "$root/scripts/build-armv6.sh")
(cd "$work/frontend" && bash "$root/scripts/cp11/init.sh")
mkdir "$work/programs"
cp "$work/core/bitcoind" "$work/core/bitcoin-cli" "$work/frontend/programs/init" "$work/programs/"
(cd "$work" && grep '  programs/' "$root/scripts/cp11/runtime.sha256" | sha256sum -c -)
```

Transfer only the two sets of three binaries to distinct private directories. The [Core](../../../.github/workflows/rebuild.yml) and [physical frontend](../../../.github/workflows/rebuild-init.yml) jobs perform these builds in separate matrices. Pair the same letter from each. Core artifacts contain the daemon and CLI, frontend artifacts contain init. Always verify the pins in the reviewed checkout. CI artifacts expire after 14 days.

## Package twice

Use the same local disposable CP-10 fixture for the two builds. The policy pins a particular encrypted test backup and PSBT. Generating a new pair changes that input and therefore the image hash. Never publish these inputs or use a personal wallet. If starting fresh, set DAEMON to the absolute path of a verified Bitcoin Core 32.1 host daemon and run once from the project root.

```sh
root=$PWD
work=$(mktemp -d)
fixture="$work/fixture"
mkdir "$fixture"
(cd "$fixture" && python3 "$root/tests/hardware/cp10/prepare.py" --bitcoind "$DAEMON")
```

On the packaging host use Bash, Python 3 with lzma, curl, shasum, tar with xz support, bsdtar, mtools and fsck_msdos or fsck.fat. Match the [recorded versions](../test-results/m4-cp11.md) for byte comparisons. Set root, work and fixture to absolute paths. Put each set of binaries under `$work/programs-a` and `$work/programs-b` respectively.

```sh
set -eu
for i in a b; do
    mkdir "$work/$i"
    (cd "$work/$i" && bash "$root/scripts/cp11/package.sh" \
        "$work/programs-$i" "$work/programs-$i" "$fixture")
done
cmp "$work/a/boot/probe.gz" "$work/b/boot/probe.gz"
cmp "$work/a/corepi-cp10.img" "$work/b/corepi-cp10.img"
```

By default each run fetches pinned inputs independently. For offline packaging, supply a fourth argument pointing to a flat cache of the Bootlin archive, six [firmware files](../../../tests/hardware/cp04/firmware.sha256) and two compressed NLS modules. The [packager](../../../scripts/cp11/package.sh) checks the same SHA-256 pins in both modes. An empty output directory is required.

## Verify independently

Obtain the expected image digest from your separately trusted build A. Never take it from the image being evaluated. Keep the expected policy on the trusted host. For example, after comparing both builds above, verify B against A.

```sh
expected=$(awk '$2=="corepi-cp10.img" {print $1}' "$work/a/local.sha256")
python3 "$root/scripts/cp11/verify.py" "$work/b/corepi-cp10.img" "$expected" "$fixture/policy.json"
```

The reader checks size and digest before it invokes mcopy and bsdtar. It reads the FAT partition at 1 MiB without mounting, checks firmware and boot settings, and compares the archive inventory, binaries, libraries, modules and exact policy to separate local inputs. Only use trusted regular files. Keep the image stationary during verification. Stop on any difference. Compare the runtime manifest, archive.txt, gzip and image hashes in that order to locate the first difference. Do not update pins to silence a failure.
