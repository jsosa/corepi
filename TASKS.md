# Task tracker

Single source of truth. No GitHub Projects or Issues required. Acceptance evidence is specified in ROADMAP.md. Status: Ready / In progress / Review / Hardware test / Blocked / Done. Only mark Done after evidence and review.

| ID | Milestone | Status | Next action / evidence |
|---|---|---|---|
| CP-01 | M0 | Done | Accepted in #1. See [32.1 source, signatures, checksums and ARMv6 constraints](docs/test-results/m0-32.1.md). Target feasibility remains unproven. |
| CP-02 | M0 | Done | Accepted in #1. See [13 unit tests and two macOS regtests and Linux CI passing](docs/test-results/m0-32.1.md), including isolation and PSBT v0 changes. |
| CP-03 | M1 | Done | Merged by maintainer in PR #2. [Build, hashes, ELF reports, dependencies and QEMU results](docs/test-results/m1-armv6.md). Compiler and SDK warnings remain documented. |
| CP-04 | M1 | Done | Merged by maintainer in PR #3.  [Physical Pi Zero v1.3 boot passed](tests/hardware/cp04-pi-zero-2026-12-15.md). Review with [build and emulator evidence](docs/test-results/m1-cp04.md). |
| CP-05 | M1 | Done | [Physical signing passed for 1, 10 and 50 inputs](tests/hardware/cp05-pi-zero-2026-12-15.md). Merged by maintainer in PR #4. [Host and QEMU checks](docs/test-results/m1-cp05.md) passed. |
| CP-06 | M2 | Done | [Physical removal and three RPCs passed](tests/hardware/cp06-pi-zero-2026-12-15.md). [QEMU passed](docs/test-results/m2-cp06.md). Maintainer merged PR #5. |
| CP-07 | M2 | Done | [Physical FAT file test passed](tests/hardware/cp07-files-pi-zero-2026-12-15.md) after the [fixed-sector failure](tests/hardware/cp07-shared-failure.md). [Host and emulator checks passed](docs/test-results/m2-cp07-files.md). Maintainer merged PR #6. |
| CP-08 | M2 | Done | [Host and QEMU checks passed](docs/test-results/m2-cp08.md). [Pi signing and independent verification passed](tests/hardware/cp08-pi-zero-2026-12-16.md). Cold boot passed. Merged in PR #7. |
| CP-09 | M3 | Done | [Host and ARM tests passed](docs/test-results/m3-cp09.md). [Pi controls, review, export and independent verification passed](tests/hardware/cp09-pi-zero-2026-12-16.md). Merged in PR #8. |
| CP-10 | M3 | Done | [Host and ARM checks](docs/test-results/m3-cp10.md) and [Pi export and independent verification](tests/hardware/cp10-pi-zero-2026-12-16.md) passed. Merged in PR #9. |
| CP-11 | M4 | Review | [Two clean builds matched byte for byte](docs/test-results/m4-cp11.md). Review the [independent verification instructions](docs/cp11-rebuild.md) and trust assumptions. |
| CP-12 | M4 | Blocked | Await CP-11; human security review and release gate |
| ALPHA-01 | Packaging | In progress | Version the regtest build, preserve CP-10 behavior and stage reproducible artifacts for offline signing. |

M0 reviewed and accepted by the maintainer (PR #1, merge c27ee01).
