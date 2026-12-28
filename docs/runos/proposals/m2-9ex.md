# Direct3D 9Ex runtime

T42 consumes the [T41 adapter](m2-wddm.md) and its queue on Vista SP2
and Win7 SP1 x86. Preserve the [single adapter](../design/WDDM.md).

1. Separate the diagnostic heap failure from HAL rejection. Reduce to
   one public WDK call sequence, record object lifetime, buffer sizes,
   last successful callback and HRESULT. Stop capability sweeps.
2. Verify formats, shared handles, stream offsets and the minimum real
   shader and state requirements for hardware device creation. Implement
   prerequisites here even if originally planned for T43.
3. Require CreateDeviceEx HAL, two distinct textured draws with changed
   parameters, exact readback, PresentEx and hardware submission on each
   guest. Exercise invalid requests, reset and error cleanup.

Missing evidence or software rendering blocks delivery. Hand actual
capabilities and gaps to [desktop rendering](m2-composition.md).

## Delivery sequence

S1 isolates probe and HAL failures. S2 reconciles reported formats,
states and resource ownership with implemented operations. S3 proves
hardware device creation through the Windows runtime. S4 verifies
two textured draws, readback, presentation and host GPU execution.
S5 exercises reset, rejection and cleanup. S6 joins both installed
guest results with the RunOS qualification and eight review gates.
[S1 through S6 closed](../history/M2-T42-9ex.md#s6-disposition). Preserve Basic display and the NT5 recovery path.
