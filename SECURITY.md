# Security policy (draft)

Experimental software only. Do not use real funds. The air gap does not prevent malicious signature exfiltration, compromised builds, malicious PSBTs or SD/filesystem attacks. A trusted upstream library does not secure calling code or the OS.

Do not publish seed material, wallet files, passphrases, private descriptors, real PSBTs or real addresses/logs. Report sensitive issues privately via GitHub private vulnerability reporting if enabled; otherwise request a private channel without including sensitive details. No security audit has been performed.

Release gate: reproducible or independently verified builds, hardware tests, security review by a qualified independent human, recovery tests and resolution of critical findings. Never equate an AI review with an independent audit.

## Shared-card prototype

The [two-card design](docs/decisions/0003-shared-card.md) exposes the
encrypted backup to any computer that handles Card B. Bitcoin Core
[protects private keys but leaves public keys and transaction metadata visible](https://github.com/bitcoin/bitcoin/blob/v32.1/doc/managing-wallets.md#wallet-passphrase).
A copied backup permits offline passphrase guesses. An attacker can also
replace both partitions. Keep an independent backup offline, use a strong
unique passphrase and never enter it on the coordinator. Treat filesystem
metadata, file contents and any identifiers on B as untrusted.

The current transport probe is restricted to an exact public test image.
It contains no signing function. Its read-only flags are local to the Pi.
The image comparison cannot protect against a malicious controller or
guarantee an atomic write on power loss. Never use real wallet media.
