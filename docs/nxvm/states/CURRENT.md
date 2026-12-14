# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S151 closed. S152 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S151 [Control transfer preview](../etc/evidence/t594-s151-preview.md). |
| Qualification | S150 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s150-primary.json). |
| Artifacts | PC 28c47282d, MyNES 58a12936b, MyRaidenII 18be3e2a4. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S152, single executor and reviewer |
| Admission And Approval | Standing owner approval for shared optimizations, release and atomic delivery and automatic S closure. |
| Objective | Borrow complete retained instruction bytes in control preview. Preserve refill, bus observation and all guest timing. |
| Non-goals | No new interface, guest timing model, media or speed changes. |
| Reference Baseline | e2660fb76 and [S151](../etc/evidence/t594-s151-preview.md). |
| Candidate Proposal | T594 S152 borrow complete target bytes. |
| Files And ABI Surface | Shared X86 Core CPU instructions, execution bus smoke and manifests, records and sixteen receivers. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. Owner revision during release: x64 only for performance and integration. |
| Verification | Retain completed pre-feedback checks and both training sets. Build and publish both widths, run both unit suites, x64 integration and six standard-speed x64 release comparisons per proposal. Check documentation and LF. |
| Expected Markers | Same checkpoints, unchanged read digests, retained and partial semantics, passing suites, verified PE pairs. |
| Asset Needs | DOS Setup overlays, original build inputs, hidden integration fixtures. |
| Reporting Requirements | Executor owns build/t594-s152, 6 GiB, 240 min, inspect at 240 s idle, hidden processes. |
| Stop Conditions | Stale input, timing disagreement, unreviewed public change or output differences. |
| Exit Criteria | Verify ownership, matched guest work and receivers. Review, clean, commit and push. |
| Original Owner Request | Prioritize systematic x86 latency and cumulative simplifications. Standard speed only for any Machine comparisons. |
| Similar-Issue Sweep | Ordinary and preview fetch, branch mismatch, CS, paging, writes, exceptions, V30 emulation. |
