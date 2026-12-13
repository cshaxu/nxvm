# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S145 closed. S146 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S145 [Scheduler interaction study](../etc/evidence/t594-s145-scheduler.md). |
| Qualification | S144 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s144-keyboard.json). |
| Artifacts | PC 5bb8b2da1, MyNES 26c67ac99, MyRaidenII acf83fcd1. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S146, single executor and reviewer |
| Admission And Approval | Standing owner approval for shared optimizations, release and atomic delivery and automatic S closure. |
| Objective | Remove one-tick refresh splits during granted bus occupation, preserving earlier observable events. |
| Non-goals | No new interface, guest timing model, media or speed changes. |
| Reference Baseline | f5e7184e6 and [S145](../etc/evidence/t594-s145-scheduler.md). |
| Candidate Proposal | T594 S146 refresh ownership and execution. |
| Files And ABI Surface | Shared X86 Core scheduler and X86-NXVM Board deadlines, tests and manifests, redundant D4 callback, records and sixteen receivers. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. No exceptions. |
| Verification | Private dual-width Release comparisons before feedback, matched guest progress, callback sweep, both release widths, full unit and integration, standard-speed Setup, documentation and LF gates. |
| Expected Markers | Same progress and earlier deadline order, fewer idle slices, passing suites, verified PE pairs. |
| Asset Needs | DOS Setup overlays, original build inputs, hidden integration fixtures. |
| Reporting Requirements | Executor owns build/t594-s146, 6 GiB, 240 min, inspect at 240 s idle, hidden processes. |
| Stop Conditions | Stale input, invalid callback assumptions, unreviewed public change or output differences. |
| Exit Criteria | Verify ownership, matched guest work and receivers. Review, clean, commit and push. |
| Original Owner Request | Prioritize systematic x86 latency and cumulative simplifications. Standard speed only for any Machine comparisons. |
| Similar-Issue Sweep | Deadline selection, arbitration, before and after device calls, external and internal invalidations. |
