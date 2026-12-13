# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S134 closed. S135 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S134 [Shared execution costs](../etc/evidence/t594-s134-service.md). |
| Qualification | S133 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s133-port.json). |
| Artifacts | PC 4d8e87a04, MyNES 737b616a7, MyRaidenII 7c1b7a996. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S135, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Deliver S134 PIT and RTC selection. Compare all three Setup products serially. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 457370727 and [S134](../etc/evidence/t594-s134-service.md). |
| Candidate Proposal | T594 S135 PIT and RTC service. |
| Files And ABI Surface | X86-NXVM chips/pit825x/pit.c, board-base/board_advance.c and manifest, NXVM records and all 16 artifacts. No ABI changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Match S134 candidate hash and verify both timer suites. Standard speed only. Both cached release graphs, full unit and serial integration, PE and asset verification. Documentation and LF gates. |
| Expected Markers | PIT, RTC and board contracts, stable Setup and Enter response, matching receipt hashes. |
| Asset Needs | Hashed private IBM and DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s135, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, verify all releases, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Check gate and timer state, zero conversions, pending loads, output and scheduler boundaries. No BIOS shortcuts. |
