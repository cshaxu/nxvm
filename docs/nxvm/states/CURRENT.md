# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S162 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S162 [Preview and clocks](../etc/evidence/t594-s162-preview-clock.md). |
| Qualification | S160 both widths, 1,435 unit passed. Initial x64 integration 47/48, unchanged rerun 48/48. [Receipts](../etc/evidence/t594-s160-display.json). |
| Artifacts | PC 92007e38e, MyNES ba1006629, MyRaidenII cd071af81. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
