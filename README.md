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

## How the two cards work

Flash **Card A** with the local build. Remove it when prompted. The Pi runs Bitcoin Core in RAM. On **Card B**, copy the matching `wallet.dat` and `input.psbt` to a single FAT32 volume. No flashing is required for B.

Remove B before reviewing the transaction. After approval, the Pi signs, locks and unloads the wallet, then asks for B to save a new `signed.psbt`. [Verify the result on the host](docs/usage.md#export-and-verify). Any computer handling B can copy the encrypted backup. Use disposable regtest files only.

## Project

[Roadmap](ROADMAP.md) · [Changelog](CHANGELOG.md) · [Contributor guide](AGENTS.md) · [Development archive](docs/archive/README.md)
