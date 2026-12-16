# Building CorePi v0.1.0-alpha.1

Use a clean Git checkout on Ubuntu 24.04 x86-64 with Python 3.11+, Git, Bash and GNU Make. Review [upstream input authentication](archive/test-results/m0-32.1.md) and [build assumptions](archive/test-results/m4-cp11.md) first. The host generates disposable regtest data using isolated loopback RPC and temporary disk. Do not supply a real wallet. No step below writes to removable media.

```sh
sudo apt-get update
sudo apt-get install -y build-essential cmake curl file git ninja-build patch python3 \
  qemu-user tar xz-utils mtools dosfstools libarchive-tools libdigest-sha-perl
make all
```

The builds download the checked SDK, source, dependencies and firmware. See [versions](../config/versions.toml), [target](../config/hardware.toml) and [runtime hashes](../config/runtime.sha256). Use a new absolute OUT path for a clean rebuild. Build scripts refuse to reuse populated working directories. The default is build-output/alpha.

| Command | Result inside OUT |
|---|---|
| `make test` | Python unit suite and two compiled UI simulations |
| `make bitcoin` | bitcoin/bitcoind and bitcoin/bitcoin-cli |
| `make corepi` | frontend/programs/init for physical controls |
| `make fixture` | fixture/Card-B, policy.json, review.txt and blocks.json under fixture/ |
| `make image` | Builds prerequisites and creates image/corepi-cp10.img |
| `make all` | Host checks and one complete image |
| `make reproduce` | Two clean builds and a byte comparison using one fixture |
| `make candidate` | Reproduce, independently read the image and stage unsigned versioned files |
| `make release` | Same process with the matching local version tag required |

For example, after make all, reproduce the same transaction with two fresh builds.

```sh
make candidate OUT="$PWD/build-output/check" FIXTURE="$PWD/build-output/alpha/fixture"
```

Use a fresh OUT each time. Without FIXTURE the build generates a new disposable pair. On an existing CP-10 development host, select its ignored fixture directory explicitly. Never mix Card B files from different runs.

## Separate compilation and packaging

For packaging only, use two verified Linux build outputs. Each directory must contain bitcoind, bitcoin-cli and physical init. A Mac needs GNU mtools, bsdtar, Python 3.11+, shasum, a C compiler, Make and Git. Use absolute paths. CACHE is optional and points to a flat directory with the SDK archive, six firmware inputs and two compressed NLS modules. Omit CACHE to download them.

```sh
make candidate OUT="$PWD/build-output/check" \
  PROGRAMS_A="$PWD/build-output/physical-a" PROGRAMS_B="$PWD/build-output/physical-b" \
  FIXTURE="$PWD/build-output/cp10" CACHE="$PWD/build-output/cp11/cache"
```

Separate directories alone cannot establish independent provenance. Verify both build records. The reader checks the whole digest before inspecting the FAT files and initramfs against trusted pins and the local policy. For manual inspection use the SHA-256 from your separately trusted A image.

```sh
python3 build/verify.py --alpha build-output/check/b/image/corepi-cp10.img \
  "$TRUSTED_SHA256" build-output/cp10/policy.json
```

See [installation](installation.md) and [release procedure](releases.md). The source tarball supports make all. Staging requires Git metadata.
