# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S97 closed. S98 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S97 [HDC service demand](../etc/evidence/t594-s97-hdc.md) in 36dd96884. Shared ec7a78332 retained. |
| Qualification | S97 both widths matched 379 Windows blocks and passed private chip tests. S95 both widths passed two App checks, instrumented motion and deployed Windows desktop checks. S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | MyOB300 pair in 492a526a3. Other releases retained from e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S95 replaces S91 gain. Both widths delivered 243 of 243 observed controller samples with original trails. Host feel and physical HP fidelity remain unverified. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S98, single executor and reviewer.
- Admission and approval: standing generic performance work.
- Objective: qualify the S97 split on fixed Windows work before production adoption.
- Non-goals: no product exception, guest clock or media changes.
- Reference baseline and candidate proposal: 3b39fcc19 and S97 constrained service.
- Files and ABI surface: NXVM evidence and private probes, no public ABI.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: no-PGO Windows, equal tick, PC and service fingerprints, 302f07c5, pause/resume/exit.
- Asset needs: isolated copies of System Card, C disk, CMOS and INI.
- Reporting requirements: executor owns build/t594-s98, 1 GiB, 400 s/link, 305 s/boot, 1800 s batch, inspect 120 s idle.
- Stop conditions: mismatched guest work, owner input change, unresolved regression.
- Exit criteria: preserve paired evidence and select or refine the production form.
- Original owner request: keep structural wins without material regressions.
- Similar-issue sweep: service command, read, write and Xebec dispatch.
