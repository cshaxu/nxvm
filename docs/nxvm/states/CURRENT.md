# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S121 closed. S122 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S121 [DeskPro attribution](../etc/evidence/t594-s121-phases.md). |
| Qualification | S120 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s120-loop.json). |
| Artifacts | PC fadc619e9, MyNES 607e09bf5, MyRaidenII 0ffd46605. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S122, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Eliminate zero PIT calls after board clock conversion, preserve device and trace ordering. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 360d64493 and [S121](../etc/evidence/t594-s121-phases.md). |
| Candidate Proposal | T594 S122 PIT delivery. |
| Files And ABI Surface | Shared X86 NXVM board-base advance and manifest, NXVM records, all 16 EXEs by owner. No ABI change. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | S121 dual-width non-PGO checkpoints, focused PIT and board tests, cached full build using retained profiles, unit and serial integration, paired standard-speed DeskPro Setup. Documentation and LF gates. |
| Expected Markers | Unchanged guest clocks, PIT output, deadlines and IRQ behavior. Release PE identity and Setup stability. |
| Asset Needs | private media copies and overlays. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s122, 2 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, 16 verified release identities, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Review both PITs, RTC, keyboard, trace, display and zero-tick semantics. |
