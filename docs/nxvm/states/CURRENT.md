# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S103 closed. S104 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S103 [Conditional decoder delivery](../etc/evidence/t594-s103-conditions.md). Shared eac46575f. |
| Qualification | S103 both widths, 1,435 unit and 96 integration passed without skips. Ten x64 Node tests passed on rerun. [Receipts](../etc/evidence/t594-s103-conditions.json). |
| Artifacts | PC 8a53d3a0a, MyNES 09ab66fc6, MyRaidenII 7028e3f57. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S99 release first DIR 1641 ms x64 and 2250 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S104, single executor and reviewer.
- Admission and approval: standing shared execution optimization.
- Objective: test a single advance for prefetched opcode and immediate bytes.
- Non-goals: no product bypass, altered fault position, timing, media or public API.
- Reference baseline and candidate proposal: 7d0b08c21, S102 and S103.
- Files and ABI surface: private CPU variants and NXVM records only.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy.
- Verification and expected markers: x64 and x86 fixed loops without PGO, state, transfer and tick equivalence, controls and boundary probes.
- Asset needs: existing CPU fixtures, no guest images.
- Reporting requirements: executor owns build/t594-s104, 512 MiB, 400 s per compile, 180 s per trial, inspect 180 s idle, 1800 s batch.
- Stop conditions: unexpected input change, altered guest results or omitted architectural checks.
- Exit criteria: qualify or reject with both widths, record results, clean and push.
- Original owner request: reduce per-instruction costs without material regressions.
- Similar-issue sweep: direct immediates, relative branches, prefixes and wrapped instruction entry.
