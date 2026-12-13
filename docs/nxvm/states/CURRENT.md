# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S126 closed. S127 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S126 [EGA field delivery](../etc/evidence/t594-s126-ega.md). |
| Qualification | S126 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s126-ega.json). |
| Artifacts | PC f32f62d5a, MyNES a23290d2f, MyRaidenII 786ed2ace. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S127, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Attribute individual deadline costs and investigate the x86 DeskPro difference on matched work. Select a safe shared simplification. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 283a24ef8 and [S126](../etc/evidence/t594-s126-ega.md). |
| Candidate Proposal | T594 S127 Deadline provider costs. |
| Files And ABI Surface | NXVM records and transient instrumentation. No production or ABI change. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden dual-width Machine probes, standard speed only, no PGO on profiled units. Check aligned guest work and distinguish sampled frames. Match S124 boot endpoint, compare raw and calibrated samples. Documentation and LF gates. |
| Expected Markers | Aligned boot PC, steps, guest ticks, host cycles and matching receipt hashes. |
| Asset Needs | Hashed private DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s127, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Audit hot paths against prior decisions, preserve observable service order. No BIOS shortcuts. |
