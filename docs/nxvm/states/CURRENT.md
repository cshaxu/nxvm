# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S149 closed. S150 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S149 [Timing data flow](../etc/evidence/t594-s149-costs.md). |
| Qualification | S148 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s148-pages.json). |
| Artifacts | PC 5cd6057a5, MyNES ee812ed7b, MyRaidenII 47cde4e9b. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S150, single executor and reviewer |
| Admission And Approval | Standing owner approval for shared optimizations, release and atomic delivery and automatic S closure. |
| Objective | Fuse legacy arithmetic timing into primary classification, eliminating redundant attempts without changing costs or observation. |
| Non-goals | No new interface, guest timing model, media or speed changes. |
| Reference Baseline | dde3ae821 and [S149](../etc/evidence/t594-s149-costs.md). |
| Candidate Proposal | T594 S150 legacy primary arithmetic. |
| Files And ABI Surface | Shared X86 Core CPU timing selection, model, private header and manifest, records and sixteen receivers. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. No exceptions. |
| Verification | Private dual-width Release comparisons before feedback, matched guest progress, S149 synthetic differential identity and profile sweep, both release widths, full unit and integration, standard-speed Setup, documentation and LF gates. |
| Expected Markers | Same checkpoints, unchanged arithmetic tuples, no duplicate classifier, passing suites, verified PE pairs. |
| Asset Needs | DOS Setup overlays, original build inputs, hidden integration fixtures. |
| Reporting Requirements | Executor owns build/t594-s150, 6 GiB, 240 min, inspect at 240 s idle, hidden processes. |
| Stop Conditions | Stale input, timing disagreement, unreviewed public change or output differences. |
| Exit Criteria | Verify ownership, matched guest work and receivers. Review, clean, commit and push. |
| Original Owner Request | Prioritize systematic x86 latency and cumulative simplifications. Standard speed only for any Machine comparisons. |
| Similar-Issue Sweep | Intel and NEC profile dispatch, form, origin, prefixes, effective address, fallback and restart. |
