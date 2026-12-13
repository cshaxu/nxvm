# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S113 closed. S114 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S113 [Wait lookup](../etc/evidence/t594-s113-wait.md). S109 Enter and S110 release cost unresolved. |
| Qualification | S113 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s113-wait.json). |
| Artifacts | PC bb9ecc5ac, MyNES 0057fbe42, MyRaidenII bbf5aedc5. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S114, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Attribute DeskPro external wait work, measure a safe generic reduction. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | cf597ca0d and [S112](../etc/evidence/t594-s112-firmware.md). |
| Candidate Proposal | T594 S114 wait service cost. |
| Files And ABI Surface | NXVM packet, evidence, history and proposal only. No ABI or production changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden standard-speed DeskPro non-PGO prefix both widths, cycle attribution and matched checkpoints. Documentation and LF gates. |
| Expected Markers | 25 matched S112 rows per run, standard speed asserted. |
| Asset Needs | Existing BYOB and deployment roots. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s114, 512 MiB scratch, 120 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Divergent guest checkpoints, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Examine related arbitration, bus, timing and board paths. |
