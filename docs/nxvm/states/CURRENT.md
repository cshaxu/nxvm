# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S136 closed. S137 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S136 [DeskPro fixed-work attribution](../etc/evidence/t594-s136-attribution.md). |
| Qualification | S135 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s135-timers.json). |
| Artifacts | PC 5d56cb880, MyNES 0efa5cf36, MyRaidenII a0e511740. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S137, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Investigate two access violations in the transferred x86 observer and compare the unmodified timer path. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 31ab8053a and [S136](../etc/evidence/t594-s136-attribution.md). |
| Candidate Proposal | T594 S137 DeskPro private observer failure. |
| Files And ABI Surface | NXVM records and transient instrumentation. No production or ABI change. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Hidden serial Machine controls with verified standard speed. Compare the original harness and single implementation, check termination and state. Documentation and LF gates. |
| Expected Markers | Verified binary, standard speed, bounded first failure location or explicit unresolved scope. |
| Asset Needs | Hashed private DeskPro media and overlay copies. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s137, 4 GiB scratch, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Unexplained trace perturbation, media changes, or missing evidence. |
| Exit Criteria | Review actual diff, evidence, no release for research only, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Audit hot paths against prior decisions, preserve observable service order. No BIOS shortcuts. |
