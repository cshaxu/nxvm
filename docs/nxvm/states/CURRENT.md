# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S98 closed. S99 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S98 [HDC comparison](../etc/evidence/t594-s98-hdc.md) in 9729e0ad3. Shared ec7a78332 retained. |
| Qualification | S98 six boots matched 379 Windows blocks. S97 passed private chip tests. S95 both widths passed two App checks, instrumented motion and deployed Windows desktop checks. S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | MyOB300 pair in 492a526a3. Other releases retained from e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S95 replaces S91 gain. Both widths delivered 243 of 243 observed controller samples with original trails. Host feel and physical HP fidelity remain unverified. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S99, single executor and reviewer.
- Admission and approval: standing Shared CPU and board performance work, all product receivers.
- Objective: ship S98 HDC service extraction and verify full distribution.
- Non-goals: no scheduling change, public API, affinity policy or App exception.
- Reference baseline and candidate proposal: ee9feff84 and S98 split.
- Files and ABI surface: Shared x86-nxvm chip and manifest, NXVM records and all sixteen product EXEs in scoped commits.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: cached Release, prior verified CPU profiles, strict matrices, sixteen PE and identity/hash checks, all unit and integration tests on both widths and Windows 302f07c5.
- Asset needs: existing approved external inputs and cloned OB300 media.
- Reporting requirements: executor owns build/t594-s99, 2 GiB, 2400 s/step, 7200 s batch, inspect 300 s idle.
- Stop conditions: failed tests, changed inputs or missing artifacts.
- Exit criteria: verify all receivers, inspect actual changes, clean and push atomically.
- Original owner request: ship structural improvements without material regressions.
- Similar-issue sweep: zero-tick commands, reset cancellation and Xebec dispatch.
