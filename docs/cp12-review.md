# CorePi · Independent security review brief

**Decision requested** — Assess the regtest prototype, identify blockers and document residual risks. CP-12 remains open. No release or real-wallet use is proposed.

## Scope and materials

Review the physical Raspberry Pi Zero v1.3 signer, Waveshare 1.3-inch display and the two-card design at `36393709b20eb6e61fd28aaf4135e02e6d5dd4ed`. The handoff adds documentation and a host recovery test. Record the exact handoff revision too. Ask the maintainer to authenticate the revision through a separate channel. The archive contains tracked source and documentation only. Build disposable fixtures locally. Do not request or provide personal wallets, secrets, raw PSBTs, addresses or RPC logs.

The reviewer should be independent of implementation and qualified to assess Bitcoin Core wallet and PSBT behavior, embedded Linux and removable media. Record gaps and bring in another specialist where needed. Establish a private reporting route with the maintainer before sharing sensitive details.

## Suggested sequence

1. Read [security policy](../SECURITY.md), [threat model and open items](cp12-threat-model.md) and [shared-media rationale](decisions/0003-shared-card.md). Challenge the assumptions and record anything missing.
2. [Rebuild and compare](cp11-rebuild.md). Verify the reviewed source, pins, compiler trust and physical init selection independently. Compare the image against a trusted build for the same disposable fixture. Record tool versions and hashes.
3. Trace the boot, import, review, unlock, signing, export and error paths. Check the [policy tests](../tests/cp10_policy.cpp), [controls](../tests/cp09_ui.c), [output pages](../tests/cp10_ui.c) and [host verification](../tests/hardware/cp08/fixture.py). Distinguish rejection by file identity from rejection by transaction policy.
4. Repeat the [host checks and recovery exercise](test-results/m4-cp12.md) in isolation. Review the [ARM evidence](test-results/m3-cp10.md). Record which checks you reran and which results you relied upon.
5. For physical review use the [CP-10 procedure](cp10-policy.md) with matching test files and the physical binary only. Check every output, back navigation, short hold, cancellation, timeout, wrong code and final export. Compare both inputs and verify the returned signature on an independently trusted host. Record whether readback occurred on remount or after reinsertion. If hardware is unavailable, mark those checks untested.
6. Return a signed or otherwise attributable report privately. Provide a sanitized summary for the repository. The maintainer should record findings, decisions and retest evidence before changing [task status](../TASKS.md). Merging the handoff alone cannot close CP-12.

## Report template · unfilled

| Item | Reviewer response |
|---|---|
| Reviewer, affiliation, competence and conflicts | Pending |
| Review dates, source and handoff revisions | Pending |
| Environment, hardware, build digests and provenance | Pending |
| Methods, tests performed, observations and evidence references | Pending |
| Excluded scope and untested assumptions | Pending |
| Disposition of R1–R9 and new findings | Pending |
| Residual risk, blockers and recommendation | Pending |
| Reviewer attribution and date | Pending |

For each finding record an ID, status, affected revision and component, severity with rationale, preconditions, impact, sanitized evidence reference, recommended action, owner, decision, fix revision and independent retest outcome. Record unresolved or disputed findings explicitly. Keep sensitive details in the agreed private channel.
