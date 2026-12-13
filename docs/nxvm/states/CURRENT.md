# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S105 closed. S106 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S105 [Sequential advance delivery](../etc/evidence/t594-s105-advance.md). Shared 06c0fc4ba. |
| Qualification | S105 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s105-advance.json). |
| Artifacts | PC 9bb6f7579, MyNES 299228bb1, MyRaidenII bf669b809. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S106, single executor and reviewer.
- Admission and approval: owner requests a three-machine DOS installer study.
- Objective: separate POST, input, DOS loader and interactive setup time.
- Non-goals: no BIOS shortcuts, persistent media edits or release changes.
- Reference baseline and candidate proposal: 27bf71ffa and T594.
- Files and ABI surface: NXVM records and isolated measurement only.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: both widths, start through ENTER=Continue, distinguish setup detection and wait screens.
- Asset needs: private overlay copies of the three configured disks.
- Reporting requirements: executor owns build/t594-s106, 1 GiB, 365 s per boot, inspect 60 s idle, 3600 s batch.
- Stop conditions: changed original, unexpected prompt or failed cleanup.
- Exit criteria: archive evidence, bound optimization options, clean and push.
- Original owner request: My5160, My5170 and DeskPro386 startup.
- Similar-issue sweep: shared execution and device costs across processors.
