# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S94 research complete. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S94 [OEM calibration](../etc/evidence/t594-s94-mouse.md). S93 [travel study](../etc/evidence/t594-s93-travel.md). S92 [mouse research](../etc/evidence/t594-s92-input.md). S91 [MyOB300 motion](../etc/evidence/t594-s91-motion.md) in c5e829126. Shared ec7a78332 retained. |
| Qualification | S91 both widths passed two App checks and final desktop runs. Two earlier x64 timeouts remain unexplained. S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | MyOB300 pair in d86294c33. Other releases retained from e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | Continuous center-to-corner motion with trails observed at 462 ms x64 and 426 ms x86. Owner reports excess sensitivity. Finite travel probe rejected on reversal. Original driver calibration confirmed. Virtual arm geometry remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
