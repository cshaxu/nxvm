# M2 T45 Single-VP execution, clocks and scheduling

## S1 measurement ledger

Use the [proposal](../proposals/m2-single-vp-performance.md) and
[T44 release](M2-T44-glass.md#s29-disposition). Keep release ROI
sampling separate from instrumented issue and scan intervals.
All rows open at admission. Require a measurement or justified
exclusion before closing each applicable guest and transition.

| Stage | Guests and transition | Evidence and owner |
| --- | --- | --- |
| 1 Time | Win7 SP1 and Vista SP2 motion to visible change | S28 P71 and S29. RunOS correlate waits and motion |
| 2 Exits | All four, active work to re-entry | WHP and Machine measure per operation |
| 3 Continuation | All four, PIO and MMIO to resume | WHP compare useful steps and native cost |
| 4 Clocks | All four, boot, busy, idle, pause and resume | Board and WHP reconcile drift and deadlines |
| 5 IRQ | PIC and APIC guests, pending to service and reset | Board and Machine trace masking and delivery |
| 6 Halt | All four, quiet desktop to control input | Machine and devices attribute wakes and CPU |
| 7 Stalls | Vista SP2 overlap, resize and background activity | RunOS identify long gaps including S29 300.792 ms |
| 8 Qualification | Win2000, XP, Vista SP2, Win7 SP1 cold start through shutdown | Product acceptance and T46 handoff |

## S1 P2 Release tail attribution

Read the S29 release29w and release29v ROI logs and guest records
from the archive for 03e73fb599. No VM or control run. Host gaps
span consecutive changed 540 by 160 BitBlt samples at nominal 120 Hz.
All 70 Win7 gaps above 33.3 ms and 151 of 153 Vista gaps had no
sampling interval above 16.67 ms. All gaps over 50 ms met that
sampling bound. The worst Win7 and Vista gaps included seven and
35 unchanged samples with maximum spacing 9.116 and 10.638 ms.
The Vista 300.792 ms gap included 296.875 ms of process CPU at
coarse accounting resolution. This excludes a sampler outage or
an entirely inactive process. Thread ownership remains unknown.

Guest records use 3599 consecutive end-marker intervals from moves
480 through 4079. Scale shifted TSC by total multimedia elapsed time
over final shifted TSC. Partition each interval into accumulated
Sleep calls, remaining pre-move time, SetWindowPos and post-move
queries. Count each once by its largest part. Zero timing API failures.

| Guest and limit | Intervals | Sleep largest | Move largest | Sleep / other pre / move / post totals in ms |
| --- | ---: | ---: | ---: | --- |
| Win7 above 33.3 ms | 10 | 9 | 1 | 419.91 / 14.40 / 24.67 / 0.36 |
| Win7 above 50 ms | 4 | 4 | 0 | 215.31 / 0.03 / 3.21 / 0.13 |
| Vista above 33.3 ms | 83 | 15 | 68 | 1537.07 / 0.95 / 2910.20 / 99.77 |
| Vista above 50 ms | 41 | 2 | 39 | 837.40 / 0.64 / 2088.67 / 27.18 |

Vista move 3270 spanned 286.362 ms including 272.505 in Sleep
and 13.777 in SetWindowPos. Move 2482 spent 59.188 of 84.560
ms in SetWindowPos. Win7 move 1270 spent 54.755 of 55.885 ms
in Sleep. These are wall intervals, including descheduling.
Do not equate Sleep with one wait or attribute a whole move to GPU
work. The two clocks lack an exact common origin. Do not pair
individual guest and host gaps solely by duration or sum the rows.

Next separate Vista synchronous window handling from waits for CPU
and Win7 timer expiry from dispatch using aligned thread events.
Keep the P71 lifetime barrier. No production or release change.
