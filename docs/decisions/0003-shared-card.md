# ADR 0003 · Two physical cards and ordinary files

The maintainer accepted the shared-media risk and requested a single FAT
volume on 2026-12-15. This supersedes the third card in ADR 0001 and the
intermediate two-partition experiment.

A boots the Pi. B carries wallet.dat and input.psbt at the root.
Import from a read-only mount. For export only, revalidate both inputs,
create a new output exclusively, flush it, unmount, restore read-only
protection and verify all three files on reinsertion. Never overwrite an
input or existing output. FAT allocation and directory metadata may change.

The entire volume is writable during export. A corrupt filesystem could
alias data. An online computer can copy the encrypted backup for offline
passphrase guessing, inspect metadata, or replace any file. Keep an
independent offline backup. Treat filesystem and wallet data as untrusted.
Use disposable media and public dummy files for CP-07. CP-08 must still
demonstrate encrypted regtest restore and PSBT signing. No real funds.
