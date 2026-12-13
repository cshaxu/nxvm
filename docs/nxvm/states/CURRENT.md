# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S115 closed. S116 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S115 [Idle arbitration](../etc/evidence/t594-s115-idle.md). S109 Enter readiness unresolved. |
| Qualification | S115 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s115-idle.json). |
| Artifacts | PC 42a28d2f1, MyNES 2ba0ac199, MyRaidenII b899dceca. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S116, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Distinguish visible Setup from keyboard readiness on My5170 and MyDeskPro386. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 28395f9c9 and [S115](../etc/evidence/t594-s115-idle.md). |
| Candidate Proposal | T594 S116 Setup readiness. |
| Files And ABI Surface | NXVM packet, evidence, history and proposal only. No ABI or production changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden standard-speed Console launches with original BIOS and private media, trace keyboard delivery and guest execution. Documentation and LF gates. |
| Expected Markers | Stable welcome, Enter delivery or first point of divergence, guest progress evidence, speed asserted. |
| Asset Needs | Existing BYOB and deployment roots. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s116, 512 MiB scratch, 120 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Compare both AT machines, the XT control and guest event and screen paths. |
