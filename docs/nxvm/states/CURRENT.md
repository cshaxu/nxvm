# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S99 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S99 [HDC service delivery](../etc/evidence/t594-s99-hdc.md). Shared b20fee1bb. |
| Qualification | S99 both widths, 1,435 unit and 96 integration passed without skips. Both MyOB300 receivers reached Program Manager. [Receipts](../etc/evidence/t594-s99-hdc.json). |
| Artifacts | PC dd9897121, MyNES 90046c97a, MyRaidenII 4bf307595. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S98 idle advance medians fell 36.81% x64 and 19.83% x86. Whole-system speedup unproven. The original DOS budget remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
