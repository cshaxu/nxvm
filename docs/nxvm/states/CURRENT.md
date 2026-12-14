# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S150 closed. S151 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S150 [Primary timing](../etc/evidence/t594-s150-primary.md). |
| Qualification | S150 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s150-primary.json). |
| Artifacts | PC 28c47282d, MyNES 58a12936b, MyRaidenII 18be3e2a4. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S151, single executor and reviewer |
| Admission And Approval | Standing owner approval for shared optimizations, release and atomic delivery and automatic S closure. |
| Objective | Separate branch preview fetch, scan and state costs. Verify safe reuse and rank remaining work. |
| Non-goals | No shipping source, ABI, timing, media, speed or release changes. |
| Reference Baseline | eef0d7b1e and [S150](../etc/evidence/t594-s150-primary.md). |
| Candidate Proposal | T594 S151 control transfer preview. |
| Files And ABI Surface | NXVM records and task-local research copies of X86 Core execution and timing paths. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. No exceptions. |
| Verification | Private dual-width Release comparisons before feedback, matched guest progress, timing result comparison, standard-speed boot sector and private controls, documentation and LF gates. |
| Expected Markers | Same PC, tick and sampled checkpoints, cost and interaction ranks. |
| Asset Needs | DOS Setup overlays, original build inputs, hidden integration fixtures. |
| Reporting Requirements | Executor owns build/t594-s151, 3 GiB, 120 min, inspect at 240 s idle, hidden processes. |
| Stop Conditions | Stale input, invalid callback assumptions, unreviewed public change or output differences. |
| Exit Criteria | Verify attribution, matched work and next candidate. Review, clean, commit and push. |
| Original Owner Request | Prioritize systematic x86 latency and cumulative simplifications. Standard speed only for any Machine comparisons. |
| Similar-Issue Sweep | Prefetch range, branch mismatch, segments, paging, writes, faults and interrupts. |
