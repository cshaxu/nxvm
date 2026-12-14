# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S159 closed. S160 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S159 [Display stack cost](../etc/evidence/t594-s159-pacing.md). |
| Qualification | S158 both widths, 1,435 unit and 48 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s158-registers.json). |
| Artifacts | PC 6219bfba4, MyNES 3f84da362, MyRaidenII 56fda6009. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S160. Shared implementation and release. |
| Admission And Approval | Standing owner approval for sequential generic optimizations and all-product release at aff3c3343. |
| Objective | Qualify the exact S159 B display gate in production and all affected products. |
| Non-goals | No published ABI, firmware, guest timing, media or x86 performance changes. |
| Reference Baseline | aff3c3343 and the [selected source](../etc/evidence/t594-s159-pacing.md). |
| Candidate Proposal | T594 S160 Defer display snapshot storage. |
| Files And ABI Surface | NXVM records, X86 NXVM Machine display and manifest, all 16 release binaries. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Verify selected hashes, both widths focused display cases, reuse unchanged CPU feedback, cached release all, full units both widths, x64 integrations and serial standard-speed x64 pairs for all six PCs. Documentation and LF gates. |
| Expected Markers | No failed or skipped tests, matching PE identity and stable endpoints. |
| Asset Needs | Published binaries and approved isolated media copies. |
| Reporting Requirements | Hidden build/t594-s160, 8 GiB, 120 minutes, inspect 300 s idle. |
| Stop Conditions | Architectural mismatch, unexplained material loss, or unapproved scope. |
| Exit Criteria | Confirm deployment, review measurements and limitations, clean temporary outputs and verify atomic push. |
| Original Owner Request | Optimize shared x86 execution incrementally, favor structural simplification and measure only x64. |
| Similar-Issue Sweep | Cadence, clock failure, forced capture, generation tracking, cursor changes, frame errors and stack probes. |
