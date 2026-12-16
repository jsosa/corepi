# Security policy (draft)

Experimental software only. Do not use real funds. The air gap does not prevent malicious signature exfiltration, compromised builds, malicious PSBTs or SD/filesystem attacks. A trusted upstream library does not secure calling code or the OS.

Do not publish seed material, wallet files, passphrases, private descriptors, real PSBTs or real addresses/logs. Report sensitive issues privately via GitHub private vulnerability reporting if enabled; otherwise request a private channel without including sensitive details. No security audit has been performed.

Release gate: reproducible or independently verified builds, hardware tests, security review by a qualified independent human, recovery tests and resolution of critical findings. Never equate an AI review with an independent audit.

## Review materials

See the [threat model and unresolved risks](docs/cp12-threat-model.md), [review brief](docs/cp12-review.md) and [host recovery test record](docs/test-results/m4-cp12.md). Independent human review remains pending.

## Shared-card prototype

The [two-card design](docs/decisions/0003-shared-card.md) exposes the
encrypted backup to any computer that handles Card B. Bitcoin Core
[protects private keys but leaves public keys and transaction metadata visible](https://github.com/bitcoin/bitcoin/blob/v32.1/doc/managing-wallets.md#wallet-passphrase).
A copied backup permits offline passphrase guesses. An attacker can also
replace files or the entire filesystem. Keep an independent backup offline, use a strong
unique passphrase and never enter it on the coordinator. Treat filesystem
metadata, file contents and any identifiers on B as untrusted.

The CP-07 probe accepts only the two exact public placeholders.
Both inputs are read on a read-only mount and checked again before
creating a new receipt. The whole volume is writable during that step.
FAT updates metadata. Exclusive file creation prevents normal overwrites
but cannot protect against corrupt filesystems, hostile controllers or
power loss. Firmware and filesystem code process removable media before
file validation. Never use real wallet media.

CP-08 uses a public test passphrase. Assume anyone can spend the disposable
regtest coins. Booting the probe and supplying its exact pair triggers
automatic signing without interactive review. Never adapt this flow to
user wallets. Card A pins the encrypted backup digest and transaction
fixture. Core restores the backup in RAM and relocks and unloads before
export. Unloading does not scrub RAM. Power off after testing. The same
shared-volume risks apply when creating signed.psbt. Only the independent
host test checks the final transaction against the generated chain.

CP-09 uses a four-digit public regtest fixture only. The UI masks entered
digits and clears its entry buffer. Cursor movements remain visible and
RPC and Core may retain copies in RAM. The two-second hold authorizes one
attempt after both review screens. Cancel and inactivity stop interactive
review and entry before signing. They cannot reverse a submitted signature.
Use only the physical artifact. The separate automated test program has
simulated input and must never be installed on a device.

CP-10 trusts Card A and the local regtest fixture generator. The generator
checks two mature 50 BTC outputs with gettxout and pins their outpoints,
funding address, expected outputs and exact PSBT. The Pi has no chain
history to prove unspentness. It requires matching witness UTXOs, checks
wallet ownership and internal change through Core, and calculates in
integer satoshis. Only a single trusted change destination is allowed.
A fee above 10,000 sat stops this fixture. That ceiling is specific to
the test. An altered Card B normally fails the exact pair check before
transaction decoding. A matching pair still needs review and a hold.
An attacker who controls the boot card could replace code and policy.
