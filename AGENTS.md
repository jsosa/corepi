# Contributing to CorePi

## Scope a change

Read [README](README.md), [ROADMAP](ROADMAP.md), [SECURITY](SECURITY.md) and [VERSION](VERSION) first. State the target version, scope and acceptance criteria before editing. Keep one focused change per branch and pull request. Manage work in the repository without GitHub Issues or Projects.

Use the roadmap for planned capabilities and the [changelog](CHANGELOG.md) for release changes. Update the affected guides and record user-visible, build and security changes under Unreleased. Bump VERSION only when preparing a version through the [release runbook](docs/releases.md). The [archive](docs/archive/README.md) is historical evidence. Preserve failures and leave the old task list frozen.

## Protect the signing boundary

- Target Raspberry Pi Zero v1.3, ARMv6 hard-float, 512 MB RAM with less available at runtime. Keep the runtime minimal. Pin unmodified upstream Bitcoin Core, verify upstream release signatures and record source revisions, licenses, compiler, flags, dependencies, hashes and deviations. Never downgrade to bypass build failures.
- Use Bitcoin Core RPC and its libsecp256k1 for wallet operations and signing. Never implement custom cryptography, seed or key derivation, wallet decryption, PSBT parsing or sighash logic. No secret extraction, embit, libwally, libngu or Bouncy Castle.
- Use disposable regtest fixtures only. Mark public test codes clearly. Keep real funds, wallet backups, credentials, private material, PSBT contents and raw RPC logs out of source control, prompts, CI output and published artifacts. Never put passphrases in argv, environment variables, history, logs or traces.
- Keep RPC cookie-authenticated on loopback with external networking disabled. Disable swap. Keep wallet and data directories in RAM on the device. Only the host harness may use temporary disk directories for disposable data.
- Keep Card A read-only. Never execute removable content. Treat Card B and PSBTs as untrusted. Import from read-only FAT, remove the card for signing and revalidate before export. Preserve both inputs. Exclusively create a new `signed.psbt`, sync, unmount and verify by read-only remount.
- Preserve the alpha's exact fixture checks. Reject malformed or unsupported policies, missing UTXO data, unverified change, ambiguous fees and unexpected sighashes. Verify ownership through Core. Show all recipient addresses and amounts, change, fees and debit before physical approval. Keep the wallet locked outside the approved signing window. Relock and unload before export. Verify the signed transaction against the approved one. Never broadcast automatically.

## Verify and review

Run `make test` and relevant positive and negative regtest cases. Follow the [build guide](docs/building.md) for image changes. Check manifests, toolchain pins, reproducibility and memory use where relevant. Investigate mismatches before changing any pin.

Report exact commands, outcomes, blockers and untested assumptions in the PR. Separate host, CI, emulator and hardware results. Only record physical results supplied by a human. Follow the [hardware evidence guide](tests/hardware/README.md).

Require human review before merge and explicit review of security-sensitive changes. Never auto-merge, tag, sign or publish a release. Keep the independent human security review gate visible. An agent cannot satisfy it.
