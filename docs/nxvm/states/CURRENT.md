# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S102 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S102 [Conditional decode](../etc/evidence/t594-s102-conditions.md) in 42b9ca120. Shared b20fee1bb. |
| Qualification | S99 both widths, 1,435 unit and 96 integration passed without skips. Both MyOB300 receivers reached Program Manager. [Receipts](../etc/evidence/t594-s99-hdc.json). |
| Artifacts | PC dd9897121, MyNES 90046c97a, MyRaidenII 4bf307595. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S99 release first DIR 1641 ms x64 and 2250 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
