# Roadmap

Status: design only. All implementation issues are open. IDs below are proposed, not GitHub issue numbers. Copy them to GitHub Issues and attach to milestones.

| ID | Milestone | Task | Acceptance evidence |
|---|---|---|---|
| 01 | M0 Feasibility | Pin supported Core release; inspect ARMv6 build requirements and dependencies | Verified source, documented toolchain and feasibility blockers |
| 02 | M0 Feasibility | Host regtest offline RPC harness | Encrypted disposable wallet restored, signed PSBT verified by separate node, wrong passphrase and locked wallet reject |
| 03 | M1 ARMv6 | Build stripped headless bitcoind and CLI | Build log, hashes, binary sizes, ELF architecture/ABI checks, dependencies; emulator smoke test if available |
| 04 | M1 ARMv6 | Boot minimal Linux on real Raspberry Pi Zero v1.3 | Boot log, kernel/OS version, MemTotal, startup and peak memory, no swap, no non-loopback network |
| 05 | M1 ARMv6 | Benchmark native wallet signing on hardware | Restore/unlock timings, 1/10/50-input regtest signing, peak RSS and MemAvailable, no OOM |
| 06 | M2 RAM / SD | RAM-resident OS including modules and runtime libraries | No boot-card mounts or open dependencies; safe unmount/removal; RPC still works |
| 07 | M2 RAM / SD | Single-slot hot-swap | Repeated remove/insert cycles with separate boot/wallet/PSBT cards; read-only wallet import; safe export/unmount; no unexpected writes |
| 08 | M2 RAM / SD | End-to-end hardware signing | Encrypted wallet restored into RAM, unsigned PSBT imported, signed PSBT verified independently, lock/unload and power-cycle tests |
| 09 | M3 UI | LCD/buttons/passphrase interface | No secret logs, complete readable review, explicit approval, cancellation, wrong passphrase and timeout handling |
| 10 | M3 UI | Transaction review and negative tests | Independently verify change and fees, reject malformed/missing data/unexpected policy, compare signed to approved transaction |
| 11 | M4 Release research | Reproducible OS build and independent verification | Two clean builds, matching or explained differing hashes, dependency manifest and instructions |
| 12 | M4 Release research | Threat model and independent human security review | Documented risks and review results; unresolved findings tracked; no production-safety claim |

M0 comes first. Do not begin UI or mainnet use before the hardware feasibility gates. Initial project columns: Backlog, Ready, In progress, Review, Hardware test, Done, Blocked.
