# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S140 closed. S141 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S140 [EGA geometry delivery](../etc/evidence/t594-s140-geometry.md). |
| Qualification | S140 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s140-geometry.json). |
| Artifacts | PC 4ee3fcd8b, MyNES 6c2193faa, MyRaidenII ed1d0116c. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S141, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Recheck My5170 latency using interleaved affinity and quantify repeatable scheduler interactions. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | d58320701 and [S140](../etc/evidence/t594-s140-geometry.md). |
| Candidate Proposal | T594 S141 Scheduler interaction budget. |
| Files And ABI Surface | NXVM records and transient instrumentation. No production or ABI change. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden serial Setup and Machine controls with verified standard speed. Check phase counts, work and callback observations before selection. Documentation and LF gates. |
| Expected Markers | Aligned boot PC, steps, guest ticks, host cycles and matching receipt hashes. |
| Asset Needs | Hashed private My5170 and DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s141, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Audit hot paths against prior decisions, preserve observable service order. No BIOS shortcuts. |
