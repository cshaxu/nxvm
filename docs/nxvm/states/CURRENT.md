# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S128 closed. S129 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S128 [Bounded EGA deadlines](../etc/evidence/t594-s128-dots.md). |
| Qualification | S128 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s128-dots.json). |
| Artifacts | PC e4eb1a184, MyNES ed983187b, MyRaidenII acac49e72. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S129, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Compare serial and concurrent DeskPro launches and investigate repeated CPU work. Select a safe shared simplification. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | e1283de2c and [S128](../etc/evidence/t594-s128-dots.md). |
| Candidate Proposal | T594 S129 Boot variance and remaining CPU cost. |
| Files And ABI Surface | NXVM records and transient instrumentation. No production or ABI change. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden dual-width Machine probes, standard speed only, no PGO on profiled units. Check aligned guest work and distinguish sampled frames. Compare equal-work checkpoints and check launch order against S128. Documentation and LF gates. |
| Expected Markers | Aligned boot PC, steps, guest ticks, host cycles and matching receipt hashes. |
| Asset Needs | Hashed private DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s129, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Audit hot paths against prior decisions, preserve observable service order. No BIOS shortcuts. |
