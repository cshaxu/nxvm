# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S154 closed. S155 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S154 [Direct video level](../etc/evidence/t594-s154-level.md). |
| Qualification | S154 both widths, 1,435 unit and 48 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s154-level.json). |
| Artifacts | PC ea580eee7, MyNES d8c385a75, MyRaidenII 1fa674b89. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S155. NXVM research. |
| Admission And Approval | Standing owner approval for sequential generic performance research at 29c5b5a62. |
| Objective | Reconcile duplicated GPR and SIB selection and evaluate the combined decoder under the current x64 policy. |
| Non-goals | No published ABI, production, firmware, guest timing, asset or x86 performance changes. |
| Reference Baseline | 29c5b5a62 and the [prior decoder disposition](../etc/evidence/t594-candidate-disposition.md). |
| Candidate Proposal | T594 S155 Unified ModR/M selection. |
| Files And ABI Surface | NXVM records, private copies of X86 Core CPU and existing CPU fixture. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Compare original and candidate x64 non-feedback CPU outcomes, fetch failures, address and register encodings and instruction timing. Check saved source delta and cost. Documentation and LF gates. |
| Expected Markers | Same architectural and timing digest across fixed work, measured host cycles and source size. |
| Asset Needs | Synthetic CPU inputs only. |
| Reporting Requirements | Hidden build/t594-s155, 1 GiB, 60 minutes, inspect 120 s idle. |
| Stop Conditions | Architectural mismatch, unexplained material loss, or production scope required. |
| Exit Criteria | Select or reject the actual decoder delta, record limits, review and push. |
| Original Owner Request | Optimize shared x86 execution incrementally, favor structural simplification and measure only x64. |
| Similar-Issue Sweep | Low/high byte aliasing, word and dword destinations, DS/SS, SIB, no-base, address override, MOV CR and 486 AGI. |
