# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S118 closed. S119 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S118 [Inhibited scan delivery](../etc/evidence/t594-s118-inhibit.md). |
| Qualification | S118 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s118-inhibit.json). |
| Artifacts | PC 08a2a06e1, MyNES 32a23de80, MyRaidenII fd50a310a. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S119, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Measure shared TEST, conditional branch and LOOP work on 8088 and 286. Identify viable simplifications. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 7ce31c243 and [S106](../etc/evidence/t594-s106-setup.md). |
| Candidate Proposal | T594 S119 IBM polling instruction paths. |
| Files And ABI Surface | NXVM packet, evidence, history and proposal only. No ABI or production changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden dual-width non-PGO CPU probes, fixed polling and exit work. No machine speed override. Documentation and LF gates. |
| Expected Markers | Matching reads, steps, final registers and guest clocks. Review exception and IRQ boundaries. |
| Asset Needs | Synthetic instruction streams. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s119, 512 MiB scratch, 120 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Group F6/F7 immediate and register tests, LOOP variants, JCXZ, conditional jumps and prefixes. |
