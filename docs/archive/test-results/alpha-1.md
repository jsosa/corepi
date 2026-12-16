# ALPHA-01 · v0.1.0-alpha.1 build rehearsal

This is a local unsigned development candidate for the CP-10 fixture. The Pi has not been physically booted with the renamed file. CP-12 independent human review remains open.

## Build and behavior

The [first pair of clean ARM builds](https://github.com/jsosa/corepi/actions/runs/49927316468) at 7531dda compiled both Core programs and the physical frontend on separate Ubuntu runners. Each matched the [CP-11 executable pins](../../../config/runtime.sha256). The C entry point and C++ signer retain the same compilation boundary. See [versions](../../../config/versions.toml), [toolchain](../../../build/toolchain.sh), [Core flags](../../../build/bitcoin-core.sh) and [frontend flags](../../../build/compile.sh).

The [integrated rehearsal](https://github.com/jsosa/corepi/actions/runs/49927909791) at 743a992 exercises the physical LCD refusal under headless QEMU, then uses the separate scripted build for signing and refusal tests. The simulated input executable is excluded from physical packages.

## Local reproduction

macOS 26.7.3, Python 3.12.13, mtools 4.0.50, bsdtar 3.5.3 and the [CP-11 cache and original disposable fixture](m4-cp11.md). For an independent build use the [Linux instructions](../../building.md) with your own disposable pair. Use new output directories each time.

```sh
set -eu
make test
python3 tests/integration/regtest.py --bitcoind "$PWD/build-output/cp10/bitcoind"
work="$PWD/build-output/alpha"
for i in a b; do
    gh run download 49927316468 -n "physical-$i" -D "$work/physical-$i"
    shasum -a 256 "$work/physical-$i/"*
done
make candidate OUT="$work/verified" PROGRAMS_A="$work/physical-a" \
  PROGRAMS_B="$work/physical-b" FIXTURE="$PWD/build-output/cp10" \
  CACHE="$PWD/build-output/cp11/cache"
cmp "$work/verified/a/image/waveshare13/corepi.gz" build-output/cp10/boot/probe.gz
```

The 30 unit tests and both native UI simulations passed. The host integration restored an encrypted disposable wallet, rejected the wrong code, locked signing and malformed data, and independently verified signing. The moved CP-10 fixture generator also passed via its original path. A temporary repository with no remote rejected an absent tag before building and staged files with a matching test tag using make release. No project tag, signing key or publication was involved.

## Expected differences

For this local fixture the archive SHA-256 remains `19f1354e259a08814c6a732efd5683f6e3aaed4ea0d13b10209c7425af07c8ac`. The complete image SHA-256 is `bec0f15663324ce629f90d43a4cc1ad710ccc5729bf17a214ad246fd4f88809b`. The FAT filename and boot configuration now reference corepi.gz. A new transaction changes the embedded policy and both hashes. No new signing capability or change to Card B is implied.
