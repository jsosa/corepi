# Security policy

Experimental software only. Do not use real funds. The air gap does not prevent malicious signature exfiltration, compromised builds, malicious PSBTs or SD/filesystem attacks. A trusted upstream library does not secure calling code or the OS.

Do not publish seed material, wallet files, passphrases, private descriptors, real PSBTs or real addresses/logs. Report sensitive issues privately via GitHub private vulnerability reporting if enabled; otherwise request a private channel without including sensitive details. No security audit has been performed.

Release gate: reproducible or independently verified builds, hardware tests, security review by a qualified independent human, recovery tests and resolution of critical findings. Never equate an AI review with an independent audit.

## Shared-card prototype

The [two-card design](docs/archive/milestones/decisions/0003-shared-card.md) exposes the
encrypted backup to any computer that handles Card B. Bitcoin Core
[protects private keys but leaves public keys and transaction metadata visible](https://github.com/bitcoin/bitcoin/blob/v32.1/doc/managing-wallets.md#wallet-passphrase).
A copied backup permits offline passphrase guesses. An attacker can also
replace files or the entire filesystem. Keep an independent backup offline, use a strong
unique passphrase and never enter it on the coordinator. Treat filesystem
metadata, file contents and any identifiers on B as untrusted.

Card B is writable as a whole during export. FAT metadata changes even with exclusive file creation. Revalidation cannot prevent filesystem attacks, malicious controllers or power loss. Firmware and filesystem drivers process media before validation.

## Alpha signing limits

Use only the physical build. Automated test binaries simulate input and must never be installed on hardware. The four-digit code is public. Anyone with the fixture can spend its test coins. Masking digits leaves cursor movement visible. Core and RPC may retain data in RAM after wallet unload. Power off after each test.

Review every output before holding KEY1 for two seconds. Cancellation and inactivity can stop review or code entry. They cannot reverse a submitted signature. Verify the signed transaction independently on the host.

The alpha trusts Card A and the local regtest fixture generator. The generator
checks two mature 50 BTC outputs with gettxout and pins their outpoints,
funding address, expected outputs and exact PSBT. The Pi has no chain
history to prove unspentness. It requires matching witness UTXOs, checks
wallet ownership and internal change through Core, and calculates in
integer satoshis. Only a single trusted change destination is allowed.
A fee above 10,000 sat stops this fixture. That ceiling is specific to
the test. An altered Card B normally fails the exact pair check before
transaction decoding. A matching pair still needs review and a hold.
An attacker who controls the boot card could replace code and policy.
