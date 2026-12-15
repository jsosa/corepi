# Changelog

## Unreleased
- Initialise corepi from starter files. Repository-local task tracking, MIT licence and development/security guidance. No firmware or hardware tests yet.
- Add M0 isolated host regtest harness, fixture validation and RPC unit tests, host CI and manually gated integration workflow. Twelve local unit tests pass; actual Bitcoin Core execution blocked by missing verified binary.
- Re-import and verify complete Git bundle, rerun 12 host unit tests and syntax compilation, record blocked 32.1 archive/signature retrieval and integration startup. Preserve original commits and main; M0 still blocked, no M1 work.
