# Task tracker

Historical status at the transition to alpha. No GitHub Projects or Issues required. Acceptance evidence is specified in ROADMAP.md. Status: Ready / In progress / Review / Hardware test / Blocked / Done. Only mark Done after evidence and review.

| ID | Milestone | Status | Next action / evidence |
|---|---|---|---|
| CP-01 | M0 | Done | Accepted in #1. See [32.1 source, signatures, checksums and ARMv6 constraints](../test-results/m0-32.1.md). Target feasibility remains unproven. |
| CP-02 | M0 | Done | Accepted in #1. See [13 unit tests and two macOS regtests and Linux CI passing](../test-results/m0-32.1.md), including isolation and PSBT v0 changes. |
| CP-03 | M1 | Done | Merged by maintainer in PR #2. [Build, hashes, ELF reports, dependencies and QEMU results](../test-results/m1-armv6.md). Compiler and SDK warnings remain documented. |
| CP-04 | M1 | Done | Merged by maintainer in PR #3.  [Physical Pi Zero v1.3 boot passed](../test-results/hardware/cp04-pi-zero-2026-12-15.md). Review with [build and emulator evidence](../test-results/m1-cp04.md). |
| CP-05 | M1 | Done | [Physical signing passed for 1, 10 and 50 inputs](../test-results/hardware/cp05-pi-zero-2026-12-15.md). Merged by maintainer in PR #4. [Host and QEMU checks](../test-results/m1-cp05.md) passed. |
| CP-06 | M2 | Done | [Physical removal and three RPCs passed](../test-results/hardware/cp06-pi-zero-2026-12-15.md). [QEMU passed](../test-results/m2-cp06.md). Maintainer merged PR #5. |
| CP-07 | M2 | Done | [Physical FAT file test passed](../test-results/hardware/cp07-files-pi-zero-2026-12-15.md) after the [fixed-sector failure](../test-results/hardware/cp07-shared-failure.md). [Host and emulator checks passed](../test-results/m2-cp07-files.md). Maintainer merged PR #6. |
| CP-08 | M2 | Done | [Host and QEMU checks passed](../test-results/m2-cp08.md). [Pi signing and independent verification passed](../test-results/hardware/cp08-pi-zero-2026-12-16.md). Cold boot passed. Merged in PR #7. |
| CP-09 | M3 | Done | [Host and ARM tests passed](../test-results/m3-cp09.md). [Pi controls, review, export and independent verification passed](../test-results/hardware/cp09-pi-zero-2026-12-16.md). Merged in PR #8. |
| CP-10 | M3 | Done | [Host and ARM checks](../test-results/m3-cp10.md) and [Pi export and independent verification](../test-results/hardware/cp10-pi-zero-2026-12-16.md) passed. Merged in PR #9. |
| CP-11 | M4 | Done | [Two clean builds matched byte for byte](../test-results/m4-cp11.md). Merged in PR #10. |
| CP-12 | M4 | Blocked | Independent reviewer and report pending. See draft PR #11. |
| ALPHA-01 | Packaging | Review | [Alpha build evidence](../test-results/alpha-1.md) and [manual release procedure](../../releases.md). No release published. |

M0 reviewed and accepted by the maintainer (PR #1, merge c27ee01).
