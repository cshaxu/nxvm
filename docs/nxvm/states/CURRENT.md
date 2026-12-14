# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S160 closed. S161 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S160 [Deferred snapshot](../etc/evidence/t594-s160-display.md). |
| Qualification | S160 both widths, 1,435 unit passed. Initial x64 integration 47/48, unchanged rerun 48/48. [Receipts](../etc/evidence/t594-s160-display.json). |
| Artifacts | PC 92007e38e, MyNES ba1006629, MyRaidenII cd071af81. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S161. NXVM research. |
| Admission And Approval | Standing owner approval for sequential generic performance research at 7f475cac0. |
| Objective | Identify remaining high-frequency stack probes and rank actual shared execution work. |
| Non-goals | No published ABI, production, firmware, guest timing, asset or x86 performance changes. |
| Reference Baseline | 7f475cac0 and the [release decision](../etc/evidence/t594-s160-display.md). |
| Candidate Proposal | T594 S161 Shared hot path reassessment. |
| Files And ABI Surface | NXVM records, private analysis of the six releases and temporary hidden probes. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Verify six x64 PE hashes, inspect linked code and attribute execution samples using isolated standard-speed starts. Documentation and LF gates. |
| Expected Markers | Six verified speed settings, sample coverage and linked symbol attribution. |
| Asset Needs | Current PC releases and isolated copies of approved media. |
| Reporting Requirements | Hidden build/t594-s161, 2 GiB, 60 minutes, inspect 120 s idle. |
| Stop Conditions | Architectural mismatch, unexplained material loss, or production scope required. |
| Exit Criteria | Decide the next bounded optimization, record limits, review and push. |
| Original Owner Request | Optimize shared x86 execution incrementally, favor structural simplification and measure only x64. |
| Similar-Issue Sweep | Inspect the shared runner, clock, pacing, deadline, callback and display costs. |
