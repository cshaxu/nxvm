# Desktop rendering and shared resources

T43 extends [hardware 9Ex](m2-9ex.md) through the existing queue.
Capture DWM workload requirements separately on both x86 guests.
Implement required shader instructions, constants, textures, index
buffers, blending, depth, clipping, locks, copies and presentation.
Verify expected pixels, shared allocations across processes, access
boundaries, ordered fences and loss while work is outstanding.

Require a reproducible composition workload, explicit unsupported
results and bounded resources. Retain the Basic fallback. Deliver
the implementation and measured feature set to [Glass](m2-glass.md).
Only T44 accepts visible hardware composition on both desktops.
