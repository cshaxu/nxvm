# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S96 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S96 [Idle board costs and HP encoder evidence](../etc/evidence/t594-s96-idle.md) in c6c9e713f. Shared ec7a78332 retained. |
| Qualification | S96 both widths passed two App checks and paired private Windows boots. S95 both widths passed two App checks, instrumented motion and deployed Windows desktop checks. S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | MyOB300 pair in 492a526a3. Other releases retained from e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S95 replaces S91 gain. Both widths delivered 243 of 243 observed controller samples with original trails. Host feel and physical HP fidelity remain unverified. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
