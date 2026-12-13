# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S141 closed. S142 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S141 [Scheduler interaction budget](../etc/evidence/t594-s141-interactions.md). |
| Qualification | S140 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s140-geometry.json). |
| Artifacts | PC 4ee3fcd8b, MyNES 6c2193faa, MyRaidenII ed1d0116c. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S142, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Deliver S141 DMA idle observation selection. Compare all three Setup products serially. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | fd8533586 and [S141](../etc/evidence/t594-s141-interactions.md). |
| Candidate Proposal | T594 S142 DMA idle observation service. |
| Files And ABI Surface | X86-NXVM board-base/dma_bus.c and dma_bus.h, related tests and manifest, NXVM records and all 16 artifacts. No ABI changes. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Match S141 candidate hash and verify DMA suites. Standard speed only. Both cached release graphs, full unit and serial integration, PE and asset verification. Documentation and LF gates. |
| Expected Markers | Cascade, reset and board contracts, stable Setup and Enter response, matching receipt hashes. |
| Asset Needs | Hashed private IBM and DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s142, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, verify all releases, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Check DMA grants, register writes, secondary reset, DRQ, terminal callbacks and scheduler boundaries. No BIOS shortcuts. |
