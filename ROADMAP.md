# CorePi roadmap

**v0.1.0-alpha.1 is in review and unreleased.** It supports one generated regtest wallet and transaction per build on the Raspberry Pi Zero v1.3. Use disposable data only. The [changelog](CHANGELOG.md) records changes and [VERSION](VERSION) identifies the current build.

## Current alpha

Trace the Card A image from [source](docs/architecture.md) to [local staging](docs/releases.md). Two clean builds must match with identical tools and provisioning inputs. Keep the existing transaction restrictions, physical review and host verification intact.

[Build evidence](docs/archive/test-results/alpha-1.md) is available. Before tagging, confirm the new boot filename and configuration on the Pi, complete a physical signing run, verify the export on the host and obtain maintainer approval.

## Proposed releases

These are capability targets. Each release depends on review of the previous step. All development remains on disposable regtest data.

| Version | Capability | Acceptance |
|---|---|---|
| v0.1.0-alpha.2 | Reusable Card A | Boot the same verified image across independently generated test sessions. Reject mismatched or unsupported inputs before signing. |
| v0.2.0 | Wallet and PSBT import | Load supported encrypted descriptor backups and PSBTs from a single FAT32 Card B into RAM. Reject ambiguous files and preserve both originals. |
| v0.3.0 | Interactive signing | Replace the public fixture code with on-device passphrase entry. Review every recipient, change output, fee and debit. Verify cancellation, timeout, lock and unload. |
| v0.4.0 | More script types | Document supported scripts and verify each with successful and rejected transactions. Reject unknown scripts. |
| v0.5.0 | Security hardening | Test hostile media, interrupted sessions and recovery. Independently reproduce the build and resolve security findings. |
| v1.0.0 | Stable release | Require a qualified independent human review of the release scope, resolution of critical findings, verified builds, hardware and recovery evidence, and explicit maintainer approval. |

The [independent review handoff](https://github.com/jsosa/corepi/pull/11) is open. No reviewer or report is in place. Reassess the [security boundaries](docs/security.md) before relaxing any fixture restriction. No milestone alone authorizes real funds or publication.

[Prototype milestones and test records](docs/archive/README.md)
