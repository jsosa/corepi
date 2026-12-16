# CorePi

**v0.1.0-alpha.1 · Regtest development build · Unreleased**

CorePi boots a minimal Linux environment on a Raspberry Pi Zero v1.3, loads Bitcoin Core into RAM and uses a Waveshare display and joystick for transaction review. **Use only disposable test data. Never use real wallets or funds.** This alpha is bound to one generated wallet and transaction per build.

| I want to… | Start here |
|---|---|
| Understand Card A | [Architecture](docs/architecture.md) · [PID 1](src/main.c) · [Image assembly](build/package.sh) |
| Build on Linux | [Prerequisites and make targets](docs/building.md) |
| Try the prototype | [Installation](docs/installation.md) · [Controls and verification](docs/usage.md) |
| Prepare a version | [Release runbook](docs/releases.md) · [Version](VERSION) · [Dependency pins](config/versions.toml) |
| Review risks | [Security boundaries](docs/security.md) · [Security policy](SECURITY.md) |

```sh
make test       # Host checks only
make all        # Build a local Card A image and matching disposable data
make candidate  # Compare two clean builds and stage unsigned files locally
```

Generated files live under build-output/alpha. None of these targets writes a card, signs a release or publishes a GitHub Release.

## Goal
Run unmodified upstream Bitcoin Core (`bitcoind`) in a minimal RAM-resident Linux environment. Use its native wallet encryption, key derivation, transaction handling and libsecp256k1 signing. A thin local RPC frontend handles user interaction, not cryptography. No BIP39 implementation, embit, libwally, libngu or Bouncy Castle in the signing stack.

## Proposed workflow
1. Create and encrypt a descriptor wallet on an independent offline Bitcoin Core installation; back it up with native wallet tools.
2. Boot the Pi using a verified OS card. Once all dependencies are in RAM and the card is unmounted, remove it.
3. Copy wallet.dat and input.psbt to a single FAT32 volume on Card B. Mount B read-only on the Pi and import the encrypted backup and unsigned PSBT into RAM. Unmount and remove B.
4. Review inputs, outputs, ownership, change, fees and sighash policy before unlocking or signing. Relock and unload the wallet. Revalidate B before exporting only the approved signed PSBT as a new file. Sync, close, verify and shut down.

This is the target workflow. The [shared-card transport test](docs/cp07-shared.md) uses public dummy files only. An online computer can copy or replace the encrypted wallet on B. Keep an independent offline backup and read the [security trade-off](docs/decisions/0003-shared-card.md).

## Development

Project management is entirely in this repository. No GitHub Projects or Issues are required.
- [Roadmap](ROADMAP.md) and [task tracker](TASKS.md)
- [Agent instructions](AGENTS.md)
- [Hardware test record](docs/hardware-test.md)
- [Security policy](SECURITY.md)

References: [Bitcoin Core offline signing](https://github.com/bitcoin/bitcoin/blob/master/doc/offline-signing-tutorial.md), [memory options](https://github.com/bitcoin/bitcoin/blob/master/doc/reduce-memory.md), [Raspberry Pi RAM-resident boot reference](https://github.com/SeedSigner/seedsigner-os), [Alpine diskless mode](https://wiki.alpinelinux.org/wiki/Diskless_Mode). Pin verified versions and confirm compatibility before building.

## M0 host test (experimental)

Requires Python 3 and an independently verified Bitcoin Core 32.1 executable for your host (tested on macOS arm64). Follow the [upstream verification instructions](https://bitcoincore.org/en/download/) before running it. Never supply a real wallet. The test creates disposable regtest wallets and deletes its working directory on normal exit; interrupted runs may leave test-only files. It never accepts an existing wallet or an external RPC endpoint.

```sh
python3 -m unittest discover -s tests -v
python3 tests/m0_regtest.py --bitcoind /absolute/path/to/verified/bitcoind
```

Optional `--tmp-root /dev/shm` uses RAM on Linux when sufficient space is available. This is a host test, not proof of the final RAM-only runtime. See [M0 evidence](docs/test-results/m0-32.1.md). The fixture is PSBT v0 with one native SegWit input, not a general transaction review implementation. CI runs unit tests on every push/PR; manual integration dispatch needs an independently authenticated archive digest. No mainnet operations or firmware releases are enabled.

## M1 hardware feasibility

[CP-04 boot test](docs/cp04-boot.md) uses a disposable microSD and prints boot and memory measurements. The experimental test image disables wallets. No real funds or wallet media.

[CP-05 signing benchmark](docs/cp05-signing.md) runs automatically from a separate disposable test archive. It creates its own encrypted regtest wallet in RAM. Keep real wallets and funds away from the device.

## M2 RAM boot and removable media

[CP-06 RAM boot](docs/cp06-ram.md) checks a wallet-disabled regtest node after removal of the disposable boot card. Wait for the removal prompt and leave the slot empty.

[CP-07 two-card rehearsal](docs/cp07-rehearsal.md) tests repeated read-only imports of a public dummy file on one spare card. The [shared-card test](docs/cp07-shared.md) adds a synthetic export with the same two cards.

[CP-08 disposable signing](docs/cp08-signing.md) uses the same FAT card with a locally generated encrypted regtest backup and unsigned PSBT. The probe signs only the pinned test pair automatically. The interactive interface follows in M3.

## M3 interactive regtest

[CP-09 controls and review](docs/cp09-interface.md) rotates the display for a left-hand joystick and requires physical confirmation for one disposable test transaction.

[CP-10 transaction review](docs/cp10-policy.md) shows both recipients, verified wallet change, fee and debit before signing a pinned disposable transaction.

## M4 release research

[Rebuild and independently verify the CP-10 OS](docs/cp11-rebuild.md) using two clean ARMv6 builds and one local disposable policy. [Results and dependency hashes](docs/test-results/m4-cp11.md) cover the development image only. Use only disposable regtest data.
