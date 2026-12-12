# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S72 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S72 [instruction record comparison](../etc/evidence/t594-s72-record.md). Research only. |
| Qualification | S69 both widths, 1,435 unit and 96 integration tests passed. [Receipts](../etc/evidence/t594-s69-cache.json). |
| Artifacts | Sixteen releases in 0cf9bd1f8, 80ae99212 and dba9a5d51. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S73 next for empty sets during range invalidation. S75 receives S72 variant A with an omission control. Preserve observable prefetch, SMI and port reads. |
| Review | Both deployed PC110 builds reached the pen prompt. Framed Win32 controls reproduced the supplementary mismatch. Original inputs unchanged. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
