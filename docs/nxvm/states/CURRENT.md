# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S162 closed. S163 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S162 [Preview and clocks](../etc/evidence/t594-s162-preview-clock.md). |
| Qualification | S160 both widths, 1,435 unit passed. Initial x64 integration 47/48, unchanged rerun 48/48. [Receipts](../etc/evidence/t594-s160-display.json). |
| Artifacts | PC 92007e38e, MyNES ba1006629, MyRaidenII cd071af81. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S163. Shared implementation and release. |
| Admission And Approval | Standing owner approval for sequential generic optimizations and all-product release at 7f475cac0. |
| Objective | Qualify the exact S162 D clock calculation in production and all affected products. |
| Non-goals | No published ABI, firmware, guest timing, media or x86 performance changes. |
| Reference Baseline | 7f475cac0 and the [selected source](../etc/evidence/t594-s162-preview-clock.md). |
| Candidate Proposal | T594 S163 Simplify rational clock advance. |
| Files And ABI Surface | NXVM records, X86 Core Machine clock and manifest, all 16 release binaries. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Verify selected hashes, both widths focused clock cases, reuse unchanged CPU feedback, cached release all, full units both widths, x64 integrations and serial standard-speed x64 pairs for all six PCs. Documentation and LF gates. |
| Expected Markers | No failed or skipped tests, matching PE identity and stable endpoints. |
| Asset Needs | Published binaries and approved isolated media copies. |
| Reporting Requirements | Hidden build/t594-s163, 8 GiB, 120 minutes, inspect 300 s idle. |
| Stop Conditions | Architectural mismatch, unexplained material loss, or unapproved scope. |
| Exit Criteria | Confirm deployment, review measurements and limitations, clean temporary outputs and verify atomic push. |
| Original Owner Request | Optimize shared x86 execution incrementally, favor structural simplification and measure only x64. |
| Similar-Issue Sweep | Identity, fractional phase, wide conversion, adjacent inverse, scheduler order and PIT. |
