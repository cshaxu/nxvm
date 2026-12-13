# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S102 closed. S103 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S102 [Conditional decode](../etc/evidence/t594-s102-conditions.md) in 42b9ca120. Shared b20fee1bb. |
| Qualification | S99 both widths, 1,435 unit and 96 integration passed without skips. Both MyOB300 receivers reached Program Manager. [Receipts](../etc/evidence/t594-s99-hdc.json). |
| Artifacts | PC dd9897121, MyNES 90046c97a, MyRaidenII 4bf307595. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S99 release first DIR 1641 ms x64 and 2250 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S103, single executor and reviewer.
- Admission and approval: standing shared execution optimization and publication.
- Objective: integrate the complete S102 condition family and decoder forwarding reduction.
- Non-goals: no ABI, guest work, clock, firmware, media or test relaxation.
- Reference baseline and candidate proposal: 7f41c2af9 and the S102 source digest.
- Files and ABI surface: X86 Core CPU instructions and manifest, NXVM records, all 16 EXEs.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: exact S102 digest, dual plain CPU checks, PGO training, cached publication, full unit and integration, strict matrix and artifact identity.
- Asset needs: existing BYOB inputs, no original media writes.
- Reporting requirements: executor owns build/t594-s103, 1 GiB scratch, 2400 s per stage, inspect after 300 s idle, 7200 s batch.
- Stop conditions: digest mismatch, failing gate or changed owner input.
- Exit criteria: review all targets, publish, archive, clean and verify atomic push.
- Original owner request: integrate structural reductions without material regressions.
- Similar-issue sweep: all 48 predicates, immediate and direct offset decode, shared consumers.
