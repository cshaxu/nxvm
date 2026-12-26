# Aero Glass and desktop performance

Prerequisites are [WDDM](m2-wddm.md) and [hardware rendering](m2-gpu.md).
Target Windows 7 Ultimate SP1 x86 Glass. Evaluate Vista Ultimate RTM
x86 independently. Do not extrapolate across drivers or editions.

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
4. Before admission fix workload, sample counts, thresholds and frame
   clock under the [performance rules](../design/PERFORMANCE.md).
   Measure actual distinct paints, idle submissions, CPU/GPU, tails,
   input, boot and exit. Explain all regressions. Keep failed samples.

Deliver Win7 Glass proof and a separate Vista disposition to
[combined acceptance](m2-acceptance.md). Missing Win7 composition blocks
closure. Do not count an attractive static desktop as evidence.
