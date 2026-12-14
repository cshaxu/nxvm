# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S165 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S165 [Executor and control flow](../etc/evidence/t594-s165-executor.md). |
| Qualification | S165 both widths, 1,437 unit and 49 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s165-executor.json). |
| Artifacts | PC a97ae77e2, MyNES a91089884, MyRaidenII bb644440f. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
