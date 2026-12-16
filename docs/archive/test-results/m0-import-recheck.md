# M0 imported-bundle recheck — 2026-12-15

Scope: re-import existing Git history, rerun host checks, attempt upstream release retrieval and publication. No M1 work. Environment: x86_64 Linux, Python 3.13.5. No `bitcoind`, GitHub CLI or authenticated GitHub connector available in this session. No physical Raspberry Pi connected.

## Git evidence

- `git clone -b m0-regtest-harness /mnt/data/corepi.git.bundle ...`: success.
- `git bundle verify /mnt/data/corepi.git.bundle`: success; complete history with two refs.
- `git fsck --full`: exit 0.
- Original `main`: `62fca4953e12272f89567852a1994bcc5be6b8a2`.
- Original `m0-regtest-harness`: `9915ed04202f59ee47cb7ada71230e52c72e9ad1`.
- Original common root: `e1a7834` (abbreviated). All three original commits preserved. No merge or history rewrite.

## Executed tests

| Command | Observed result |
|---|---|
| `python3 -m unittest discover -s tests -v` | PASS: 12/12 tests; 0.003 seconds |
| `python3 -m compileall -q tests` | PASS: exit 0 |
| `python3 tests/m0_regtest.py --bitcoind /usr/local/bin/bitcoind` | BLOCKED: `FAIL/BLOCKED: FileNotFoundError`, exit 1 |

No Bitcoin Core process started. No test wallet created, restored, unlocked or signed in this recheck. No cryptographic verification or actual signature test passed. No integration failure inside Core observed; no speculative changes made to the harness.

## Upstream release verification

Official [release notes](https://bitcoincore.org/en/releases/32.1/) and [release directory](https://bitcoincore.org/bin/bitcoin-core-32.1/) inspected through public web access. The release listing is not proof of authenticity of a local executable.

Attempted each of the following using `curl -fLsS --proto '=https' --connect-timeout 3 --max-time 4` against that release directory:

| Artifact | Observed result |
|---|---|
| `SHA256SUMS` | exit 6: could not resolve host |
| `SHA256SUMS.asc` | exit 28: DNS resolution timed out |
| `bitcoin-32.1-x86_64-linux-gnu.tar.gz` | exit 6: could not resolve host |

No artifacts obtained. No GPG verification or checksum comparison possible. Do not run an unverified binary. Next authenticated environment must follow [upstream verification instructions](https://bitcoincore.org/en/download/) using independently trusted builder fingerprints; record fingerprints, actual signature results and archive SHA-256. Then run the existing integration harness against the verified executable and record sanitized output and exit status. The existing manually triggered CI job checks an independently approved archive digest; it does not itself authenticate builder keys or signatures.

## Publication

`GIT_TERMINAL_PROMPT=0 timeout 5 git ls-remote https://github.com/jsosa/corepi.git HEAD`: exit 124 (timeout). Repository existence and remote permissions not established. No repository created, pushed branches, or pull request submitted. No GitHub Projects or Issues created. GitHub access must be supplied in an authenticated environment; do not place credentials in files or prompts.

## Decision

CP-01 and CP-02 remain Blocked. No M1 work or merge permitted. This recheck adds documentation only; original tests remain unchanged. No production-safety claim.
