# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S120 closed. S121 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S120 [Checked short branches](../etc/evidence/t594-s120-loop.md). |
| Qualification | S120 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s120-loop.json). |
| Artifacts | PC fadc619e9, MyNES 607e09bf5, MyRaidenII 0ffd46605. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S121, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Separate DeskPro first KB, boot sector, Setup detection and prompt. Quantify work and select a generic optimization. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | f49090f3e and [S120](../etc/evidence/t594-s120-loop.md). |
| Candidate Proposal | T594 S121 DeskPro stage attribution. |
| Files And ABI Surface | NXVM packet, evidence, history and proposal only. No ABI or production changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden dual-width Machine probes, standard speed only, no PGO on profiled units. Check aligned guest work and distinguish sampled frames. Documentation and LF gates. |
| Expected Markers | Boot PC, frame markers, steps, guest ticks, device activity and host cycle deltas. Separate timing from counts. |
| Asset Needs | Hashed private DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s121, 512 MiB scratch, 120 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Compare memory test, PIT waiting, boot sector and DOS paths. No BIOS shortcuts. |
