# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S111 closed. S112 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S111 [PIT placement](../etc/evidence/t594-s111-placement.md). S110 early x86 cost and S109 Enter response unresolved. |
| Qualification | S108 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s108-pit.json). |
| Artifacts | PC 61caa94af, MyNES e3722b155, MyRaidenII fa1835204. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S112, single executor and reviewer |
| Admission And Approval | Standing optimization mandate. No exceptions. |
| Objective | Isolate early DeskPro firmware cost under standard speed and distinguish work from link effects. |
| Non-goals | No changes to production, ROM, original media, published products or ABI. |
| Reference Baseline | 10b31a9f0 with PIT from b518a2c46 as control. |
| Candidate Proposal | T594 S112, fixed CPU checkpoints with actual machine and board. |
| Files And ABI Surface | Documentation and disposable diagnostics under build/t594-s112. |
| Applicable Rules | Guide, execution, contributing, coding, architecture, source policy and documentation. |
| Verification | Dual-width non-PGO probes, verify standard before start and check PC, tick and PIT counts across arms. |
| Expected Markers | Matched execution checkpoints and thread cycles, media digests preserved. |
| Asset Needs | Cached firmware and disposable DeskPro media copies only. |
| Reporting Requirements | Executor owns scratch, 384 MiB, 150 seconds per probe, inspect idle after 45 seconds, 1800 seconds batch. |
| Stop Conditions | Unsafe asset path, mismatched speed, missing control evidence. |
| Exit Criteria | Report paired results, limits and optimization decision, clean and push. |
| Original Owner Request | Improve x86 efficiency, compare only standard speed. |
| Similar-Issue Sweep | Separate PIT writes from ordinary advances and CPU execution across widths. |
