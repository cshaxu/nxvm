# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S75 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S75 [joint CPU reduction](../etc/evidence/t594-s75-joint.md). Shared source 15a09ac7d. |
| Qualification | S75 both widths, 1,435 unit and 96 integration tests passed. [Receipts](../etc/evidence/t594-s75-joint.json). |
| Artifacts | Sixteen releases in 95398bc0e, fb717392c and 2a4a1bbe8. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | A, B and C integrated. Next investigate repeated port polling before DOS against [S71](../etc/evidence/t594-s71-dispatch.md). Preserve guest I/O and device order. |
| Review | Both deployed PC110 builds passed full image checks. Two scratch x64 capture failures retained with first-row evidence. Original inputs unchanged. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
