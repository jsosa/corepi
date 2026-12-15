# ADR 0001: Unmodified Bitcoin Core and repo-local tracking

Status: adopted for prototype.

Use upstream bitcoind and native wallet RPCs (libsecp256k1 via Core), not custom wallet crypto or BIP39. Keep task status in TASKS.md and acceptance criteria in ROADMAP.md. Host integration precedes ARMv6 build, RAM-resident OS, SD swaps and LCD/UI. Production runtime must not use swap or external networking. The original separate-card decision is superseded by [ADR 0003](0003-shared-card.md). Keep an independent backup offline. Store working wallet files only in RAM. No proof of hardware feasibility or production security yet.
