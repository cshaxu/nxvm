# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S106 study closed. S107 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S106 [DOS setup study](../etc/evidence/t594-s106-setup.md). DeskPro footer and Enter response unresolved. |
| Qualification | S105 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s105-advance.json). |
| Artifacts | PC 9bb6f7579, MyNES 299228bb1, MyRaidenII bf669b809. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S107, single executor and reviewer |
| Admission And Approval | Owner requested faster DOS setup and automatic iteration at 80edcca81. No exceptions. |
| Objective | Eliminate unnecessary PIT output and Board projection invalidations during observation. |
| Non-goals | No firmware shortcuts, pacing change or production delivery in this study. |
| Reference Baseline | 80edcca81 and S106 DeskPro timer latch counts |
| Candidate Proposal | T594 S107, isolate read-only commands before timing mutation. |
| Files And ABI Surface | NXVM records and temporary X86-NXVM PIT candidate, no interface changes. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation and source policy. No asset import or UX change. |
| Verification | Plain GCC both widths, real PIT, Board projection and Core conversion. Compare identical commands, reads, edge and deadline sequence and final state. |
| Expected Markers | Matching observations, fewer recomputations, no lost invalidation on reprogramming. |
| Asset Needs | No media or firmware. |
| Reporting Requirements | Executor owns build/t594-s107, 256 MiB, 300 s per stage, inspect 60 s idle, 1200 s overall. |
| Stop Conditions | Inconsistent output, deadline drift or unexplained substantial regression. |
| Exit Criteria | Select or reject by evidence, archive, clean, review and push. |
| Original Owner Request | Investigate and improve My5160, My5170 and DeskPro386 DOS setup latency. |
| Similar-Issue Sweep | Both PIT personalities, latch, read-back, counter writes, mode, gate, reset and callback edges. |
