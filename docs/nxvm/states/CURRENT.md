# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S139 closed. S140 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S139 [Deadline selection costs](../etc/evidence/t594-s139-deadlines.md). |
| Qualification | S138 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s138-display.json). |
| Artifacts | PC 5d56cb880, MyNES 0efa5cf36, MyRaidenII a0e511740. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S140, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Deliver S139 EGA geometry selection. Compare all three Setup products serially. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | f5d465878 and [S139](../etc/evidence/t594-s139-deadlines.md). |
| Candidate Proposal | T594 S140 EGA geometry service. |
| Files And ABI Surface | X86-NXVM chips/video/video.c and video.h, related tests and manifest, NXVM records and all 16 artifacts. No ABI changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Match S139 candidate hash and verify video suites. Standard speed only. Both cached release graphs, full unit and serial integration, PE and asset verification. Documentation and LF gates. |
| Expected Markers | Mode, reset and board contracts, stable Setup and Enter response, matching receipt hashes. |
| Asset Needs | Hashed private IBM and DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s140, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, verify all releases, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Check geometry, register writes, sequencer reset, IRQ, output and scheduler boundaries. No BIOS shortcuts. |
