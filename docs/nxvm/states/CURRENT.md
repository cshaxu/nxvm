# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S161 closed. S162 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S161 [Shared profiles](../etc/evidence/t594-s161-samples.md). |
| Qualification | S160 both widths, 1,435 unit passed. Initial x64 integration 47/48, unchanged rerun 48/48. [Receipts](../etc/evidence/t594-s160-display.json). |
| Artifacts | PC 92007e38e, MyNES ba1006629, MyRaidenII cd071af81. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S162. NXVM research. |
| Admission And Approval | Standing owner approval for sequential generic performance research at 8dfdb6379. |
| Objective | Select safe reductions in retained instruction preview and clock advance. |
| Non-goals | No published ABI, production, firmware, guest timing, asset or x86 performance changes. |
| Reference Baseline | 8dfdb6379 and the [release decision](../etc/evidence/t594-s161-samples.md). |
| Candidate Proposal | T594 S162 Retained preview and clock arithmetic. |
| Files And ABI Surface | NXVM records, private X86 Core instruction and clock variants, no public changes. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Use no-feedback x64 paired tests, inspect stack placement, compare result and fetch behavior and exact rational phase. Documentation and LF gates. |
| Expected Markers | Equivalent outcomes on retained bytes, refill and failure, exact arithmetic, separated costs. |
| Asset Needs | None. Direct CPU and clock probes only. |
| Reporting Requirements | Hidden build/t594-s162, 2 GiB, 60 minutes, inspect 120 s idle. |
| Stop Conditions | Architectural mismatch, unexplained material loss, or production scope required. |
| Exit Criteria | Decide the next bounded optimization, record limits, review and push. |
| Original Owner Request | Optimize shared x86 execution incrementally, favor structural simplification and measure only x64. |
| Similar-Issue Sweep | Check preview extensions, non-identity phases, reset, wide elapsed inputs and overflow. |
