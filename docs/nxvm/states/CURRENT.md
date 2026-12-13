# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S95 closed. S96 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S95 [MyOB300 virtual arm](../etc/evidence/t594-s95-arm.md) in dc905e6cb. Shared ec7a78332 retained. |
| Qualification | S95 both widths passed two App checks, instrumented motion and deployed Windows desktop checks. S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | MyOB300 pair in 492a526a3. Other releases retained from e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S95 replaces S91 gain. Both widths delivered 243 of 243 observed controller samples with original trails. Host feel and physical HP fidelity remain unverified. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S96, single executor and reviewer.
- Admission and approval: standing performance work and scoped delivery.
- Objective: quantify idle board callbacks and common scheduling work at equal guest checkpoints before feedback optimization.
- Non-goals: no production or guest input changes, no removal of observable boundaries.
- Reference baseline and candidate proposal: 199452faa, S88 and S95.
- Files and ABI surface: private diagnostic copies, NXVM evidence and the MyOB300 desktop fixture's frame handoff after a reproduced sharing violation. No public ABI.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: x64 and x86 private builds, guest tick/PC comparison, original Windows 302f07c5, unchanged inputs, pause/resume/exit.
- Asset needs: isolated copies of owner System Card, C disk, CMOS and INI.
- Reporting requirements: executor owns build/t594-s96, 1 GiB, 400 s/link, 305 s/boot, 1800 s batch, inspect 120 s idle.
- Stop conditions: endpoint mismatch, different guest work or modified input.
- Exit criteria: quantify overhead, decide next generic optimization, preserve evidence, clean and push.
- Original owner request: prioritize root execution costs with no product shortcuts.
- Similar-issue sweep: shared deadline and advance paths, DMA, RTC and PIT.
