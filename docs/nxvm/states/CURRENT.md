# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S87 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S87 [pending retirement](../etc/evidence/t594-s87-retirement.md) from 37e5245f9. S86 Shared 8e9ddf12f retained. |
| Qualification | S86 both widths, 1,435 unit and 96 integration tests passed after x86 integration rerun. First MyNES native Window timeout retained in [receipts](../etc/evidence/t594-s86-joint.json). |
| Artifacts | Sixteen releases in a1f85b804, 627ef175e and 8e9da9917. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S88 next. Measure elapsed time and board callbacks with the selected idle wait clear. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
