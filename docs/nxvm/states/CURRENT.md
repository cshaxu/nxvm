# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S144 closed. S145 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S144 [Live keyboard signals](../etc/evidence/t594-s144-keyboard.md). |
| Qualification | S144 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s144-keyboard.json). |
| Artifacts | PC 5bb8b2da1, MyNES 26c67ac99, MyRaidenII acf83fcd1. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S145, single executor and reviewer |
| Admission And Approval | Standing owner approval for ordered performance research and automatic S closure. |
| Objective | Rank CPU, deadlines and device advances through My5170 boot. Separate guest work, host CPU and elapsed time. |
| Non-goals | No shipping code, ABI, guest clock, speed, user assets or release changes. |
| Reference Baseline | 5a43d41b4 and [S144](../etc/evidence/t594-s144-keyboard.md). |
| Candidate Proposal | T594 S145 scheduler interaction architecture. |
| Files And ABI Surface | NXVM records and private probes only. Inspect Core scheduler and X86-NXVM device observers. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. No exceptions. |
| Verification | Private dual-width Release comparisons before feedback, matched guest progress, callback sweep, documentation and LF gates. |
| Expected Markers | Same boot checkpoints, execution costs and observer counts. No whole-machine speed claim. |
| Asset Needs | Hashed private overlay of DOS Setup. No desktop. |
| Reporting Requirements | Executor owns build/t594-s145, 3 GiB, 120 min, inspect at 240 s idle, hidden processes. |
| Stop Conditions | Stale input, invalid callback assumptions, unreviewed public change or output differences. |
| Exit Criteria | Identify cost owners, test alternatives, record selection and limits. Review, clean, commit and push. |
| Original Owner Request | Prioritize systematic x86 latency and cumulative simplifications. Standard speed only for any Machine comparisons. |
| Similar-Issue Sweep | Deadline selection, arbitration, before and after device calls, external and internal invalidations. |
