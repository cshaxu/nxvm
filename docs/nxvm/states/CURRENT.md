# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S123 closed. S124 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S123 [DeskPro attribution](../etc/evidence/t594-s123-phases.md). |
| Qualification | S122 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s122-pit.json). |
| Artifacts | PC 13460dfb0, MyNES 9aa770c2a, MyRaidenII ffef29722. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S124, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Move control timing work to actual consumers. Compare S123 early test, baseline and dispatch alternative before qualification. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 34fb489b8 and [S123](../etc/evidence/t594-s123-phases.md). |
| Candidate Proposal | T594 S124 Control timing ownership. |
| Files And ABI Surface | Private timing model and manifest if selected, NXVM records and all 16 artifacts. No ABI changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden dual-width Machine probes, standard speed only, no PGO on profiled units. Check aligned guest work and distinguish sampled frames. If retained, both cached release graphs, full unit and serial integration, PE and asset verification. Documentation and LF gates. |
| Expected Markers | Aligned boot PC, steps, guest ticks, host cycles and matching receipt hashes. |
| Asset Needs | Hashed private DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s124, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Compare direct and indirect control, far returns, interrupts, stack and LOOP timing. No BIOS shortcuts. |
