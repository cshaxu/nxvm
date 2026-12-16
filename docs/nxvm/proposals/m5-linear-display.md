# Linear framebuffer and presentation qualification

Use [linear writes](../etc/evidence/t596-s2.md), [legacy counterexamples](../etc/evidence/t596-s3.md)
and the WHP exit controls. Measure the entire path through existing
Emulator frame exchange with a minimal diagnostic surface.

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

No production SVGA, PCI, guest driver or speculative common API.
Stop promotion on stale frames, input regression or missing ownership.
Document frozen interface limits for separate review. Close with
per-mode evidence and a reuse decision for future Apps. A fixture
alone cannot establish product performance or admit RunOS.

Apply the [shared candidate gates](../states/QUEUE.md#pending-m5-product-work).
