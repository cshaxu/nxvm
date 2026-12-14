# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S158 closed. S159 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S158 [Register selection](../etc/evidence/t594-s158-registers.md). |
| Qualification | S158 both widths, 1,435 unit and 48 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s158-registers.json). |
| Artifacts | PC 6219bfba4, MyNES 3f84da362, MyRaidenII 56fda6009. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S159. NXVM research. |
| Admission And Approval | Standing owner approval for sequential generic performance research at aff3c3343. |
| Objective | Explain S158 elapsed variability and identify the next shared hot path. |
| Non-goals | No published ABI, production, firmware, guest timing, asset or x86 performance changes. |
| Reference Baseline | aff3c3343 and the [release decision](../etc/evidence/t594-s158-registers.md). |
| Candidate Proposal | T594 S159 OB300 host and guest time attribution. |
| Files And ABI Surface | NXVM records, private copies of X86 NXVM runner and pacing code, hidden desktop probes. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Use verified current x64 OB300 release on isolated copies, compare inherited and pinned affinity, instrument pacing, core run and delivery time in a private build. Documentation and LF gates. |
| Expected Markers | Record stable Program Manager signature, CPU, wall, execution counts and actual pacing waits. |
| Asset Needs | Existing OB300 release and approved isolated card, CMOS and overlay copies. |
| Reporting Requirements | Hidden build/t594-s159, 2 GiB, 60 minutes, inspect 120 s idle. |
| Stop Conditions | Architectural mismatch, unexplained material loss, or production scope required. |
| Exit Criteria | Decide the next bounded optimization, record limits, review and push. |
| Original Owner Request | Optimize shared x86 execution incrementally, favor structural simplification and measure only x64. |
| Similar-Issue Sweep | Inspect the shared runner, clock, pacing, deadline, callback and display costs. |
