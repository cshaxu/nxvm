# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S142 closed. S143 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S142 [Idle DMA cascade observations](../etc/evidence/t594-s142-dma.md). |
| Qualification | S142 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s142-dma.json). |
| Artifacts | PC 354a4e9f9, MyNES 7d3ac802d, MyRaidenII 685480076. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S143, single executor and reviewer |
| Admission And Approval | Standing owner approval for ordered performance research and automatic S closure. |
| Objective | Separate keyboard sampling, Board translation and 8042 policy costs. Select a safe simplification and define the scheduler study. |
| Non-goals | No shipping code, ABI, guest clock, speed, user assets or release changes. |
| Reference Baseline | fff206b2e and [S141](../etc/evidence/t594-s141-interactions.md). |
| Candidate Proposal | T594 S143 keyboard interaction costs. |
| Files And ABI Surface | NXVM records and private probes only. Inspect X86-NXVM keyboard, KBC and Board-AT. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. No exceptions. |
| Verification | Private dual-width Release comparisons before feedback, real chip contract, callback sweep, documentation and LF gates. |
| Expected Markers | Same fixture outcomes, per-layer cost and observation counts. No whole-machine speed claim. |
| Asset Needs | None. No guest media or desktop. |
| Reporting Requirements | Executor owns build/t594-s143, 512 MiB, 40 min, inspect at 180 s idle, hidden processes. |
| Stop Conditions | Stale input, invalid callback assumptions, unreviewed public change or output differences. |
| Exit Criteria | Identify cost owners, test alternatives, record selection and limits. Review, clean, commit and push. |
| Original Owner Request | Prioritize systematic x86 latency and cumulative simplifications. Standard speed only for any Machine comparisons. |
| Similar-Issue Sweep | Deadline, advance, BAT, pending parameters, repeat, scan-set and reset observers. |
