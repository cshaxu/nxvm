# Host GPU acceleration

Follow [WDDM](m2-wddm.md) and extend its one negotiated submission path.
Keep [ownership](../design/WDDM.md), no second adapter or command stack.
Require a working NT6 driver and first real render trace as inputs.

1. Freeze a reviewed protocol revision. Specify supported formats,
   operation bounds, resource budgets, queue ordering and reset.
2. Complete the measured D3D9/9Ex state and shader subset, textures,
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
Preserve both [T41 Glass results](m2-glass.md) when extending the renderer beyond DWM.
