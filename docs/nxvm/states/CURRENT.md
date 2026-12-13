# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S104 closed. S105 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S104 [Sequential advance](../etc/evidence/t594-s104-advance.md) in 8da5355d6. Shared eac46575f. |
| Qualification | S103 both widths, 1,435 unit and 96 integration passed without skips. Ten x64 Node tests passed on rerun. [Receipts](../etc/evidence/t594-s103-conditions.json). |
| Artifacts | PC 8a53d3a0a, MyNES 09ab66fc6, MyRaidenII 7028e3f57. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S99 release first DIR 1641 ms x64 and 2250 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S105, single executor and reviewer.
- Admission and approval: standing shared execution optimization and publication.
- Objective: integrate S104 E with its exact prefetch and legacy IP guards.
- Non-goals: no ABI, guest timing, firmware, media or test relaxation.
- Reference baseline and candidate proposal: 061b7f9c4 and S104 E.
- Files and ABI surface: X86 Core CPU instructions and manifest, NXVM records, all 16 EXEs.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: exact digest, both plain CPU suites targeted by S103, PGO training, cached publication, complete unit and integration, strict matrix and artifact identity.
- Asset needs: existing BYOB inputs, no original media writes.
- Reporting requirements: executor owns build/t594-s105, 1 GiB scratch, 2400 s per stage, inspect 300 s idle, 7200 s batch.
- Stop conditions: digest mismatch, failing gate or changed owner input.
- Exit criteria: review all targets, publish, archive, clean and verify atomic push.
- Original owner request: preserve verified reductions and reduce per-instruction costs.
- Similar-issue sweep: all adjacent one-byte immediate pairs, control transfers, port access and prefixes.
