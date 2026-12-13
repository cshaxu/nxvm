# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S97 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S97 [HDC service demand](../etc/evidence/t594-s97-hdc.md) in 36dd96884. Shared ec7a78332 retained. |
| Qualification | S97 both widths matched 379 Windows blocks and passed private chip tests. S95 both widths passed two App checks, instrumented motion and deployed Windows desktop checks. S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | MyOB300 pair in 492a526a3. Other releases retained from e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S95 replaces S91 gain. Both widths delivered 243 of 243 observed controller samples with original trails. Host feel and physical HP fidelity remain unverified. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
