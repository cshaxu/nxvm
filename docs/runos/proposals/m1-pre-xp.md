# Remaining packages before XP

Start after [variant delivery](../../nxvm/history/M5-T602-variant-delivery.md).
After [T20](../history/M1-T20-vga-execution.md), each heading is one T. Each numbered item is a candidate S, replanned
from its predecessor. Open a coverage ledger before implementation.
Record code, shipped preview, real guest checkpoints, timings, failures,
remaining gaps and acceptance per affected target. Preserve historical
Soft timing, frozen trees, shared Machine ABI and legacy PIC and VGA.
Use existing baselines without benchmark reruns. Apply the
[performance gates](../design/PERFORMANCE.md#qualification-gates).
A challenge miss needs explanation. Missing correctness evidence,
unexplained regression or a report without working delivery blocks exit.

## Bounded VGA execution

Transferred to [T20](../history/M1-T20-vga-execution.md).

## Direct framebuffer performance

Delivered in [T21](../history/M1-T21-display.md#s1-acceptance).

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
