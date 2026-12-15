# ADR 0003 · Two physical cards for the prototype

The maintainer accepted the shared-media trade-off on 2026-12-15. This
supersedes the separate transaction card in ADR 0001. It leaves the
offline, regtest-only and human review requirements in place.

- A boots the Pi. It never carries coordinator data.
- B1 carries an encrypted backup for read-only import into RAM.
- B2 carries transaction input and a separate output slot. The Pi must
  validate the medium before export, keep B1 protected, sync and verify
  the result, and refuse removal until all files and mounts are closed.

These partitions limit accidental writes by our software. An online host
can read, replace, corrupt or roll back either partition. It can copy the
encrypted wallet for offline passphrase guessing, inspect public keys and
transaction metadata, or provide hostile filesystem and wallet data.
Treat both partitions as untrusted. Keep an independent offline backup.
Never give the coordinator a wallet passphrase. A strong passphrase cannot
authenticate a substituted wallet or transaction.

CP-07 tests the transport with fixed public data. CP-08 must separately
demonstrate encrypted disposable regtest restore and signed PSBT handling.
The synthetic image comparison will not authenticate variable inputs.
Wallet identity, transaction review and export policy require their own
checks before any wider use. No real wallets or funds.
