# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S117 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S117 [AT keyboard identification](../etc/evidence/t594-s117-replies.md). Inhibited releases pending S118. |
| Qualification | S117 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s117-replies.json). |
| Artifacts | PC 5988bb2ec, MyNES e74ee61d8, MyRaidenII 302ce2b16. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
