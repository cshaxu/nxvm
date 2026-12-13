# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S100 closed. S101 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S100 [Cold free-space study](../etc/evidence/t594-s100-dos.md) in 429cefd2c. Shared b20fee1bb. |
| Qualification | S99 both widths, 1,435 unit and 96 integration passed without skips. Both MyOB300 receivers reached Program Manager. [Receipts](../etc/evidence/t594-s99-hdc.json). |
| Artifacts | PC dd9897121, MyNES 90046c97a, MyRaidenII 4bf307595. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S99 release first DIR 1641 ms x64 and 2250 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S101, single executor and reviewer.
- Admission and approval: standing generic execution work.
- Objective: attribute cold and warm free-space work to guest CPU, storage and machine time.
- Non-goals: no product shortcut, ROM edit, synthetic DOS answers or production changes.
- Reference baseline and candidate proposal: 1e7bd2c50 and S100 query fixture.
- Files and ABI surface: private probe and NXVM records only.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: x64/x86 non-PGO matched input, query entry and return, both markers, subsequent DIR and pause.
- Asset needs: cloned card and read-only S100 controlled disk.
- Reporting requirements: executor owns build/t594-s101, 512 MiB, 400 s/link, 145 s/boot, inspect 120 s idle, 1200 s batch. Fixed counters only, no raw trace.
- Stop conditions: changed owner inputs or ambiguous boundaries.
- Exit criteria: quantify both calls, select generic improvement, archive, clean and push.
- Original owner request: improve underlying execution efficiency.
- Similar-issue sweep: repeated instruction work, transfers, controller and scheduling.
