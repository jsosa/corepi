# Changelog

## Unreleased

### 0.1.0-alpha.1
- Move the signer to src/, the OS inputs to os/ and the versioned builders to build/. Preserve the pinned CP-10 regtest behavior and previous checkpoint entry points.
- Package Card A with corepi.gz and its matching config.txt. [Rehearse two builds](docs/test-results/alpha-1.md) and [stage checksums for offline signing](docs/releases.md). No release published.

### Earlier research
- Record CP-10 acceptance and [two byte-identical CP-11 regtest images](docs/test-results/m4-cp11.md). Fix FAT serial, timestamps and locale for CP-10 packaging and add an independent image reader.
- Record CP-09 acceptance and add CP-10 regtest review of two recipients, verified change, fees and wallet debit. [Host and ARM checks passed](docs/test-results/m3-cp10.md). [Pi export verified](tests/hardware/cp10-pi-zero-2026-12-16.md) with unchanged inputs and a 10,000 sat fee.
- The Pi Zero operator confirmed CP-09 cancellation, idle timeout, short-press protection and wrong-code recovery. The joystick was responsive and the recipient address was easy to read.
- [CP-09 on Pi Zero](tests/hardware/cp09-pi-zero-2026-12-16.md) displayed upright text with the joystick on the left and reported a successful signed export and wallet unload. An independent Core node verified the transaction and 10,000 sat fee.
- Record CP-08 acceptance and add a rotated CP-09 regtest interface with joystick calibration, transaction review, masked test code entry and hold-to-sign.
- Record CP-07 acceptance and add the CP-08 one-input regtest signing probe and independent host verifier. [ARM emulation passed](docs/test-results/m2-cp08.md), including rejection of an existing output, changed PSBT and swapped wallet. [Pi signing and independent verification passed](tests/hardware/cp08-pi-zero-2026-12-16.md). The post-signing cold boot reported zero wallets.
- [CP-07 passed on the Pi Zero](tests/hardware/cp07-files-pi-zero-2026-12-15.md). After reinsertion the probe verified the synced CP07.OK receipt and both unchanged dummy inputs.
- Replace the CP-07 raw sector test after a physical write-count failure. Card B now takes two files on a single FAT volume and exports a new CP07.OK receipt. [Six emulator cases passed](docs/test-results/m2-cp07-files.md).
- Adopt the two-card prototype design. [QEMU verified](docs/test-results/m2-cp07-shared.md) a single 512-byte test receipt on B2 and rejected three altered images. The [physical counter check failed](tests/hardware/cp07-shared-failure.md).
- Record CP-06 acceptance and add a two-card CP-07 rehearsal with a synthetic read-only import. [Pi Zero](tests/hardware/cp07-pi-zero-2026-12-15.md) passed both 64 KiB imports and unmounts with zero reported writes. [QEMU](docs/test-results/m2-cp07.md) passed both rounds and rejected altered data.
- Record CP-05 acceptance and add a wallet-disabled CP-06 probe for RAM dependencies and RPC after boot-card removal. [QEMU passed](docs/test-results/m2-cp06.md) with no card and with controlled ejection. [Pi Zero hardware passed](tests/hardware/cp06-pi-zero-2026-12-15.md) with three successful RPC calls after removal and a clean shutdown.
- Record [CP-05 physical results](tests/hardware/cp05-pi-zero-2026-12-15.md). The Pi restored the encrypted wallet in 304 ms and signed 50 inputs in 1,667 ms. The verifier accepted all three cases.
- Record CP-04 acceptance and add a disposable two-node CP-05 benchmark for encrypted restore, unlock and signing on regtest.
- Add an opt-in Waveshare 240×240 SPI HAT report for CP-04 after a physical blank-screen report. [Physical boot passed](tests/hardware/cp04-pi-zero-2026-12-15.md) with 966 ms Core startup and 48,068 KiB peak daemon RSS through readiness. Wallets were disabled.
- Add the CP-04 Pi Zero v1.3 regtest boot probe, QEMU boot check and local Raspberry Pi Imager packaging.
- Record maintainer acceptance of M0 and add the CP-03 ARMv6 cross-build and emulator checks.
- Cross-build wallet-enabled Core 32.1 and CLI. Both stripped ARMv6KZ executables passed [QEMU ARM1176 version checks](docs/test-results/m1-armv6.md). No hardware tests performed.
- Verify the Bitcoin Core 32.1 source and host archives against eight release signatures. Document ARMv6 toolchain constraints and [M0 host results](docs/test-results/m0-32.1.md).
- Isolate the version probe, create private per-node configs and request PSBT v0 explicitly. All 13 unit tests and two macOS regtest runs passed. Ubuntu 24.04 CI also passed unit and integration tests. M0 awaits review.

## Earlier development
- Initialise corepi from starter files. Repository-local task tracking, MIT licence and development/security guidance. No firmware or hardware tests yet.
- Add M0 isolated host regtest harness, fixture validation and RPC unit tests, host CI and manually gated integration workflow. Twelve local unit tests pass; actual Bitcoin Core execution blocked by missing verified binary.
- Re-import and verify complete Git bundle, rerun 12 host unit tests and syntax compilation, record blocked 32.1 archive/signature retrieval and integration startup. Preserve original commits and main; M0 still blocked, no M1 work.
