# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S110 closed. S111 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S110 [Boot phases](../etc/evidence/t594-s110-phases.md). S109 Enter response unresolved. |
| Qualification | S108 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s108-pit.json). |
| Artifacts | PC 61caa94af, MyNES e3722b155, MyRaidenII fa1835204. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S111, single executor and reviewer |
| Admission And Approval | Standing performance research approval, no exceptions. |
| Objective | Separate PIT work and function placement on equivalent traces, measure empty calls. |
| Non-goals | No production padding, BIOS or product changes. No whole-guest claim. |
| Reference Baseline | 45c566a1d S110 linked audit and b518a2c46 chip. |
| Candidate Proposal | T594 S111, fixed non-PGO probe. |
| Files And ABI Surface | NXVM documentation and disposable chip harness only, no ABI change. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, source and documentation. |
| Verification | GCC both widths, pin CPU, compare linked addresses and thread cycles, match outcomes. |
| Expected Markers | Edge count, ticks, reads, deadline and final state must agree. |
| Asset Needs | None. |
| Reporting Requirements | Executor owns build/t594-s111, 64 MiB, 180 seconds batch, inspect 30 seconds idle. |
| Stop Conditions | Semantic discrepancy or invalid address pairing. |
| Exit Criteria | Record paired conclusions and limitations, clean and push. |
| Original Owner Request | General x86 efficiency, standard speed only for machine comparisons. |
| Similar-Issue Sweep | Latch-heavy, sparse and guarded sparse advances across both widths. |
