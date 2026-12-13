# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S104 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S104 [Sequential advance](../etc/evidence/t594-s104-advance.md) in 8da5355d6. Shared eac46575f. |
| Qualification | S103 both widths, 1,435 unit and 96 integration passed without skips. Ten x64 Node tests passed on rerun. [Receipts](../etc/evidence/t594-s103-conditions.json). |
| Artifacts | PC 8a53d3a0a, MyNES 09ab66fc6, MyRaidenII 7028e3f57. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S99 release first DIR 1641 ms x64 and 2250 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
