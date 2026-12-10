# M5 T594 - Shared x86 execution architecture and latency

S11 is closed after owner acceptance of release d6550277d.
The owner confirmed noticeably faster DOS startup. T594 remains open.

[Proposal](../proposals/m5-x86-execution-latency.md) ·
[Task history](../history/M5-T594-x86-execution-latency.md) ·
[S11 release receipt](../etc/evidence/t594-s11-core-board-release.json)

## S12 - Qualify provider-opted-in live fetch spans

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S12. |
| Admission And Approval | Owner's standing T594 direction to integrate verified generic reductions incrementally, S10 acceptance at 816680aa9 and S11 acceptance before 07939b73d. The admitted targets are Shared for Core and its test, NXVM for MyOB300 and PC-family delivery, and MyNES and MyRaidenII for receiving artifacts only. No rule or guest-timing exception. |
| Objective | Reuse the existing machine fetch-span path for certified live device mappings and apply it to the MyOB300 System Card. Reduce host reads for equivalent guest fetches. |
| Non-goals | Other device opt-ins, CPU decode/timing changes, new scheduling or cache policies, RTC implementation, Win32 rendering and input changes, guest-media changes. |
| Reference Baseline | S11 accepted source and release d6550277d; closure 07939b73d. Use matched pre-PGO Release options for primary measurements. |
| Candidate Proposal | The S12 row in the linked proposal and linked S10 review's provider capability, guards and tested fallback. |
| Files And ABI Surface | Core machine memory implementation/private provider and memory interface, CPU bus comment, existing memory-device registration fixture and two manifests; MyOB300 card wiring and existing card fixture as needed; release artifacts and task evidence. One optional construction-time callback with ordinary scalar fetch on decline. |
| Applicable Rules | Architecture direction and one routing owner, Lib Types vocabulary, existing build tree reuse, no protected source inputs in Git, one target per P, dual-width qualification and actual diff review. Verify through corpus/dependency gates, receiver builds and tracked diff. |
| Verification | Existing x86-core machine registration and MyOB300 card unit tests both widths, produced-route equivalence and excluded-path tests. Pair fixed-work identical ticks/PC/digest without PGO; measure real DOS boot and first DIR on each width. Qualify PGO release with unit and integration presets on stable Ninja/ccache trees, verify PE width and hashes for all sixteen EXEs. Windows checkpoints are diagnostic and physically observed mouse/RDP remains separate. |
| Expected Markers | CORE-MEMORY-DEVICE:OK, successful MyOB300 card fixture and matching fixed-work guest digest/ticks, DOS prompt and DIR completion, both full qualification results and sixteen coherent artifacts. The one-second T-level DIR target remains open pending measurement. |
| Asset Needs | Approved original firmware/ROM/media under external nxvm-assets, owned diagnostic copies and overlay writes; no user INI, CMOS or external master changes. Scratch build/t594-s12, existing .ninja and .ccache; stop task-owned probes at stage budgets. |
| Reporting Requirements | Confirm planned scope, report focused evidence and boundaries, then record actual lines, hashes, non-PGO and published measurements, receiving results and unverified surfaces. |
| Stop Conditions | Do not deliver a guest semantic mismatch, changed trace/transaction count, repeatable unexplained material regression, failed qualification or incoherent release. Flag a material public-surface or scope expansion. |
| Exit Criteria | One production execution path, positive and negative route proof, same guest work verified, full dual-width qualification and sixteen published artifacts, fixed evidence and reviewed pushed target commits; owner acceptance precedes close. |
| Original Owner Request | Optimize the common x86 execution path in validated increments, retain reductions that preserve behavior, investigate regressions, compare before PGO and publish all sixteen EXEs coherently. |
| Similar-Issue Sweep | Compare all memory-provider read/instruction/cache callbacks and CPU prefetch-span callers. Record why providers other than MyOB300 retain existing behavior, plus boundary and transaction guard results. |

[S10 integrated review](../etc/evidence/t594-s10-execution-latency-review.md)
· [S12 verification evidence](../etc/evidence/t594-s12-live-fetch-spans.md)

## Qualified release awaiting owner acceptance

Both widths passed 716 unit and 48 integration tests. The release receipt
records the sixteen PE identities and matched native DOS receiving. The
one-second first-DIR target is evaluated separately from S12 qualification.

[S12 release receipt](../etc/evidence/t594-s12-live-fetch-release.json)
