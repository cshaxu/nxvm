# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S96 closed. S97 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S96 [Idle board costs and HP encoder evidence](../etc/evidence/t594-s96-idle.md) in c6c9e713f. Shared ec7a78332 retained. |
| Qualification | S96 both widths passed two App checks and paired private Windows boots. S95 both widths passed two App checks, instrumented motion and deployed Windows desktop checks. S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | MyOB300 pair in 492a526a3. Other releases retained from e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S95 replaces S91 gain. Both widths delivered 243 of 243 observed controller samples with original trails. Host feel and physical HP fidelity remain unverified. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S97, single executor and reviewer.
- Admission and approval: standing generic performance work.
- Objective: quantify HDC service demand and verify a common design against current behavior.
- Non-goals: no production change, timing relaxation or product-specific shortcut.
- Reference baseline and candidate proposal: 8e6d1b96c, S96 configured HDC.
- Files and ABI surface: private diagnostic sources, NXVM records. No ABI.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: x64 and x86 no-PGO traces, matching checkpoints, Windows 302f07c5, unchanged input hashes.
- Asset needs: isolated copies of owner System Card, C disk, CMOS and INI.
- Reporting requirements: executor owns build/t594-s97, 1 GiB, 400 s/link, 305 s/boot, 1800 s batch, inspect 120 s idle.
- Stop conditions: checkpoint divergence, unsafe event skip or changed owner input.
- Exit criteria: quantify opportunity, decide production design, preserve evidence and clean.
- Original owner request: prioritize root execution costs.
- Similar-issue sweep: ATA, WD and Xebec, tick zero and reset.
