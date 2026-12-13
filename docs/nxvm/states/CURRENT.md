# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S125 closed. S126 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S125 [Retirement attribution](../etc/evidence/t594-s125-attribution.md). |
| Qualification | S124 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s124-control.json). |
| Artifacts | PC 61c742754, MyNES d015c16e2, MyRaidenII 408547d37. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S126, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Deliver S125 EGA phase reuse and same-field work reduction. Compare DeskPro Setup in both orders. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 565619601 and [S125](../etc/evidence/t594-s125-attribution.md). |
| Candidate Proposal | T594 S126 EGA field delivery. |
| Files And ABI Surface | X86-NXVM chips/video/video.c and manifest, NXVM records and all 16 artifacts. No ABI changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Match non-PGO S125 source hash. Standard speed only. Both cached release graphs, full unit and serial integration, PE and asset verification. Documentation and LF gates. |
| Expected Markers | IRQ, blink and status contracts, stable Setup and Enter response, matching receipt hashes. |
| Asset Needs | Hashed private DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s126, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, verify all releases, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Check EGA deadline, advancement, diagnostics and status. Preserve CGA/VGA behavior. No BIOS shortcuts. |
