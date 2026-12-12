# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S84 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S84 [idle bus decision](../etc/evidence/t594-s84-idle.md) at 57bafb69b. Shared cf03ee7f8. |
| Qualification | S82 both widths, 1,435 unit and 96 integration tests passed. [Receipts](../etc/evidence/t594-s82-raw.json). |
| Artifacts | Sixteen releases in 989b9f3c8, 8c4c58343 and 46bd9fb80. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S85 next. Audit 386 preview copying. S86 receives the selected S84 patch and any proven S85 reduction for joint qualification. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
