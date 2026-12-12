# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S81 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S81 [cache probes](../etc/evidence/t594-s81-routes.md) at 9eff63f2a. No production change. |
| Qualification | S80 both widths, 1,435 unit and 96 integration tests passed. [Receipts](../etc/evidence/t594-s80-joint.json). |
| Artifacts | Sixteen releases in 4c42a1293, 712838be9 and d80b555bd. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S82 next. Avoid redundant device scans before cache rejection. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
