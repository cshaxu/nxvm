# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S101 closed. S102 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S101 [Cold query attribution](../etc/evidence/t594-s101-query.md) in 3213e9eb9. Shared b20fee1bb. |
| Qualification | S99 both widths, 1,435 unit and 96 integration passed without skips. Both MyOB300 receivers reached Program Manager. [Receipts](../etc/evidence/t594-s99-hdc.json). |
| Artifacts | PC dd9897121, MyNES 90046c97a, MyRaidenII 4bf307595. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S99 release first DIR 1641 ms x64 and 2250 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S102, single executor and reviewer.
- Admission and approval: standing generic execution work.
- Objective: qualify common condition-family decode simplification and inspect sequential fetch cost.
- Non-goals: no change to arithmetic, guest timing, dispatch order, firmware or public API.
- Reference baseline and candidate proposal: 774b9b890 and S101 cold query.
- Files and ABI surface: private cpu_instructions.c variants, NXVM records only.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: compare all predicates and both widths without PGO, identical query results, executed work and ticks.
- Asset needs: cloned card and read-only S100 controlled disk.
- Reporting requirements: executor owns build/t594-s102, 768 MiB, 400 s/link, 145 s/boot, inspect 120 s idle, 1800 s batch. No raw trace.
- Stop conditions: changed inputs or unexplained semantic divergence.
- Exit criteria: select or reject on structural and run evidence, schedule selected changes for qualification, archive and clean.
- Original owner request: improve underlying execution efficiency.
- Similar-issue sweep: short and near Jcc, SETcc, shared fetch helpers and prefix handling.
