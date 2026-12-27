# Host GPU acceleration

T45 follows [Glass](m2-glass.md). Build on [WDDM](m2-wddm.md) and extend its one negotiated submission path.
Keep [ownership](../design/WDDM.md), no second adapter or command stack.
Require a working NT6 driver and first real render trace as inputs.

1. Freeze a reviewed protocol revision. Specify supported formats,
   operation bounds, resource budgets, queue ordering and reset.
2. Recheck the [runtime](m2-9ex.md) and [composition](m2-composition.md) implementations of the measured D3D9/9Ex state and shader subset, textures,
   vertex/index buffers, depth, blending, copies, locks and readback.
   Declare unsupported features accurately. Test against known pixels.
3. Optimize GPU-resident work, batching, dirty transfer, synchronization
   and device loss. Keep host API types behind the Windows renderer.
4. Verify actual hardware on different host GPUs. Identify adapter and
   feature level, measure GPU and CPU, bandwidth, submission sizes,
   stalls, p50/p95/p99 frame time and input. Reject WARP and reference
   paths as accelerated results. Missing second adapter remains open.

Use Vista RTM and Win7 SP1 x86, normal NT5 fallback and the [performance
rules](../design/PERFORMANCE.md). Keep recovery, guest isolation and
negative tests. No broad game compatibility claim from a single scene.
Preserve both [T44 Glass results](m2-glass.md) when extending the renderer beyond DWM.

## T41 follow-up

Use the [accepted first WDDM results](../history/M2-T41-wddm.md#s9-integrated-results).
Distinguish Vista early X, taskbar plus 20 seconds and long-settled
exit. Correlate service and device activity with pre-submit waits,
IRQ delivery and S5. Preserve the slow samples. Identify the extra
cold boot work independently of the USB wizard. Measure both guests
from settled viewport request to complete repaint at p95, goal 200 ms.
Record stale frames, GPU activity, CPU, exits, interrupts, bytes and
distinct 60 Hz output. A Start icon alone cannot qualify repaint.
