# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S79 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S79 [per-round review](../etc/evidence/t594-s79-periodic.md) against 87af79229. No production change. |
| Qualification | S75 both widths, 1,435 unit and 96 integration tests passed. [Receipts](../etc/evidence/t594-s75-joint.json). |
| Artifacts | Sixteen releases in 95398bc0e, fb717392c and 2a4a1bbe8. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S80 receives S77 guard, S78 raw mask and S79 RTC arithmetic. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
