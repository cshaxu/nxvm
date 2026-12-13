# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S146 closed. S147 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S146 [Refresh ownership](../etc/evidence/t594-s146-refresh.md). |
| Qualification | S146 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s146-refresh.json). |
| Artifacts | PC b732ce889, MyNES cac0a8b1c, MyRaidenII f5081d9c7. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S147, single executor and reviewer |
| Admission And Approval | Standing owner approval for shared optimizations, release and atomic delivery and automatic S closure. |
| Objective | Attribute DeskPro pre-boot costs to CPU, memory, HOLD, refresh, DMA and device calls. Select next measured change. |
| Non-goals | No shipping source, ABI, timing, media, speed or release changes. |
| Reference Baseline | 58f918488 and [S146](../etc/evidence/t594-s146-refresh.md). |
| Candidate Proposal | T594 S147 DeskPro CPU and bus interaction costs. |
| Files And ABI Surface | NXVM records and task-local research copies of X86 Core and Board paths. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. No exceptions. |
| Verification | Private dual-width Release comparisons before feedback, matched guest progress, callback sweep, standard-speed boot sector and private controls, documentation and LF gates. |
| Expected Markers | Same PC, tick and sampled checkpoints, cost and interaction ranks. |
| Asset Needs | DOS Setup overlays, original build inputs, hidden integration fixtures. |
| Reporting Requirements | Executor owns build/t594-s147, 3 GiB, 120 min, inspect at 240 s idle, hidden processes. |
| Stop Conditions | Stale input, invalid callback assumptions, unreviewed public change or output differences. |
| Exit Criteria | Verify attribution, matched work and next candidate. Review, clean, commit and push. |
| Original Owner Request | Prioritize systematic x86 latency and cumulative simplifications. Standard speed only for any Machine comparisons. |
| Similar-Issue Sweep | Deadline selection, arbitration, before and after device calls, external and internal invalidations. |
