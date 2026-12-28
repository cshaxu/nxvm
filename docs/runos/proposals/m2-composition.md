# Desktop rendering and shared resources

T43 extends [hardware 9Ex](m2-9ex.md) through the existing queue.
Capture DWM workload requirements separately on both x86 guests.
Implement required shader instructions, constants, textures, index
buffers, blending, depth, clipping, locks, copies and presentation.
Verify expected pixels, shared allocations across processes, access
boundaries, ordered fences and loss while work is outstanding.

Cover the [T42 resize failure](../history/M2-T42-9ex.md#s5-disposition) with a 384x288 buffer presented into a 320x240 client, including clipping and source mapping.

Require a reproducible composition workload, explicit unsupported
results and bounded resources. Retain the Basic fallback. Deliver
the implementation and measured feature set to [Glass](m2-glass.md).
Only T44 accepts visible hardware composition on both desktops.

## Sequence

S1 captures real DWM requests and reproduces missing paths. S2 implements presentation and shared resources. S3 closes observed rendering and synchronization gaps. S4 joins dual guest and RunOS evidence.
