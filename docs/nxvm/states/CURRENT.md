# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S108 closed. S109 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S108 [PIT delivery](../etc/evidence/t594-s108-pit.md). S106 DeskPro footer and Enter response unresolved. |
| Qualification | S108 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s108-pit.json). |
| Artifacts | PC 61caa94af, MyNES e3722b155, MyRaidenII fa1835204. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S109, single executor and reviewer |
| Admission And Approval | Owner requests a measured comparison from start to stable setup at a287ba9bc. No exceptions. |
| Objective | Compare S105 and S108 standard-speed releases through unchanged welcome text for one second, then test input. |
| Non-goals | No production, configuration or asset changes. Do not infer readiness from a static screen. |
| Reference Baseline | b518a2c46 and a287ba9bc |
| Candidate Proposal | T594 S109, paired end-to-end measurements before further CPU work. |
| Files And ABI Surface | NXVM evidence, history, proposal and current packet only. |
| Applicable Rules | Guide, execution, contributing, source and documentation rules. No code or UX changes. |
| Verification | Both widths on My5160, My5170 and DeskPro386, same CPU per pair, hidden Console and isolated overlays. |
| Expected Markers | Setup detection, welcome prompt, stable screen and separate response. |
| Asset Needs | Published PE files, verified private copies of configured media. |
| Reporting Requirements | Executor owns build/t594-s109, 512 MiB, 365 s per boot, inspect 60 s idle, 1800 s batch. |
| Stop Conditions | Changed original, unsafe input or invalid release identity. |
| Exit Criteria | Record timings, caveats and any missing transitions, clean and push. |
| Original Owner Request | Compare actual startup through stability. |
| Similar-Issue Sweep | First prompt versus last visible change and actual input feedback across all three machines. |
