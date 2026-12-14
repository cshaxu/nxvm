# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S157 closed. S158 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S157 [Register selection](../etc/evidence/t594-s157-decoder.md). |
| Qualification | S154 both widths, 1,435 unit and 48 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s154-level.json). |
| Artifacts | PC ea580eee7, MyNES d8c385a75, MyRaidenII 1fa674b89. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S158. Shared implementation and release. |
| Admission And Approval | Standing owner approval for sequential generic optimizations and all-product release at 74c4353cc. |
| Objective | Qualify the exact S157 R decoder in production and all affected products. |
| Non-goals | No published ABI, firmware, guest timing, media or x86 performance changes. |
| Reference Baseline | 74c4353cc and the [selected source](../etc/evidence/t594-s157-decoder.md). |
| Candidate Proposal | T594 S158 Deploy ModR/M register selection. |
| Files And ABI Surface | NXVM records, X86 Core CPU instructions and manifest, all 16 release binaries. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Verify selected hashes, both widths focused CPU cases before PGO, refresh feedback, cached release all, full units both widths, x64 integrations and serial standard-speed x64 pairs for all six PCs. Documentation and LF gates. |
| Expected Markers | No failed or skipped tests, matching PE identity and stable endpoints. |
| Asset Needs | Published binaries and approved isolated media copies. |
| Reporting Requirements | Hidden build/t594-s158, 8 GiB, 120 minutes, inspect 300 s idle. |
| Stop Conditions | Architectural mismatch, unexplained material loss, or unapproved scope. |
| Exit Criteria | Confirm deployment, review measurements and limitations, clean temporary outputs and verify atomic push. |
| Original Owner Request | Optimize shared x86 execution incrementally, favor structural simplification and measure only x64. |
| Similar-Issue Sweep | Low/high byte aliasing, word and dword destinations, DS/SS, SIB, no-base, address override, MOV CR and 486 AGI. |
