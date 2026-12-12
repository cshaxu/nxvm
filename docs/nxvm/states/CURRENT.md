# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S89 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S89 [wait and controller delivery](../etc/evidence/t594-s89-controller.md) from cba8a4381. Shared ec7a78332. |
| Qualification | S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | Sixteen releases in e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S90 next. Measure MyOB300 Windows 3.1 pointer travel from the screen center to the top left and optimize the measured bottleneck. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
