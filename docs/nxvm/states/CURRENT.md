# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S94 research complete. S95 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S94 [OEM calibration](../etc/evidence/t594-s94-mouse.md). S93 [travel study](../etc/evidence/t594-s93-travel.md). S92 [mouse research](../etc/evidence/t594-s92-input.md). S91 [MyOB300 motion](../etc/evidence/t594-s91-motion.md) in c5e829126. Shared ec7a78332 retained. |
| Qualification | S91 both widths passed two App checks and final desktop runs. Two earlier x64 timeouts remain unexplained. S89 both widths, 1,435 unit and 96 integration passed on the first run. [Receipts](../etc/evidence/t594-s89-controller.json). |
| Artifacts | MyOB300 pair in d86294c33. Other releases retained from e08d4f51a, b0a412236 and 9d1396742. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | Continuous center-to-corner motion with trails observed at 462 ms x64 and 426 ms x86. Owner reports excess sensitivity. Finite travel probe rejected on reversal. Original driver calibration confirmed. Virtual arm geometry remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S95, single executor and reviewer.
- Admission and approval: standing optimization approval and owner requirement for OEM evidence.
- Objective: replace S91 gain with bounded two-axis arm geometry if verified against original Windows.
- Non-goals: no Shared, driver, guest sensitivity, trail or media changes.
- Reference baseline and candidate proposal: 29e9b2207, S94 and S95.
- Files and ABI surface: MyOB300 machine, board, mouse, existing test, evidence and release pair. No Shared ABI.
- Applicable rules: NXVM guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: original Windows 302f07c5, movement, corners, reversal, packet grouping, reset and button checks. Dual-width build, App tests and released desktop checks for accepted change.
- Asset needs: existing isolated System Card and C disk copies.
- Reporting requirements: executor owns build/t594-s95, 1.5 GiB, 360 s/link, 305 s/boot, 1800 s batch, inspect 120 s idle.
- Stop conditions: lost travel, clipping that prevents reversal, qualification failure or changed inputs.
- Exit criteria: evidence, release if validated, push and clean.
- Original owner request: original hardware evidence instead of an arbitrary multiplier.
- Similar-issue sweep: signed overflow, reset, coalescing, axis coupling and IRQ rearming.
