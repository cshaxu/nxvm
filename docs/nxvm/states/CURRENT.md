# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S106 study closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S106 [DOS setup study](../etc/evidence/t594-s106-setup.md). DeskPro footer and Enter response unresolved. |
| Qualification | S105 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s105-advance.json). |
| Artifacts | PC 9bb6f7579, MyNES 299228bb1, MyRaidenII bf669b809. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
