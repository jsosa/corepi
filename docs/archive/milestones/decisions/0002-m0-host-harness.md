# ADR 0002: M0 host harness and upstream provenance

Status: proposed for human review after two passing macOS arm64 integration runs.

Pin Bitcoin Core 32.1 for M0. See [signature, checksum and test evidence](../../test-results/m0-32.1.md). This selection does not establish ARMv6 support. Explicitly request PSBT v0 so Core exposes the unsigned transaction before and after signing.

References:
- https://bitcoincore.org/en/releases/32.1/
- https://bitcoincore.org/en/download/
- https://bitcoincore.org/en/doc/32.0.0/rpc/

The harness uses Python standard library only for test orchestration (not target UI or wallet cryptography). Three freshly created datadirs: wallet creator, restored signer, coordinator (watch-only and disposable mining wallets). Every node is regtest with P2P disabled, cookie-authenticated loopback HTTP. The creator stops before the other nodes start. Only the coordinator explicitly submits known fixture transactions to its own regtest mempool. Test secrets generated in memory; no external endpoint, existing wallet, arbitrary PSBT, logging or persistent artifacts accepted. The caller must provide a verified local executable; checking its reported version is not authenticity verification.

Manual CI dispatch requires a digest independently authenticated from upstream release signatures; the workflow checks the downloaded archive against this digest but does not itself establish signature trust. Automatic CI runs unit tests on push/PR without downloading Core. Physical tests remain outstanding. ARMv6 build/release workflows are deliberately postponed to M1/M4.
