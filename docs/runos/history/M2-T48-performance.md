# M2 T48 Single-VP performance gaps

## S1 admission ledger

Owner approval at 4fb2320881. [Task](../proposals/m2-performance-gaps.md).
Use the measured operation as the comparison unit. A smaller denominator
from skipped work is not an improvement. Preserve product defaults.

| Work | Starting observation | Decision |
| --- | --- | --- |
| Compute | [T47 screening](M2-T47-comparison.md#b-through-d-guest-screening) XP 338.39 vs QEMU 352.92 million iterations/s, random 48.57 vs 42.66 ms | Check integer and memory in isolation before assigning the 4.1% and 13.9% gaps to execution. All four integer rates and random times beat VBox in this screen. Minimal WHP remains unmeasured. |
| Preparation | [T46](M2-T46-nested.md#t46-closure) split preparation reduced the maximum pause, not necessarily total cost | Separate cold backing from warm work. Keep the bounded grant. |
| Idle and visibility | [T45](M2-T45-single-vp.md#s1-measurement-ledger) and T46. Win7 and Vista host region changes 57.63 and 55.67/s. Separate guest windows recorded 3605 and 3604 DWM frames respectively | Separate scan, actual paint and input. Do not rank against Basic desktops. |
| Lifecycle | [T47](M2-T47-comparison.md#a-lifecycle) faster observed Start on comparable successful launches, controller and PnP differences | Guard each interactive boundary. No credit for early Windows 2000 exit. |
| Storage | NT6 RunOS to VBox write ratio 0.43 and 0.47, read 0.56 and 0.64. XP optical deficit repeated | High candidate value. Attribute by controller, transfer and interrupt before changing DMA boundaries. |
| Network | [Release](M2-T47-comparison.md#release-network-check) XP 39.15 MiB/s vs previous 2.30. All four UDP medians below 0.7 ms | Preserve burst handling. Vista throughput falls on both release observations, not on the diagnostic. Separate variation from loss. |
| VGA | [Device pairs](M2-T47-comparison.md#legacy-device-pairs) repeat slow status and scalar reads vs VBox, faster repeated fills | Keep latch and blank semantics. Do not project to desktop animation. |

First isolate single-VP work. Use checked results, independent work counts,
host elapsed time and explicit timing boundaries. Keep first touch separate
from steady access and actual exits separate from guest computation.
No change to release, disk images or VM settings at admission.
