# CP-03 — headless Bitcoin Core for ARMv6

## Reproduction

Use a disposable Ubuntu 24.04 x86_64 build host with Git, GCC/G++, GNU Make, CMake, curl, file, patch, Python 3, tar and xz. From the project root:

```sh
sudo apt-get update -qq
sudo apt-get install -y --no-install-recommends qemu-user ninja-build
script="$PWD/scripts/build-armv6.sh"
work=$(mktemp -d)
(cd "$work" && bash "$script")
```

The [workflow](../../../.github/workflows/armv6.yml) runs this on GitHub-hosted Linux. The script expects an empty working directory. It leaves the two stripped executables in that directory and writes a build log and readelf reports to `evidence/`. CI uploads only evidence for 30 days. The executable hashes identify a specific run. Reproducible builds are a later milestone.

## Inputs and trust

- Unmodified Bitcoin Core v32.1 source archive, SHA-256 `a5f2f61e32cf7f790641c9ec306a3c88ca7b5a556946956b1f35ffd7e27813f9`. The [M0 record](m0-32.1.md) documents the eight verified signatures on the checksum manifest. The build checks that pinned digest on every run.
- Bootlin [armv6-eabihf glibc stable 2026.08-1](https://toolchains.bootlin.com/downloads/releases/toolchains/armv6-eabihf/tarballs/armv6-eabihf--glibc--stable-2026.08-1.sha256), SHA-256 `b766622e0338afac3cc1ce000f717231b2ea9902544e27ee973be79b79caa814`. The checksum came from Bootlin over HTTPS. This trusts the compiler vendor and its distribution site. No independent toolchain signature verification or compiler bootstrap was performed.
- Core's depends recipes pin Boost 1.91.0-1 (`8a82bd11a720c70923806c36ee5c26dbd2d630c1eaa1d8fad9a7bd5529908a26`) and SQLite 3500400 (`a3db587a1b92ee5ddac2f66b3edb41b26f9c867275782d46c3a088977d6a5b18`). Core supplies libsecp256k1. Host packages and runner images can change.
- [Build script](../../../scripts/build-armv6.sh) uses `-march=armv6 -marm -mfpu=vfp -mfloat-abi=hard` and size optimization. It requests the daemon and CLI with the native wallet enabled. GUI, external signer, IPC, ZMQ and upstream test executables are disabled.

## Scope

QEMU user mode uses the SDK sysroot and the host kernel. It cannot establish that the target OS provides compatible libraries, that every instruction path works, or that the Pi has enough memory. No Pi image, device boot, wallet operation under emulation, memory measurement or hardware benchmark is part of this check.

## Observed results — 2026-12-15

[Run 49620857804](https://github.com/jsosa/corepi/actions/runs/49620857804) on `cd284b4` passed in 5m36s. Both archive checks succeeded. [Build log and ELF excerpts](m1-armv6-build.txt) retain the configuration summary, diagnostics and measurements. The full CI build.log SHA-256 was `3080c7c4030b6d9e9a43e76b7d8cb99234f1b0deba3c4a775bb25484de4e46d1`.

GNU C++ 15.3.0, binutils 2.45.1, CMake 3.31.6, MinSizeRel, C++20, arm-buildroot-linux-gnueabihf. Configuration reported wallet support ON and SQLite 3.50.4. All 320 Ninja steps completed.

| Stripped executable | Bytes | SHA-256 |
|---|---:|---|
| bitcoind | 10,925,980 | `267f111f8c8f80a5ea35070980dcd4d38675cdafb245716b35d98700a161858e` |
| bitcoin-cli | 740,388 | `64558749568b172bf37a0c6a66ee2254d34c58689e1cf6a26e83a5c19e5b0eed` |

Both are little-endian ELF32 ARM PIE, EABI5 hard-float, CPU v6KZ, VFPv2 with VFP register arguments. Both require interpreter `/lib/ld-linux-armhf.so.3`. Direct NEEDED entries were identical: `libatomic.so.1`, `libstdc++.so.6`, `libm.so.6`, `libgcc_s.so.1`, `libc.so.6`, `ld-linux-armhf.so.3`. A target root filesystem must supply compatible versions, including libatomic.

For each executable, `qemu-arm -cpu arm1176 -L "$sysroot" "./$name" -regtest -datadir="$root/regtest" --version` returned 0 and printed v32.1.0 under QEMU 8.2.2. No daemon RPC or signing was exercised by these version probes.

### Items for review

- Bootlin's relocation script returned success despite 38 missing-file diagnostics from sed. The cross-compiler and runtime loader worked for these checks. The SDK as a whole remains unvalidated.
- SQLite emitted two discarded-qualifier warnings. GCC emitted 34 possible uninitialized-use warnings, including repeated UniValue diagnostics. No warning suppression or upstream source modifications were applied. Their significance remains open for review.
- GitHub ran the pinned artifact uploader under Node 24 with a Node 20 deprecation annotation. The evidence download succeeded.
- The next gate requires a real Pi Zero v1.3, an approved runtime and physical measurements. No release or hardware readiness claim.
