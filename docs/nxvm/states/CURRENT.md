# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S147 closed. S148 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S147 [DeskPro execution costs](../etc/evidence/t594-s147-bus.md). |
| Qualification | S146 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s146-refresh.json). |
| Artifacts | PC b732ce889, MyNES cac0a8b1c, MyRaidenII f5081d9c7. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S148, single executor and reviewer |
| Admission And Approval | Standing owner approval for shared optimizations, release and atomic delivery and automatic S closure. |
| Objective | Allow page-local device read proofs with aliases, preserving priority and live callbacks. |
| Non-goals | No new interface, guest timing model, media or speed changes. |
| Reference Baseline | a0de1cb4c and [S147](../etc/evidence/t594-s147-bus.md). |
| Candidate Proposal | T594 S148 page-local device read routing. |
| Files And ABI Surface | Shared X86 Core memory and memory interface implementation, tests and manifests, records and sixteen receivers. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. No exceptions. |
| Verification | Private dual-width Release comparisons before feedback, matched guest progress, callback sweep, both release widths, full unit and integration, standard-speed Setup, documentation and LF gates. |
| Expected Markers | Same checkpoints, fewer general resolutions, correct alias changes, passing suites, verified PE pairs. |
| Asset Needs | DOS Setup overlays, original build inputs, hidden integration fixtures. |
| Reporting Requirements | Executor owns build/t594-s148, 6 GiB, 240 min, inspect at 240 s idle, hidden processes. |
| Stop Conditions | Stale input, invalid callback assumptions, unreviewed public change or output differences. |
| Exit Criteria | Verify ownership, matched guest work and receivers. Review, clean, commit and push. |
| Original Owner Request | Prioritize systematic x86 latency and cumulative simplifications. Standard speed only for any Machine comparisons. |
| Similar-Issue Sweep | CPU, DMA, prefetch and device reads, decode changes, writes, reset and registration. |
