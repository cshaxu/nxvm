# Aero Glass and desktop performance

T44 follows [desktop rendering](m2-composition.md) on the [T41 adapter](m2-wddm.md). Require hardware-backed Glass separately on
Windows 7 Ultimate SP1 x86 and Vista Ultimate RTM x86. Do not extrapolate across drivers or editions.

1. Record edition, desktop theme, DWM and actual GPU identity, DDI,
   format, shader caps, memory residency and assessment result.
   No score override or policy edits to force effects.
2. Exercise composition transitions, transparent overlapping windows,
   live thumbnails, task switching, resize and fullscreen return.
   Require composition query, transition messages when changed,
   real GPU activity and visible effects together. Basic and Classic
   are separate outcomes. Preserve screenshots with timings.
3. Repeat recovery through mode changes, device loss, rollback, login
   and shutdown. Verify cursor, no stale frames and bounded resources.
4. On each guest use host QPC at 60 Hz for 60 seconds of moving windows
   and 60 seconds idle. Target 60 distinct frames/s during motion and
   zero unchanged idle submissions. Measure 20 input events and 20
   settled resizes, targeting p95 at most 30 and 200 ms respectively
   under the [performance rules](../design/PERFORMANCE.md).
   Measure actual distinct paints, idle submissions, CPU/GPU, tails,
   input, boot and exit. Explain all regressions. Keep failed samples.

Deliver both Glass records to [multi-host qualification](m2-gpu.md) and
[combined acceptance](m2-acceptance.md). Missing composition on either OS blocks
closure. Do not count an attractive static desktop as evidence.
