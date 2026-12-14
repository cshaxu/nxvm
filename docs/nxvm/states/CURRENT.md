# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S164 closed. S165 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S164 [WHP feasibility](../etc/evidence/t594-s164-whp.md). |
| Qualification | S163 both widths, 1,435 unit and 48 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s163-clock.json). |
| Artifacts | PC 96ddc6dd7, MyNES a5b9c44b7, MyRaidenII 4182ba3b4. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S165. Shared implementation and qualification. |
| Admission And Approval | Owner request for a hardware core and six PC comparisons, Base and WHP separation at 061cf3e64. Owner added complexity, coupling, duplicate entry and exit cleanup during S165. |
| Objective | Deliver a link-selected portable executor boundary and independent WHP operation. Consolidate software fault and wait exits before extraction. |
| Non-goals | No change to software instruction semantics, time, product selection, firmware, media or x86 performance testing. |
| Reference Baseline | 061cf3e64 and the [release decision](../etc/evidence/t594-s164-whp.md). |
| Candidate Proposal | T594 S165 Base and WHP executor. |
| Files And ABI Surface | NXVM records, Shared Base and WHP sources and tests, existing X86 Core Machine control flow, build registration and release artifacts. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Strict component builds and real WHP x64 execution. Cached 16 software releases, unit both widths and x64 integration. Documentation and LF gates. |
| Expected Markers | Real and protected mode, x87, scalar I/O, halt, reset, cancellation and failure semantics. |
| Asset Needs | Original component test guest. Existing release and integration fixtures unchanged. |
| Reporting Requirements | Hidden build/t594-s165, 8 GiB, 150 minutes, inspect 300 s idle. |
| Stop Conditions | Invalid lifetime, data mismatch, qualification failure or unapproved product behavior. |
| Exit Criteria | Verify independent operation, record limits, review and push. |
| Original Owner Request | Implement hardware CPU and FPU, qualify the PC applications and compare performance in stages. |
| Similar-Issue Sweep | Review software result ownership and control priority. Check port and memory exits, interrupts, pacing, historical ISA and x87 behavior. |
