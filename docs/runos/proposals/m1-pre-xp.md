# Three implementation packages before XP

Start after [variant delivery](../../nxvm/history/M5-T602-variant-delivery.md).
Each heading is one T. Each numbered item is a candidate S, replanned
from its predecessor. Open a coverage ledger before implementation.
Record code, shipped preview, real guest checkpoints, timings, failures,
remaining gaps and acceptance per affected target. Preserve historical
Soft timing, frozen trees, shared Machine ABI and legacy PIC and VGA.
Use existing baselines without benchmark reruns. Apply the
[performance gates](../design/PERFORMANCE.md#qualification-gates).
A challenge miss needs explanation. Missing correctness evidence,
unexplained regression or a report without working delivery blocks exit.

## Bounded VGA execution

1. Classify [T13](../history/M1-T13-vga.md) misses by instruction, exit,
   translation and device work. Reconcile the [study](../etc/m1-vga-access.md)
   with the shipped 1744 operands and 616 exits. Include the late IRQ and
   NMI and divergent trace cases.
2. Define supported instructions and transient state. Evaluate direct
   continuation and owner-approved software execution. Extract reusable
   decode or operation semantics from x86-core-soft where justified into
   a shared internal dependency. Never link one backend against the other.
3. Implement the profitable path in the WHP executor. Keep VP authoritative
   at boundaries. Enter only on proven patterns. Commit each operand once.
   Resume at the exact next instruction on unsupported work.
4. Guard code, mappings, paging, permissions, flags, faults and partial
   progress. Cut for DMA, time, IRQ, NMI, cancellation and reset.
   No persistent second CPU, silent fallback or guest modifications.
5. Check architectural state, ordered bus trace and rendered frames,
   including interrupted paths and self-modifying code.
6. Ship and measure the matched helper against 60.350 to 30.758 ms
   history and 5x challenge. Report exits and actual SP2 boot separately.

## Direct framebuffer performance

1. Trace [T16](../history/M1-T16-display.md) BAR copies through RunVid,
   page attributes, WHP mappings and physical backing. Separate VGA boot.
2. Implement safe cache policy or RAM-backed transfer improvements.
   Verify PCD/PWT, alias consistency, ordering and visibility before
   enabling cacheable or write-combined access. Preserve a safe mode.
3. Reduce actual scroll and blit transfers. Check overlapping directions,
   pitch, clipping, palette, mode changes and final pixels.
4. Verify dirty updates and frame exchange during static, scrolling and
   animated scenes. Require correct invalidation and no stale frames.
5. Ship with real SP2 driver takeover, login, desktop, input and shutdown.
   Report bytes, copy time, CPU, frame latency, static repeats and 60 FPS
   target. Synthetic bandwidth alone cannot release this gate.

## Windows 2000 ACPI takeover

1. Use authorized SP2 media with a fresh disposable install. Preserve
   the three assets and installed PIC baseline. Record edition, source,
   license decision and profile. No host Setup or defensive disk copies.
2. Complete Setup. Prove actual HAL selection, table consumption,
   interrupt routing, timer progress and SCI handling in Windows.
   [T18 firmware](../history/M1-T18-acpi.md) alone cannot qualify this.
3. Fix demonstrated platform defects and verify idle wake, input, storage,
   RunVid, restart, cold persistence and S5. Keep PIC regression coverage.
4. Ship and record boot, login and desktop single-core idle, controls,
   resource growth and drift. Check 8 s boot, 2 percent idle, 30 ms
   input and 20 ms pause and resume p95 targets. Block on failed OS
   takeover, hang, lost interrupt or data loss. Clean temporary media
   after exit. Hand the proven profile to [XP](m1-xp.md), which must
   independently prove its own HAL and driver behavior.
