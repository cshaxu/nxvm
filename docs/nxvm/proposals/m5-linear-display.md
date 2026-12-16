# Linear framebuffer and presentation qualification

Use [linear writes](../etc/evidence/t596-s2.md), [legacy counterexamples](../etc/evidence/t596-s3.md)
and the WHP exit controls. Measure the entire path through existing
Emulator frame exchange with a minimal diagnostic surface.

## Required deliverables

Deliver a buildable, runnable linear framebuffer device prototype and
an automated end-to-end regression using the existing Machine and
Emulator interfaces. Retain the source, build target, run instructions
and deterministic guest workload in the repository. A guest running on
WHP must write mapped pixels and produce a visible window frame through
the existing frame exchange. A memory bandwidth test alone cannot pass.

Keep storage, mode state and dirty accounting with the display owner.
Reuse Base routing and WHP mapping. Combine VP dirty information with
host, DMA and Soft writes. Preserve a full-frame reference for comparison.
Implement incremental publication and verify that delayed consumption,
mode changes and teardown cannot lose updates or expose retired storage.
Separate the device logic from the test harness. Document how another
App can bind, reset and release it through existing contracts.

## Coverage and exit

1. Keep EGA and CT VGA text, planar and banked semantics routed. Verify
   direct linear writes, bounds, mode switches, reset and teardown.
2. Compare full snapshots with dirty updates after VP, host, DMA and
   Soft writes. Cover concurrent publication, bitmap consumption and
   lost-update races. The display owner accounts for non-VP writes.
3. Measure conversion, publication, consumption and input tails separately.
   Try 640x480 at 8/16/32 bpp, 800x600 and 1024x768 at 16/32 bpp,
   1280x1024 and 1920x1080 at 32 bpp. Exercise idle, cursor, scroll,
   drag, partial and full redraw. Record unsupported cases explicitly.
4. Compare pixels, generations, latency distributions, CPU and bandwidth
   with full refresh. Retain historical product checks separately.

Demonstrate at least one complete mapped mode with repeatable guest
writes, dirty processing, frame exchange and observed window output.
Check all listed modes and record evidence or a concrete limitation for
each. Compare against a routed byte-linear control for exit counts and
a full-refresh control for publication cost. Require identical pixels
at matched generations, no per-store device exits on the eligible steady
linear path and demonstrably less work on sparse updates. Report input
tails and full-frame costs, including regressions.

Keep legacy EGA and CT VGA routed. No production SVGA, PCI, guest
driver, RunOS implementation, parallel window framework or speculative
common API. Promote shared production changes only with a real consumer,
measured benefit and full release qualification. Deliver the working
prototype even when production promotion is unnecessary.

Missing visible output, stale frames, lost dirty writes, input regression
or unclear ownership block acceptance. If a frozen interface prevents
delivery, record the failing case, affected modes and independent
proposal for owner review. A limits report cannot close the task.
Prototype results alone establish no historical product speedup.

Apply the [shared candidate gates](../states/QUEUE.md#pending-m5-product-work).

## Qualification ledger

Rows A-D correspond to coverage items 1-4. NXVM owns the test device,
WHP diagnostic binding and window checks. Record each disposition in
[history](../history/M5-T599-linear-display.md).
