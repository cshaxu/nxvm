# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S76 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S76 [polling attribution](../etc/evidence/t594-s76-polling.md) against 21428fda1. Eight research runs, no production change. |
| Qualification | S75 both widths, 1,435 unit and 96 integration tests passed. [Receipts](../etc/evidence/t594-s75-joint.json). |
| Artifacts | Sixteen releases in 95398bc0e, fb717392c and 2a4a1bbe8. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S77 investigate reusing existing frozen page masks on read-only lookups. Preserve live queries, bus and device order. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
