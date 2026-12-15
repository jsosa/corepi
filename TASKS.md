# Task tracker

Single source of truth. No GitHub Projects or Issues required. Acceptance evidence is specified in ROADMAP.md. Status: Ready / In progress / Review / Hardware test / Blocked / Done. Only mark Done after evidence and review.

| ID | Milestone | Status | Next action / evidence |
|---|---|---|---|
| CP-01 | M0 | Blocked | 32.1 official release confirmed; archive and signatures retrieval blocked by DNS; independent verification and ARMv6 feasibility outstanding. See docs/test-results/m0-import-recheck.md. |
| CP-02 | M0 | Blocked | Harness unchanged; 12/12 host unit tests rerun successfully; integration exits 1 before startup (missing verified bitcoind). See docs/test-results/m0-import-recheck.md. |
| CP-03 | M1 | Blocked | Await M0; ARMv6 binary and ABI/build evidence |
| CP-04 | M1 | Blocked | Await CP-03; actual Pi boot and memory data |
| CP-05 | M1 | Blocked | Await CP-04; 1/10/50 input benchmark |
| CP-06 | M2 | Blocked | Await M1; RAM filesystem including modules |
| CP-07 | M2 | Blocked | Await CP-06; safe microSD hot-swap |
| CP-08 | M2 | Blocked | Await CP-07; hardware end-to-end and no persistence |
| CP-09 | M3 | Blocked | Await M2; LCD/buttons/passphrase interface |
| CP-10 | M3 | Blocked | Await M2; review, policy and rejection tests |
| CP-11 | M4 | Blocked | Await M3; independent reproducibility |
| CP-12 | M4 | Blocked | Await M3; human security review and release gate |

Publication: imported complete Git history and both branches; authenticated GitHub creation, push and PR blocked in the recheck environment. No merge or M1 work.
