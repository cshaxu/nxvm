# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S78 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S78 [raw route review](../etc/evidence/t594-s78-raw.md) against c452fbedf. No production change. |
| Qualification | S75 both widths, 1,435 unit and 96 integration tests passed. [Receipts](../etc/evidence/t594-s75-joint.json). |
| Artifacts | Sixteen releases in 95398bc0e, fb717392c and 2a4a1bbe8. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S80 receives S77 guard and S78 raw mask. Next S79 reviews per-round Machine costs against [S76](../etc/evidence/t594-s76-polling.md). |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
