# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S109 closed. S110 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S109 [Standard setup comparison](../etc/evidence/t594-s109-stable.md). My5170 and DeskPro Enter response unresolved. |
| Qualification | S108 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s108-pit.json). |
| Artifacts | PC 61caa94af, MyNES e3722b155, MyRaidenII fa1835204. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S110, single executor and reviewer |
| Admission And Approval | Standing optimization research, no exceptions. |
| Objective | Locate the x86 cost and test whether hot instruction layout changed. |
| Non-goals | No production, build, media or speed changes. |
| Reference Baseline | f669bac05 S109 receipts for b518a2c46 and a287ba9bc. |
| Candidate Proposal | T594 S110 paired phase attribution. |
| Files And ABI Surface | NXVM documentation only, no ABI change. |
| Applicable Rules | Guide, execution, source policy, contributing and documentation. |
| Verification | Verify hashes against S109 and compare symbol positions, code lengths and cycle deltas. |
| Expected Markers | First KB, detection and complete prompt. |
| Asset Needs | Existing tracked PE files only. |
| Reporting Requirements | Executor owns build/t594-s110, 64 MiB, 120 seconds per inspection, inspect idle at 30 seconds. |
| Stop Conditions | Hash mismatch or missing code evidence. |
| Exit Criteria | Identify affected stages, record limits and next discriminating experiment, clean and push. |
| Original Owner Request | Improve actual x86 efficiency, standard only. |
| Similar-Issue Sweep | Both widths and all three installers. |
