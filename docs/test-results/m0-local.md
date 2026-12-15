# M0 local evidence — 2026-12-15

Environment: x86_64 Linux development container, Python 3, no `bitcoind`, `bitcoin-cli` or GitHub CLI installed. No GitHub credential available to this session. No Raspberry Pi connected. Candidate Bitcoin Core 32.1 release and RPC documentation inspected via public web sources; no binary or signatures retrieved. No binary authenticity or ARMv6 feasibility claim.

| Command / check | Result |
|---|---|
| `python3 -m unittest discover -s tests -v` | PASS — 12 tests, fixture validation and RPC response/error handling only |
| `python3 -m compileall -q tests` | PASS — Python syntax/bytecode compilation |
| `python3 tests/m0_regtest.py --bitcoind /usr/local/bin/bitcoind` | BLOCKED — `FAIL/BLOCKED: FileNotFoundError`, exit 1; no Core process or wallet created |
| `curl -IL --max-time 8 https://bitcoincore.org/bin/bitcoin-core-30.0/SHA256SUMS` | BLOCKED — DNS resolution failed; preliminary reachability probe only |
| Attempt to retrieve 32.1 `SHA256SUMS` | BLOCKED — download failed |
| GitHub publication, PR and CI | NOT RUN — no authenticated GitHub connection in this session |
| Physical Pi, memory, SD hot-swap, signed PSBT verification | NOT RUN |

The 12 tests do not exercise Core or libsecp256k1. CP-01 and CP-02 remain blocked until a human verifies a supported upstream release and the integration test passes. Run the integration workflow on the M0 branch or provide a verified local Core binary. Record exact version, verified digest, test command and exit status; report failures without secrets. Do not move to M1 until M0 review. No firmware generated.
