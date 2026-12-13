# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S116 closed. S117 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S116 [Setup input attribution](../etc/evidence/t594-s116-setup.md). Production fixes pending. |
| Qualification | S115 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s115-idle.json). |
| Artifacts | PC 42a28d2f1, MyNES 2ba0ac199, MyRaidenII b899dceca. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S117, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Restore first Enter at stable Setup on My5170 and DeskPro by correcting keyboard reply visibility. |
| Non-goals | No input synthesis in production, firmware workarounds, API changes or speed changes. Inhibit races belong to S118. |
| Reference Baseline | 6ed76eb9f and [S116](../etc/evidence/t594-s116-setup.md). |
| Candidate Proposal | T594 S117 AT keyboard identification. |
| Files And ABI Surface | Shared X86 NXVM 8042, My5170 board descriptor, existing tests and manifests. No layout changes. All 16 releases, scoped receipts. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Standard-speed hidden Setup launches with one Enter, both widths focused tests, cached Release all products, specialized gates and full unit and integration suites. |
| Expected Markers | Welcome, default settings page, keyboard FIFO ownership. Zero skips, verified PE identities. |
| Asset Needs | Existing BYOB and deployment roots. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s117, 512 MiB scratch, 120 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Semantic divergence, modified owner inputs, unverified receiver or failing gate. |
| Exit Criteria | Review actual diff, manifest, tests, artifacts, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | Existing controller poll and timed modes, special data lifetime, occupied output and reset. |
