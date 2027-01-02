# M2 T45 Single-VP execution, clocks and scheduling

## S1 measurement ledger

Use the [proposal](../proposals/m2-single-vp-performance.md) and
[T44 release](M2-T44-glass.md#s29-disposition). Keep release ROI
sampling separate from instrumented issue and scan intervals.
All rows open at admission. Require a measurement or justified
exclusion before closing each applicable guest and transition.

| Stage | Guests and transition | Evidence and owner |
| --- | --- | --- |
| 1 Time | Win7 SP1 and Vista SP2 motion to visible change | S1 P2-P6 measured. WHP owns exit timing next |
| 2 Exits | All four, active work to re-entry | S2 P2-P4. S3 owns transfer pricing, S6 waits |
| 3 Continuation | All four, PIO and MMIO to resume | S3 P2-P6. S8 retains four-guest lifecycle checks |
| 4 Clocks | All four, boot, busy, idle, pause and resume | S4 P2 and P10. S5 owns IRQ delivery, S8 retains QPF checks |
| 5 IRQ | PIC and APIC guests, pending to service and reset | S5 P2 through P5 measured. S8 retains reset failures |
| 6 Halt | All four, quiet desktop to control input | S6 P2-P3. S7 owns background attribution, S8 all four lifecycles |
| 7 Stalls | Vista SP2 overlap, resize and background activity | S1 and S7 P2-P7 bound delays. S29 300.792 ms thread identity unresolved |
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

## S1 P3 Vista uptime and scheduler cohorts

Reconcile info60v, info61v, boot62v and align63v against release29v.
The four diagnostic captures reported no lost events and had 38,
27, 39 and 27 recorded intervals of both kinds, below the 125 limit.
Select odd rows (move call), indices 481 through 4079. The logger
only charged calls over 30 ms. Match the leading scheduled thread
by the run's own service and process tables. Use the named service
only to identify a shared process. Neither service identity nor
the thread initiating a read follows from this association.

| Leading process group | Calls | Scheduled total ms | Leading thread ms | File reads | Disk reads initiated |
| --- | ---: | ---: | ---: | ---: | ---: |
| Audiosrv, Dhcp, Eventlog, lmhosts and wscsvc | 60 | 3294.51 | 1999.19 | 12946 | 9 |
| UxSms and nine peers | 19 | 953.00 | 817.16 | 918 | 918 |
| Schedule and peers | 8 | 388.71 | 133.97 | 722 | 0 |
| Other | 6 | 441.94 | 359.16 | 34 | 29 |

Read counts include all threads in the interval. In 54 of the first
60 there was no disk read initiation. In all 19 of the second group
the counts matched and the leading thread exceeded half the charged
time. Do not treat all 93 as disk stalls or graphics work.

Estimate uptime by adding initial GetTickCount to the scaled TSC
entry marker from P2. First group entries span 130.89 to 135.40 s,
second 120.23 to 121.18 s and third 119.99 to 131.60 s. The four
captures agree on these separate phases. Release Vista started at
47.484 s. Its central indices include 42 moves over 30 ms, 38 at
55.56 to 90.11 s and four at 111.31 to 115.16 s. No overlap with
those three observed clusters. Release move 3270 ended near 102.20 s,
consistent with the separate T44 P63 rundown window, with no direct
thread proof in this release. Collect earlier switch evidence for
the 55 to 90 s interval before targeting a service or disk path.

## S1 P4 Early Vista guest scheduling

Rebuilt the Vista 1.18 addon and allocation, runtime, mode and
transfer checks. Reused the P63 logger with the published P12
host on one VP, 2 GiB, isolated networking and 256 MiB VRAM.
Vista SP2 Overlay, driver and composition checked after restart.
Normal exit zero. No services, policy, installation or host settings
persisted. Both 1920 by 1080 diagnostic runs returned 4560 movement
samples, zero DWM query errors and zero reported kernel events lost.
Logger and file activity add work. Do not replace release results.

early45v began at uptime 75.546 s after the elevation prompt.
The host sampler included the prompt. Reject that FPS window.
Four calls at 76.73 to 77.46 s were led by SearchProtocolHost,
SearchFilterHost and SearchIndexer. The 295.966 ms interval before
move 1579 had System thread 52 scheduled for 275.406 ms.

second45v started automatically after another restart at uptime
40.359 s to include the missing early phase. No reboot comparison.
Of 76 recorded intervals over 30 ms, eight preceded a call and
68 covered SetWindowPos. ETW switch accounting includes time
preempted by the host and interrupt work within each slice.

| Largest scheduled share during calls | Calls | Charged ms | Leader ms |
| --- | ---: | ---: | ---: |
| svchost 1004 thread 2800 | 53 | 2842.93 | 2314.08 |
| Same process thread 212 | 6 | 269.23 | 213.15 |
| System 72 | 3 | 232.09 | 193.75 |
| Search processes | 5 | 201.18 | 141.76 |
| DWM 1668 | 1 | 32.22 | 15.03 |

Thread 2800 led calls from 56.40 to 102.00 s. Its intervals
include 2538 file reads and 2981 disk read initiations across
all threads. PID 1004 hosted the UxSms group of ten including
SysMain. Neither service is individually identified. P3's later
cluster does not bound earlier activity of this group. Separate
thread activity and storage service time before changing RunOS.

Before move 3741 the 327.972 ms interval included 297.658 ms
charged to System 72. In the two captures peak intervals at
approximately 102 and 103 s uptime included 1559 and 1506 successful
name queries with System scheduled. BootCKCL reported 1676 and
1623 image rundown events in the corresponding 600 ms windows.
This reproduces P63's phase without proving exact attribution
of the uninstrumented S29 pause.

Second guest central movement indices 480 through 4079 had
3454 frame and 3608 refresh increments in 60.099 QPC seconds.
Independent 60 s host sample, 7199 observations, 3112 changes
(51.87/s), p95/p99/max 33.705/51.079/350.880 ms, 212 above
33.3 and 48 above 50 ms. Process CPU 61.172 s. No single-frame
pairing or speed improvement inferred. Preserve P2 release data.
Next isolate thread readiness, actual VP runtime and controller
work from charged slice wall time. No service suppression.

## S1 P5 Ready intervals and disk overlap

priority45v. Same P4 release, one VP, Vista SP2 Overlay, 1.18,
hardware Glass at 1920 by 1080. Rebuilt the guest addon and checks.
Combined P34 execution sampling with per-call scheduler accounting
and a set of pending disk reads. No scheduling or storage changes.
The temporary probe used Microsoft Win32 ETW documentation for
[CSwitch](https://learn.microsoft.com/en-us/windows/win32/etw/cswitch),
[ReadInit](https://learn.microsoft.com/en-us/windows/win32/etw/diskio-typegroup2)
and [Read](https://learn.microsoft.com/en-us/windows/win32/etw/diskio-typegroup1)
x86 fields only. No external code imported.

Uptime at start 40.546 s. All 4560 moves recorded in 76.002 s,
no DWM query or trace errors, lost events or out-of-order switch
and read times. 21824 ReadInit and Read pairs by IRP, maximum
17 outstanding. No collisions, missing pairs or outstanding at end.
Intersect each interval between events with SetWindowPos calls
above 30 ms by guest QPC. Count overlaps once regardless of depth.
Track switched-out mover state until switch-in. No standalone
mover ReadyThread events. Waiting here includes possible subsequent
ready time until resumption. Priorities are switch snapshots.

| ms except counts | Full trace | Indices 481 to 4079 |
| --- | ---: | ---: |
| Slow calls | 70 | 66 |
| Total | 3706.344 | 3513.660 |
| Mover scheduled | 61.432 | 55.707 |
| Off after switching out Ready | 3623.873 | 3457.953 |
| Off after switching out Waiting | 21.039 | 0 |
| Ready with equal priority successor slices | 2949.023 | 2829.116 |
| Ready with higher priority slices | 674.849 | 628.837 |
| Any pending read | 1958.355 | 1933.104 |
| Ready intersecting pending reads | 1944.974 | 1919.722 |

All 70 state sums reconcile to the tick. 505 mover switch-outs
inside these calls. 61 calls had seven each. Every call spent
over half its time off after Ready. Equal priority accounted for
81.38 percent of Ready time. No lower priority slices observed.
Read overlap leaves 1678.899 ms Ready with no pending disk read.
Do not charge all overlap to storage or all Ready time to DWM.

TID 2796 in the ten-service PID 992 led at 2339.468 scheduled ms
and initiated 3352 of 3567 reads inside these calls. Its 20729
read initiations across the trace agreed with the scheduled thread.
1919 of its 2339 profile samples in slow calls mapped to HAL and
four to sysmain.dll. All threads together had 2561 HAL samples
out of 3689. This corroborates the P34 pattern. An interrupted
instruction in HAL cannot identify a specific port or assign
exclusive CPU cost. Use T44 S28 P12 and the VP counter evidence
to prioritize exit handling over delaying read completion.
Retain real read visibility, device timing and service policy.

Independent 60 s ROI, 7200 samples, 3244 changes, 54.07/s.
Gap p95/p99/max 32.964/65.936/200.769 ms. 145 above 33.3 and
55 above 50 ms. Process CPU 60.469 s. Profile interrupts and trace
writes included. No acceptance or throughput claim. Normal S5 and
process exit zero. No change to the installed image.

## S1 disposition

P6 reconciles T44 boot68w and boot68v only. Select consecutive
counter endpoints wholly inside the central host minute and use
guest TSC aligned to those endpoints for move entry and return.
No mixing with P5 ETW or the S29 release. Single VP 1080p Glass.

| ms unless marked | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Endpoint span | 59964.28 | 59965.78 |
| Inside RunVP calls | 35286.83 | 36423.69 |
| Outside calls by subtraction | 24677.45 | 23542.09 |
| VP runtime within calls | 11044.26 | 14283.38 |
| Of which hypervisor | 3911.54 | 5356.12 |
| Call wall without VP runtime | 24242.57 | 22140.31 |
| Machine thread CPU, coarse and overlapping | 37500 | 35687.5 |
| Native calls / PM reads | 316866 / 23 | 684171 / 383005 |
| Flip gaps in 3599 complete scan intervals | 119 | 118 |
| No first issue in those gaps | 110 | 114 |
| Of those overlapping a move above 30 ms | 0 | 26 |
| Longest consecutive gap count | 1 | 13 |
| Visible changes per second | 57.88 | 57.88 |
| Visible gap p95 / p99 / max | 18.814 / 33.708 / 51.016 | 18.605 / 34.073 / 234.475 |

Use half-open scan intervals. Exclude initial ROI sample. No VP
runtime delta exceeded its call wall delta. Host work, driver waits
and scheduling remain mixed inside the residuals. P71 timer drain
did not overlap any of its 107 Win7 gaps above 33.3 ms. Preserve
the lifetime barrier. P2 shows the release sampler did not stall
for a whole refresh in the worst gaps. P5 shows the Vista mover
usually left the CPU Ready during slow calls. No thread scheduling
inference from a missing issue alone.

Vista nine complete slow moves totalled 535.39 ms. Thirteen whole
counter bins covered 326.36 ms. In the longest move at 27162.947
to 27355.477 ms, seven interior bins cover 175.71 ms. Of 12643
calls, 12006 returned a PM read, with no HLT. Call wall 132.69 ms,
VP runtime 75.90 including hypervisor 44.78, 56.79 residual inside
and 43.02 outside. Even removing all outside work would leave a
substantial stall. The counts cannot price a single read. T44 P35
already measured only 115.56 ms of disk service in 2209 ms of slow
calls in its different trace. Do not delay completion.

S1 attribution delivered. S2 first isolate repeated port retirement,
register transfer and native re-entry from necessary VP execution.
Treat Win7 separately. Its missing issues require clock and wake
analysis even if Vista port overhead falls. Keep all proposal
targets open. No production changes, release or new control run.

## S2 P2 Vista scalar cost

Diagnostic only. Use P1's current Ninja release objects and a temporary
executor translation unit with QPC marks. No host or guest release edit.
Vista SP2 Overlay, single VP, isolated, 2 GiB RAM and 256 MiB VRAM,
1.18 addon rebuilt and checked. Native 1920 by 1080 at 60 Hz,
overlapping Glass. 4560 movements and zero timing query errors.
Central index frame and refresh deltas 3605/3605 with 3316 distinct
frame values. Host 7200 samples and 3370 changes in 60 s, 56.17/s,
p95/p99/max 19.813/49.175/232.738 ms. 106 over 33.3 and 27 over
50 ms. Process CPU 57.109 s. Normal shutdown zero.

Measure adjacent markers from native entry to next entry by exit
category. Group on RunVP return into 25 ms bins. Include 2399 whole
bins within the host minute. Stages sum to 59973.756 ms for a
59975 ms selection. Boundary calls and following work are charged
whole by return time. Markers add overhead. Exit processing includes
all software fallback unless it enters the direct scalar path.

| Observed wall ms | All | PM 608h | PM in eight dense bins |
| --- | ---: | ---: | ---: |
| Returns, count | 989953 | 430270 | 11717 |
| RunVP | 31011.245 | 13051.919 | 138.321 |
| Return to scalar device | 288.457 | 180.779 | 4.319 |
| Scalar device transfer | 218.308 | 92.527 | 1.886 |
| Prepare retirement | 45.846 | 24.209 | 0.585 |
| Scalar register set path | 171.792 | 100.281 | 2.316 |
| Rest of exit processing | 1176.602 | 25.909 | 0.633 |
| Exit processed to next begin | 26898.544 | 1740.976 | 20.293 |
| Begin to native call | 162.962 | 62.294 | 1.527 |

The longest ROI gap ran from 56243.418 through 56476.156 ms.
Nine full bins by return timestamp account for 225.378 ms,
including 162.441 inside RunVP. Only eight bins in the whole
minute exceeded 1000 PM returns each and all occur in this gap.
The dense PM subset accounts for 169.880 ms. Device plus register
work is 4.202 ms. The register path already groups RIP and RAX.
Only three of those PM exits ended with continuation budget left.
Do not treat that count as successful software instructions.
Calls ending on PM include real guest computation and WHP work.

The interval after exit processing includes device settlement,
graphics, host waits, possible software steps, interrupt delivery
and preparation for the next native turn. It is neither all Machine
CPU nor all avoidable. 2494 PM intervals here exceeded 100 us.
The 831 PM bins without such a long interval include 141632 reads
and 273.521 ms in the same stage. 29155 native cancellations in
the whole trace spent 10643.455 ms inside their preceding calls.
Those calls include waits. Do not add this figure to RunVP total.

Prioritize distinguishing elapsed-tick publication, next-deadline
observation and wake preparation from gaps between Machine budgets.
Preserve the timer sample, hardware status edges, register and IRQ
semantics. No justification to cache timer values or delay DMA.

## S2 P3 Vista re-entry split

After P2 05841d137d instrumented the executor and Machine in the
temporary build only. Same Vista SP2 Overlay scene. Clean exit zero.
Charge from exit completion to the next begin attempt to the preceding
exit, including intervening software turns. Accumulate QPC deltas on
the Machine thread in 2399 whole 25 ms bins by completion timestamp.
These are instrumented wall intervals including marker and scheduling
costs. Do not subtract P2 from P3 or sum the two experiments.

| Stage, ms | All | PM | Other ports | Cancellation | Other exits |
| --- | ---: | ---: | ---: | ---: | ---: |
| Returns, count | 993919 | 431562 | 422835 | 31111 | 108411 |
| Finish and poll accounting | 177.377 | 73.898 | 67.475 | 15.457 | 20.547 |
| Publish elapsed ticks | 941.361 | 289.675 | 417.792 | 139.427 | 94.467 |
| Budget loop and device arbitration | 97.052 | 26.717 | 46.599 | 8.278 | 15.458 |
| Scheduled call boundary | 66.465 | 20.950 | 36.805 | 2.089 | 6.621 |
| Initial interval selection | 200.065 | 65.729 | 66.917 | 12.408 | 55.011 |
| Clock and management entry | 125.652 | 40.130 | 69.345 | 3.872 | 12.305 |
| Refresh, interrupts and continuation to next marker | 5716.859 | 182.043 | 4966.814 | 294.142 | 273.860 |
| Flush and fallback deadline | 110.224 | 21.682 | 78.851 | 2.077 | 7.614 |
| Budget return to next execution budget | 18184.675 | 1100.518 | 2419.063 | 2323.635 | 12341.459 |
| Total | 25619.730 | 1821.344 | 8169.661 | 2801.385 | 12827.341 |

The last interval includes the budget epilogue, driver work, waits
and next prologue. Counts of exits from the budget loop were 108630
including 14345 after PM. A returned budget does not prove a thread
switch. Per PM return 4.22 us includes 2.55 us across budgets and
0.67 us publishing time. The initial interval costs 0.15 us and
observes state after arbitration and device advance. Reusing the
pre-advance deadline would lose state changes. Do not cache it.
The 4966.814 ms bucket includes successful software steps through
their next publication marker. Measure useful steps separately in S3.
No attribution of this bucket solely to interrupts.

The guest recorded 4560 moves, no query errors and 3619 frame and
refresh increments with 3213 distinct frame readings in the central
index range. The host saw 3184 changes in 6024 samples, 53.07/s,
p95/p99/max 33.320/50.144/202.099 ms, 161 above 33.3 and 35 above
50 ms. Process CPU 52.391 s. Sampling missed slots, 182 intervals
exceeded 16.67 ms, maximum 26.793 ms. Do not rank release performance
by this diagnostic. The longest unchanged gap at 55.177 s contained
12 intermediate unchanged readings. Its seven full bins cover 11759
exits and 10999 PM reads. PM budget returns took 6.856 ms and PM tick
publication 4.149 ms. Neither accounts for most of this stall.
Keep the S1 guest scheduling evidence and S7 investigation open.

## S2 disposition

P1 5186a22b72, P2 05841d137d, P3 13704dba43. P4 separates
Win7 SP1 on the same one-VP native 1080p overlapping Glass workload,
temporary 1.18 addon and Overlay, normal exit zero. Of 329017 native
returns grouped by completion within 2399 whole bins, 23 were PM,
149405 other ports, 39501 cancellations and 140088 other exits.
Budget crossings consumed 21063.465 ms across 83417 loop departures,
including 4500.372 after cancellation. Preserve the yield check and
timer lifetime barrier. An exit category alone cannot own downstream
waits, graphics service or other device callbacks.

| Post-exit phase | Wall ms | Mean us per indicated event |
| --- | ---: | ---: |
| Time publication per native return | 774.537 | 2.354 |
| Initial interval selection per native return | 127.935 | 0.389 |
| Refresh and interrupt preparation per native return | 1216.970 | 3.699 |
| Successful continuation per transfer, 133199 | 1578.129 | 11.848 |
| Uncompleted continuation per attempt, 39544 | 828.025 | 20.939 |

Success and miss measure store_next including nested device and
translation work. Repeated passes accumulate against the preceding
native return. No inference that a miss failed the guest operation.
Other ports account for 132908 successes and 39257 misses taking
1558.450 and 812.381 ms respectively. The rest follow non-port,
non-cancellation exits. Separate useful prefixes and terminal probes
in S3 before changing admission. Do not extrapolate this split to P3.

Guest 4560 moves, zero query errors, central frame and refresh deltas
3611 and 3612 with 3414 distinct frame samples. Host 7200 samples,
maximum spacing 14.012 ms, 3392 changes or 56.53/s. Interval p95,
p99 and max 26.627, 34.517 and 75.544 ms. 99 over 33.3 ms, eight
over 50 ms. Process CPU 48.531 s. No steady 60 claim.

[Windows 2000 and XP history](M2-T36-vista.md#s24-through-s26-whp-decisions)
records 150738 and 254432 VP calls with 1375 and 2252 ms of
continuation in S26 across startup and shutdown. Retain as workload
context only. Neither has this Glass workload. S3 owns paging and
transfer pricing, S5 interrupt readiness and S6 cross-budget waits.
S8 retains current-build lifecycle checks on all four. S2 found no
safe redundant retirement, deadline or cancellation operation to
remove. No production, ABI, release, frozen or persistent media
changes. Temporary markers excluded from product builds.

## S3 P2 Terminal search

After P1 28cde3e7ac, temporary per-attempt QPC around store_next.
Win7 SP1 single VP, 1080p overlapping Glass, isolated Overlay, clean
exit. The bounded trace filled 80.150 s after host sampling began.
It starts 159.498 s before that point and includes the full minute.
No shutdown inference. Count by originating native RIP and port.
A continued transfer can use a different port. Failed probes return
to hardware at the committed cursor.

| Attempt | Count | Wall ms |
| --- | ---: | ---: |
| First completed | 44418 | 1425.87 |
| Later completed | 92125 | 131.11 |
| First uncompleted | 67 | 5.28 |
| Later uncompleted | 40774 | 808.09 |

Origin 83a1911b on port 70h accounts for 42041 first completions
and 83768 subsequent ones. All 40211 observed probes after the third
success stopped with eight charged steps and two walks, 789.63 ms
including 14.06 ms across 88 calls longer than 100 us. No fourth
transfer succeeded there. This does not establish a fixed transfer
limit or prove why the existing accumulator hint missed.

7187 host samples, 3417 changes, 56.95/s. Intervals p95/p99/max
22.680/34.193/67.202 ms, 97 above 33.3 and nine above 50 ms.
Process CPU 44.438 s. Central movement frame and refresh increments
3609 each, 3426 distinct frame samples. Diagnostic only.

Ledger stage 3. Shared x86-core-whp and its store tests serve RunOS
through app-runos. Extend existing protected scalar suffix pricing
to a failed search at the best committed prefix. No guest IP, port,
opcode or length special case. Keep cheap stops, retry, credit, IRQ,
translation and completed device effects. Check PIO and MMIO paths,
both paging modes and real-mode exclusions.

## S3 Candidate measurements

Shared WHP now prices a failed search only when it directly follows
the best committed prefix and the whole grant still pays for itself.
No transfer or register write occurs on a predicted cut. The original
IP and remaining count must match. Ordinary expiry retries. Real-mode
DX, strings, blocked entries and fault paths keep their old behavior.

The first candidate admitted losing grants. Across the initial 49 s
of each Win7 motion sample, 70h uncompleted suffix time fell from
646.98 to 27.13 ms, but 71h first completions grew from 122 to 15546.
New cooldown could protect an otherwise losing grant against backoff.
The candidate trace ended at 49.814 s. Its independent 60 s ROI gave
56.55/s, p95/p99/max 32.283/34.154/67.305 ms. Reject that change.

With the budget guard, 71h first completions were 128 in 49 s and
70h uncompleted suffix time 28.35 ms. Later 70h successes per first
were 67271/33875 versus 68473/34491 at P2. In 60 s, after three
successes 38827 attempts took no new steps or walks and 1252 searched.
All origins together spent 50.73 ms on 40667 uncompleted tails,
including hint hits, against P2 808.09 ms on 40774. No inference
that all time saved becomes additional frame capacity.

Instrumented single-VP 1920 by 1080 overlapping Glass, Overlay,
4560 movements each and normal exits. Separate index and host windows.

| Diagnostic | Win7 SP1 | Vista SP2 | Vista ring |
| --- | ---: | ---: | ---: |
| Frame / refresh increments | 3604/3604 | 3607/3607 | 3609/3609 |
| Distinct central frame readings | 3473 | 3320 | 3259 |
| Host samples / changes | 7200/3487 | 5492/3366 | 7199/3311 |
| Changes/s | 58.12 | 56.10 | 55.18 |
| p95 / p99 ms | 24.771/33.774 | 31.145/47.213 | 32.463/49.514 |
| Maximum ms | 51.393 | 251.506 | 207.520 |
| Above 33.3 / 50 ms | 49/4 | 88/21 | 127/28 |
| Process CPU s | 51.484 | 54.563 | 53.094 |

Win7 P2 CPU was 44.438 s and p95 was 22.680 ms. Preserve both
worsenings despite fewer long intervals. No attribution of whole
process CPU to store_next and no overall performance pass. Vista
sampling lost slots but the 251.506 ms gap includes 29 unchanged
readings. The first attempt trace filled 43.316 s before motion.
A ring of identical capacity recovered the missing coverage without
changing the candidate. In the ring, 40573 probes after three 70h
successes took no further steps, 1308 retried. An origin at C064h
spent 2088 ms across 25186 first successes with 35 steps and nine
walks on average. Preserve 155362 subsequent successes there. No
evidence that skipping this productive group helps the desktop.

Initial local smoke ran directly and does not qualify. Repeated on
the private launcher, then verified the guarded version there with
the losing grant regression. Canonical delivery remains required.

## S3 disposition

Admission 28cde3e7ac, origin evidence 2b7f1a0ad3 and candidate
accounting ff7cba079e. Shared e80f1a7075 delivered the pricing and
regressions. NXVM ed17222828 published default, OB300 and PC110 WHP
modules. RunOS 075a0e69fd published runoswhp.dll and established
the accepted baseline. The other twelve receivers stayed unchanged.

From 03e73fb599, build run-aa7d32ce-4ed5-46f5-8e9c-cebfb8ea9ed5
38.989 s including 29.823 s build. Publication
run-5b888954-73a9-46dd-b53e-2202b5dfd699 6.356 s. Full test
run-bde200e7-1cb1-414e-b07a-4dd2431244ac 166.149 s failed in
guest-pci after two PCI CHECKED lines at host reset. Execution 5,
VP 7, FFFFFFF0 before Reset. Similar reset failures predate this
change. The DOS real-mode path is outside the modified protected
scalar predicate. Root cause remains open for S5 and S8. Same
publication run-c945cabd-2884-4c18-8035-97b2786137d7 24.509 s
retained passes and completed L1 9/9, L2 8/8, L3 41/41 and gate
1/1. No timeout change. No second build. Full Windows tests used
private desktops. The first commit command split the message and
the next owner first referenced the stale test parent. Both failed
before commit. Exact argument passing and chained push receipts
restored handoff without repeating qualification.

Shared production +6/-4 lines and shared tests +36, excluding hashes.
No private App code or ABI delta. Keep the measured suffix saving,
preserve the open CPU and tail differences. Current Win2000 and XP
cold lifecycle checks remain in S8. Next cover time sources in S4.

## S4 P2 Clock rate versus application issue cadence

Reused the eight S2 and S3 diagnostic motion records. All have
composition enabled, 4560 movements and zero DWM timing query errors.
No new VM or control. Use movement indices 480 through 4079 inclusive,
not the separately aligned host observation window. Convert the
stored TSC deltas in units of 256 cycles using the T44 host calibration
of 1996214 cycles/ms. This is an estimate on the same machine, not
a fresh independent host calibration. The last column compares the
entire record's TSC span with timeGetTime elapsed.

| Record | QPF Hz | QPC Hz estimated | Refresh delta | Adjacent same refresh | TSC minus multimedia ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| vista45 | 3579545 | 3579545.9 | 3605 | 284 | 188.6 |
| vista46 | 3579545 | 3579546.1 | 3619 | 387 | 632.5 |
| win47 | 1949814 | 1949427.7 | 3612 | 186 | 318.6 |
| win53 | 1949863 | 1949427.7 | 3609 | 174 | 231.7 |
| win54 | 1950107 | 1949427.7 | 3608 | 239 | 256.2 |
| win55 | 1949873 | 1949427.8 | 3604 | 127 | 101.6 |
| vista56 | 3579545 | 3579546.2 | 3607 | 281 | 165.1 |
| vista57 | 3579545 | 3579546.4 | 3609 | 341 | 356.4 |

Divide unsigned QPC delta by the elapsed TSC at SetWindowPos return.
For each of six successive 600-entry groups, bracket the first and
last QPC reads between return and post-query TSC, choosing endpoints
with brackets below 150 us. Allowing one stored TSC unit per endpoint,
all segment estimates lie within 1949401 to 1949453 Hz on Win7 and
3579500 to 3579599 Hz on Vista. Consistent with TSC/1024 and PM
respectively. Worst full interval error against QPF here is 0.035%.
The older T44 P67 boot still exceeds 0.1%. Common TSC dependence
cannot establish absolute host accuracy. QPF does not set the probe's
multimedia schedule. The latter trails elapsed time even on Vista.

### Timing limit before composition

For an ideal fixed 60 Hz grid, partition the recorded call entry
times into refresh periods. Sweep every possible phase by sorting
entry residues modulo one period and processing ties together.
Count successive entries in one cell. Each such pair consumes just
one distinct issue period. The minimum across phases was 40 for
win55 and 166/178 for vista56/57 out of 3599 intervals. Even the best
constant phase misses the 59.5/s issue density target for those
traces. This model tests the issue schedule only. A delayed call can
complete in a different period. Neither these pairs nor identical
DWM refresh observations count physical frame drops.

| Trace | Entry gaps over two periods | Prior SetWindowPos alone over two | After prior query until entry alone over two | Max call ms | Max after query ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| win55 | 4 | 0 | 4 | 11.878 | 49.859 |
| vista56 | 57 | 48 | 5 | 60.282 | 252.609 |
| vista57 | 56 | 47 | 3 | 207.500 | 58.024 |

The last interval includes Sleep, message processing and scheduling.
The call itself can also be descheduled. In win55, 105 of 127 repeated
refresh observations followed entry intervals under 16 ms. On Vista
the longest gap moved between the two phases across boots. Preserve
the workload. A fixed clock offset or faster GPU alone cannot make
these recorded issue times uniform. Track interrupt delivery and
sleep return separately from the S7 ready-thread stalls. No release,
code or ABI change.

## S4 P3 through P8 Desktop scaling

Owner approved restoring the desktop coordinate system for workspace
queries. Scope amendment 289e61bab9. Shared 46313769f4 removes one
process-wide DPI setting from exe_nxvm_workspace and updates its
manifest. The host still measures the available area less the normal
window frame. RunOS calls before launch to seed the board display
hint. The viewport still takes precedence once available. The other
backends and the SoftPC checkout do not invoke this service. No
per-product or machine switch, extra state, ABI change or policy
check. No guest driver or VM image change. RunOS native integration
uses the same ambient coordinate system. Its pixel, input and window
assertions remain in place.

Against SoftPC b23aecea2036ab6a49df1018fc554dcb0c4e0235 only
src/exe-nxvm changed among the twelve pinned trees. Its new tree is
a09cab03e33ee86893e7b9d0d813a3c959b65db5. The source commit preceded
qualification locally because the freeze check reads HEAD. The NXVM
snapshot retains the import base and identifies the local correction.
No write to SoftPC.

Windows build run-d48ff66b-2af7-4060-935b-f7b47c6b1a5c
36.769 s including 27.636 s building. Publication
run-c50a99aa-d8cf-4a8f-82ae-423224143517 7.676 s, 16 images.
Full test run-ae3add21-168c-469f-bc36-c0a1bfea8080 196.386 s.
DOS guest-qualify finished the reboot, readback and quit but reset
took 1418.651 ms against 1000 ms. Keep the unexplained timing miss
for S5 alongside the separate S3 reset failure. Same publication,
unchanged threshold, resume run-9e4760c6-65fc-431c-92e1-4983cb6f543d
40.335 s passed L0 256, L1 867, L2 224, L3 162, gates 17 and
foundation 25. Retained successes. The successful XML truncated
the detailed reset time. NXVM 118796bf6c, MyNES 7c73a37ef2,
MyRaidenII 104b891cf8 and RunOS c7389aa152 pushed and verified.
Reviewed shared API ownership, one-way UI boundary, no duplication,
smaller operation count, readability, performance scope, unchanged
test assertions and receiver consistency.

Win7 SP1 Overlay, byte-matched published host and WHP module. On a
1920 by 1080 desktop at 144 DPI, the window reports 96 DPI. The
logical desktop is 1280 by 720. Logical client 664 by 521, maximized
1280 by 649, restored 664 by 521. Physical client 996 by 781,
1920 by 973, 996 by 781. Reading a logical window DC with physical
dimensions produced black padding. A physical desktop capture of the
raised client confirmed scaling. Normal S5 exit zero. These are
window measurements only. Keep native 1080p performance separate.

Before the DPI change, a temporary Win7 clock probe read 99 VP
timestamps successfully. From board second 20 to 95 host QPC,
estimated TSC and Machine elapsed were 74999.418, 74999.398 and
74999.436 ms. Includes attempted hotkey input. No confirmed pause
until shutdown. Do not use this as pause or uninterrupted idle
evidence. S4 timing investigation remains active.

## S4 P10 Partition and board clocks

Temporary instrumentation of the current RunOS control integration
fixture and WHP executor, private desktop. The neutral fixture normally
uses only host service. Add local APIC capability as in pc.c, sample
the virtual TSC on both sides of partition suspend and resume and
extend the pause and resumed observation. All original functional
assertions retained. The initial shell quoting error preceded launch.

| Fixture | Paused host ms bounded by QPC | Paused TSC delta | Host after resume ms | Estimated TSC ms |
| --- | ---: | ---: | ---: | ---: |
| Masked HLT | 254.118 to 254.183 | 0 | 265.483 to 265.525 | 265.323 |
| Busy | 252.613 to 252.663 | 0 | 251.420 to 251.440 | 251.331 |

The resumed intervals start after the partition time request and
include the wait for VP entry. Endpoints bracket register reads.
Machine ticks remained frozen in the paused assertions. The same
TSC values before and after each resume request are consistent with
the ready VP relying on native entry to resume partition time.
The HLT path also advances while the active Machine waits. No
evidence for restoring per-budget suspend in active sessions.

### Boot and settled desktop

One serial cold Overlay per system, one VP, 2 GiB, isolated network,
256 MiB VRAM, PCscsi on NT5 and LSI on NT6. No motion generator.
Temporary release-derived WHP diagnostics count actual PIT and RTC
domain advances, periodic events with PIE set, events coalesced into
PF, register C reads containing PF, PM reads and the last PM source
time and full count. Sample before a Machine budget on crossing a
whole Machine second. Bracket VP TSC with host QPC. No guest edits.

All periodic samples agree exactly with floor(Machine ns times Hz
divided by one billion) at 1193182 and 32768 Hz and the last PM
count agrees with floor(sampled ns times 3579545 divided by one
billion) before port masking. This tests progression, not guest
acceptance of interrupts. The 20 to 45 second window is a desktop
observation, not proof of inactivity. Host spans use the start of
each TSC read. Do not include the early boot TSC epoch change.

| System | PM reads 5 to 20 s | PM reads 20 to 45 s | Periodic events / merged 20 to 45 s | Machine minus host ms | TSC estimate minus host ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Windows 2000 | 44367 | 556 | 0 / 0 | +0.254 | -0.007 |
| XP | 27381 | 4789 | 0 / 0 | -0.382 | -0.009 |
| Vista SP2 | 109925 | 70977 | 1600 / 0 | -0.105 | -0.007 |
| Win7 SP1 | 6 | 11 | 1600 / 0 | +0.022 | -0.007 |

All 239 whole-second observations returned success, maximum QPC
bracket 98 us. The sampled TSC moved backwards between seconds 2
and 3 on Win7 and 3 and 4 on Vista. Do not infer which component
set the epoch or use these spans to estimate frequency. The two
NT5 guests saw no enabled periodic events between seconds 5 and
45. On Vista the first interval had 3354 such events and eight
merges. In the second it had 62628 PM reads in ten seconds then
8349 in fifteen, without a single merge. PM demand alone cannot
identify a missed interrupt. The NT6 desktop rate here was 64 Hz,
not the 1024 Hz motion workload described in T44 S28 P53.

All four reached desktop and exited normally on X. A sequencing
check at second 42 correctly prevented the XP launch before Win7
had stopped. After the same Win7 session exited, XP started.
No comparison boot or original disk write. No permanent probe,
test, release or ABI change in P10.

## S4 disposition

Keep the workspace correction and the unchanged active-time model.
The absolute board ratios, masked halt and busy pause observations
do not justify changing the clock speed. The T44 P67 QPF outlier
remains open. S5 owns the delivery side of the T44 P53 phase
loss, including host expiration, RTC PF already pending and delayed
acknowledgement. S6 owns wake work and S7 owns long runnable
intervals. S8 retains cold lifecycle checks, QPC measurement and
the full native-resolution challenge. These desktop probes do not
establish a frame rate or qualify a scaled window as 1080p.

## S5 P2 Service delay and PF coalescing

Reused T44 S28 P57 cols57w/v central 60 s. Native 1080p
overlapping Glass. Pair each first periodic flag assertion with
the next Register C read containing PF. Every matched read also
had IRQF. Group further elapsed periods before the read into
that pair. One boundary observation unmatched on Vista, no
overwritten open pairs. Do not count merged periods as independent
reads or infer the instruction at which the CPU accepted the IRQ.

| Metric | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Single-period pairs | 61323 | 61308 |
| Multi-period pairs / extra periods | 54 / 63 | 65 / 66 |
| Estimated next edge due by first assertion, multi-period | 42 | 41 |
| Of those, no new timer arm or budget return before second assertion | 31 | 28 |
| Estimated next edge due by first assertion, single-period | 4736 | 2534 |
| Of those, new arm requesting at most 100 us before read | 4729 | 2528 |
| Of those overdue single pairs, read within 250 us | 4567 | 2460 |

Estimate the periodic epoch as the minimum of observed assertion
time less cumulative periods at 1024 Hz. This lower envelope is
not an exact timestamp. Even with a late board, a VP opportunity
often separates register reads and avoids a merge. Preserve the
existing opportunity. P56 reduced merges but lost motion coverage.
Do not cap elapsed time or replay lost interrupts.

### Where the long single-period waits occur

Use 0.5 ms only to classify the archived data. Match the first
Machine timer arm between assertion and read, and a scan start or
staging rectangle marker anywhere in that interval. The two marker
classes did not overlap here. Sum wall intervals in ms.

| Metric | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Single pairs over 0.5 ms | 7838 | 4389 |
| With scan / staging / neither | 2752 / 5062 / 24 | 2364 / 2002 / 23 |
| Assertion to read total | 7581.87 | 3433.01 |
| Assertion to first arm total | 6764.71 | 2958.01 |
| Arm to read median ms | 0.086 | 0.087 |
| Scan subset, first arm total / nested scan to raster marker | 1783.44 / 720.62 | 1485.27 / 580.60 |
| Staging subset, first arm total / nested flush spans | 4974.51 / 2311.05 | 1465.59 / 819.51 |

Nested spans require both endpoints before the first arm. Includes
2635/2270 complete scan spans. Flush spans can include scheduling
and worker activity. Do not sum them with their enclosing time,
charge them to GPU execution or assume the entire interval is
avoidable. The timer arm comes before the next core call. These
long waits mostly accrue before it, so accelerating the final PIC
injection alone has limited reach. Only 5/21 multi-period pairs
included a scan or staging marker. Preserve the distinction between
merged flags and delay to software service. Prioritize the order
of actual device work, CPU opportunities and acknowledgements
over another adjustment to the wake duration. No code, release
or guest changes.

## S5 P3 and P4 Interrupts during scaled Glass motion

Owner requires ambient DPI throughout. P3 0a9f853a14 removed the
last explicit override from the guest Glass test. The Win7 and Vista
WDK builds and checks passed after the change. The Windows candidate
build run-f72e2859-6cd7-40ef-829d-0a2fa6c7572f took 40.211 s.
Publication run-74807ec5-4d72-4012-9b31-ed328499e5b2 preserved every
installed image for test-only inputs. Test run-3ca9ee09-0e01-4212-ac85-bb11c8a129d6
failed console, guest-pci and lease with machine status 7 before
the expected guest markers. This limit status is distinct from the
S3 execution error 5. No proof of memory exhaustion. Unchanged
resume run-b0e232c6-e2bf-4132-a465-c3b523a84712 reused discovery and
successful results. Passed 1 gate, 8 unit and 21 integration tests
in 25.908 s. Preserve all failures for reset and startup attribution.

The installed Win7 Overlay first reported RunWDM and RunUMD 1.9.
Its earlier physical 1080p diagnostic yielded 1815 frames per 3630
refreshes and 1242 visible changes after the first observation in
60 s. The helper and mode changed since then. Do not attribute
the difference to driver changes alone. Retired the separate DPI
launch override and removed awareness overrides from the sampling,
window and DPI probes. Confirmed that the logical client and capture
agree. The pre-fix physical capture of a logical DC had padding.

### Single VP delivery

Temporary instrumented host module from ae136a188c. Both installed
disks used Overlay with an in-session driver update and restart.
Checked RunWDM and RunUMD 1.18 and DWM on in each. 2 GiB RAM, 256 MiB
VRAM, isolated Ethernet, sidebar retained. Physical 1920 by 1080
at 150 percent, logical and guest 1280 by 720. These measurements
do not qualify native 1080p. Normal power off and exit zero for both.

| Overlapping motion | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Guest frame / refresh delta, movement 480 to 4079 | 3609/3609 | 3606/3606 |
| Repeated refresh counts in 3599 adjacent pairs | 160 | 244 |
| Host changed ROI after first observation in 60 s | 3422 | 3392 |
| Changes per second | 57.03 | 56.53 |
| Interval median / p95 / p99 ms | 16.722/26.367/33.799 | 16.732/25.763/47.826 |
| Intervals over 33.3 / 50 ms | 66/1 | 90/17 |
| Max interval / max sampler gap ms | 50.544/14.492 | 215.843/28.989 |
| Process CPU seconds during sampling | 39.109 | 48.625 |
| Guest movement intervals above 33.3 ms | 4 | 36 |
| Their mean duration / preceding SetWindowPos / Sleep spans ms | 47.862/1.185/46.636 | 56.984/53.434/2.764 |

Sample the moving region at nominal 120 Hz. The guest records all
4560 moves in 76 s. As in S1 scale shifted TSC by the full measured
multimedia duration. Spans include descheduling. Do not match guest
indices directly to host time. The internal event buffer covered
all 60 s on Win7 and only the first 52.003 s on Vista. The following
totals apply only to the recorded interval, without extrapolation.

| Internal host QPC events | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| RTC periodic flag to register C pairs | 61277 | 53155 |
| Additional periods on an already pending flag or within one update | 163 | 97 |
| Pairs containing vector 209 request | 61277 | 53155 |
| Pairs over 0.5 ms / aggregate ms | 7511/6904 | 4512/3765 |
| Of those, flag to vector request ms | 6150 | 3220 |
| Within that wait, GPU service / callback ms | 5126/772 | 2437/577 |
| Of those, vector request to read ms | 754 | 544 |
| NEXT_SCANOUT intervals over 33.3 ms / with merged periods | 75/7 | 75/7 |
| Longest interval ms / periodic reads / VSync ACKs | 52.366/53/3 | 214.012/220/13 |
| Longest flag to read in that interval ms | 1.597 | 1.235 |

The vector marker is at interrupt source take before WHP submission.
The register C marker records a read with PF set. Neither marks an
application wake. The slow subset always saw vector 209 first.
GPU service and callback intervals are nested wall time, including
possible preemption. They are not reclaimable CPU totals. Neither
worst interval lost a periodic flag, and no Vista flip gap over 50 ms
had a merge. The VP entered WHP 1061 and 13202 times during the two
worst intervals. Host timers and the display interrupt continued.
Do not defer all GPU work on a pending RTC edge or change IRQ priority.
S6 owns halted wake timing and S7 owns the long Vista application
calls. Both need to distinguish runnable delay from missing delivery.

## S5 P5 Display completion, PIC masking and reset

Use P4 event windows only. Each completed board operation has an
APIC vector 146 request and guest ACK. Four Win7 and six Vista
ACKs also included VSync. No overlapping unacknowledged completion
or fault marker. Measure wall time before the WHP call, at the
guest register write and at the APIC EOI exit.

| Metric | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Completion samples | 30676 | 20422 |
| Completion to ACK median / p95 / max ms | 0.120/0.250/3.896 | 0.143/0.278/1.660 |
| ACK to EOI median / p95 / max ms | 0.016/0.156/2.028 | 0.036/1.078/6.460 |
| ACK to EOI above 0.5 ms | 32 | 6069 |
| These intervals, cumulative ms / nested GPU service ms | 28.52/6.79 | 5011.32/4120.93 |
| Machine returns between completion and ACK | 1127 | 1039 |
| Return to next core call total in that interval ms | 14.67 | 20.78 |

The board promotes posted work at ACK and yields to Machine.
GPU service before EOI can therefore advance the next operation.
Do not charge its entire span to IRQ overhead. The last two rows
include other returns, not just writes to the second slot. No
evidence to postpone completed work or bypass the guest ACK.

### Reset boundaries

Private measurement objects on the candidate sources and existing
isolated DOS integration fixtures. Sample QPC in memory and emit
after work. The two PCI modes use the same disposable test disk.
All three PCI checkpoints in each mode, CF9, host reset and disk
assertions passed. No installed disk change.

| Host reset ms | Processor quiesce and reset | RAM clear | New mapping refresh |
| --- | ---: | ---: | ---: |
| 2 GiB qualify | 73.563 | 43.353 | 319.259 |
| 4 GiB PCI Overlay | 112.897 | 82.299 | 572.813 |
| 4 GiB PCI Direct fixture | 116.868 | 71.677 | 525.837 |

The 2 GiB command took 440.329 ms. The new VP ran before reporting
Reset. With separate mapping markers another 505.364 ms reset spent
46.962 ms mapping the 2046 MiB region and 315.588 ms populating it.
The advisory call cannot directly return execution status 5 to the
caller. Core requires relinquishing mappings before reusing RAM.
Retain that boundary and the [T35 first-touch gain](M2-T35-throughput.md).
All recorded creation results succeeded. Neither the earlier S3
execution failure nor S4 timeout reproduced. Do not infer the
failing WHP call from a stale reset-vector snapshot or attribute
the S4 outlier to one step from a different run. S8 must preserve
the one-second gate and isolate the failing call on recurrence.

A separate PIC trace of the masked DOS workload saw 31 timer and
43 keyboard vectors. All 74 acknowledged vectors were installed.
First observed pending to acknowledgement p95 4.434 ms, then
register installation p95 0.014 ms. The trailing masked request
remained pending 1020.034 ms up to reset, excluded from paired
statistics. Both pause snapshots showed halted CS:IP 0F29:0217.
There were 144 VP entries and 144 window arms in this interval,
without a WHP halt exit or a Machine halted wait. Do not infer
the guest was computing from the entry count. Reset passed in
390.307 ms. Preserve PIC filtering at reset.

### S5 disposition

P1 34273293ed, P2 ae136a188c, P3 0a9f853a14 and P4 25acf8c54c.
Retain the one-line test simplification and scaled diagnostic policy.
No new production state, interface, dependency, duplicate path,
timing policy or relaxed assertion. S6 owns redundant wakes and
the distinction between internal halt and active VP. S7 owns long
guest stalls. S8 retains the S3, S4 and P3 failures, four-system
lifecycle and native display qualification. Keep the traces for
these analyses through S8. No 60 Hz acceptance claim.

## S6 P2 Internal halt and slice attribution

P1 797507a9ec. Used an isolated instrumented WHP module and the
existing DOS qualification fixture. For 1019.604 ms from the final
masked PIC request until reset, observed 139 VP entries, each with
a new interrupt window request. On all 139 cancellations the WHP
registers still showed notification enabled, HaltSuspend set, IF
clear, no pending injection and no interrupt shadow. This was an
internal halt. There was no guest instruction progress implied by
these entries.

A disposable candidate returned the Machine masked wait on that
register combination and marked the executor ready after requesting
a local APIC NMI. The 1018.501 ms interval had zero VP entries and
112 host waits. Both qualifications passed, including pause, key,
reset and reboot. Reset took 415.432 and 417.379 ms respectively.
Reject the candidate. A successful NMI request can precede a budget
yield before VP entry. Seeing a masked halt again does not establish
that there is no queued controller event. Do not cache this decision
or suppress later runs. No assertion about NMI delivery based on the
DOS reset case. No production or interface changes.

Reused S5 motion QPC marks immediately surrounding Machine run,
before listener drain. Compare each complete span to its requested
execution budget, not a guaranteed deadline. Positive excess can
include host scheduling, service and guest execution. Count each
Flip gap once per threshold if it overlaps any such span.

| Motion, inherited scaling | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Recorded seconds | 60 | 52.003 |
| Complete runs | 87909 | 92379 |
| Excess p95 / p99 ms | 0.366 / 0.592 | 0.231 / 0.521 |
| Runs above 1 ms excess / cumulative excess ms | 101 / 160.53 | 50 / 62.41 |
| Flip gaps above 33.3 ms | 75 | 75 |
| Overlap with excess above 0.5 / 1 / 3 ms | 59 / 6 / 1 | 20 / 7 / 0 |

The largest Vista excess was 1.983 ms. A single long Machine run
cannot explain the 214 ms gap. Overlap does not exclude accumulated
delays or establish causality. Neither desktop recorded a PIC window
arm during the covered interval. Keep actual timer and GPU wakes.

## S6 P3 Desktop wake work and disposition

At 89265bfe35 (P2), retained production scheduling. In the temporary
S6 module count events on the owning thread, use interlocked worker
counts and sample cumulative CPU times at the first run after each
second. Includes diagnostic overhead. Both Overlay installations
restarted with RunWDM and RunUMD 1.18, DWM enabled. Single VP, 2 GiB,
256 MiB display memory, isolated network and ambient 1280 by 720.
Close the version check, allow six seconds, then sample a 540 by 160
desktop region at 120 Hz. Both returned 7200 samples without a
change after the first. This excludes the live Vista sidebar.
Normal X shutdown and host exit zero on each.

| No user input | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Process CPU seconds in 60 s / one core percent | 3.453 / 5.76 | 14.906 / 24.84 |
| Whole inner sample spans, seconds | 59.217 | 59.154 |
| Machine thread / process CPU seconds inside | 2.406 / 3.438 | 14.609 / 14.875 |
| Machine runs / VP entries | 12521 / 51506 | 35255 / 500434 |
| Canceled exits / timer callbacks / GPU callbacks | 11852 / 9233 / 4 | 10159 / 8310 / 12 |
| APIC messages / vector 209 | 8967 / 3789 | 31501 / 3785 |
| PM port exits / PIC window arms | 21 / 0 | 204814 / 0 |
| NEXT_SCANOUT / DMA done marks | 1 / 7 | 6 / 19 |

No one-to-one mapping from callbacks to cancellations. Neither
count measures CPU consumption. Win7's ten inner spans starting
at sample 20 used 1.188 process seconds and 22771 VP entries,
then 0.172 seconds and 5579 entries in the next ten. Timer
callbacks were 1544 and 1584, no Flip in either. Vista's first
ten used 6.016 seconds, 250077 entries and 771 timer callbacks.
Ten starting at sample 30 used 0.547 seconds, 13082 entries and
1633 callbacks. Each contained one Flip. The heavier interval
included 88970 PM exits versus 6047 later. Do not assign the
CPU difference to those exits without guest activity attribution.

Both miss the idle target. More work coincided with similar or
fewer timer wakes. No evidence supports skipping required deadlines,
interrupts or direct display memory checks. Keep the S5 motion and
S6 idle evidence for S7 background attribution. S8 retains all four
guest lifecycle checks, idle, native motion and input qualification.
No retained technical delta, new API, branch, dependency, duplicated
logic, hot path checks, test relaxation or release change. The
candidate's wake risk outweighs its masked entry count reduction.

## S7 P2 Movement completion versus repeated refresh observations

P1 11613e383d. Re-read S1 priority45v and S5 followw and followv.
No VM or control run. For indices 481 through 4079 subtract adjacent
end markers after the DWM query and cycle sample. Convert shifted
TSC using each full run's multimedia span. Unlike S5 move entry
intervals these spans include the current SetWindowPos and exclude
the previous one. Sleep includes descheduling and multiple calls.
Refresh observations describe DWM counters, not host visibility.

| Completion spans | S5 Win7 | S5 Vista | S1 Vista ETW |
| --- | ---: | ---: | ---: |
| Guest resolution | 1280 by 720 | 1280 by 720 | 1920 by 1080 |
| Spans over 33.3 ms | 4 | 44 | 106 |
| Aggregate ms | 189.03 | 2812.37 | 6059.33 |
| SetWindowPos ms | 2.32 | 2078.55 | 4143.55 |
| Sleep ms | 186.54 | 684.48 | 1649.78 |
| Other ms | 0.16 | 49.34 | 266.00 |
| Over half in SetWindowPos / Sleep | 0 / 4 | 39 / 2 | 89 / 10 |
| Repeated refresh observations | 160 | 244 | 455 |
| Median repeated span ms | 13.953 | 3.853 | 3.481 |
| Repeats under half a 60 Hz period | 12 | 177 | 352 |
| Repeats directly following calls over 30 ms | 0 | 79 | 171 |

For the last row start at each slow move and count consecutive
unchanged refresh observations until the counter changes. In the
ETW capture 58 of 66 slow calls had such a suffix. Of the 171
repeats, 170 completed in under half a period. In 48 calls a pending
read overlapped more than half the mover's off-CPU Ready time.
Those calls preceded 147 repeats. Reads need not be on the mover's
behalf and the overlap does not prove that storage blocked it.

The mover targets elapsed milliseconds since start, so late calls
can be followed by several short intervals. Do not change the test
or present duplicates to hide these bursts. The S5 Vista extreme
at index 3139 spent 219.746 of 235.251 ms inside the call. The
longest S5 Win7 span at 1130 spent 53.647 of 54.176 ms in Sleep.
Win7 repeats are typically much closer to a full period. Continue
separating application timing, scheduling and presentation. Neither
the ETW probe nor scaled desktop samples replace native acceptance.

## S7 P3 Extended overlapping motion

At 5ec41c7b90 used the published host and RunOS module. Both WDK
targets and their checks passed. Temporary 1.18 updates inside
serial Overlay sessions. Verified RunWDM, RunUMD and composition
after restart. Same overlapping windows and Sleep loop as S5,
extended to 196 seconds. Sample guest system times once per 60
movements. Observe the region for 180 seconds at nominal 120 Hz.
One VP, isolated network, 2 GiB RAM, 256 MiB VRAM. Inherited
150 percent desktop scaling, 1280 by 720 guest on 1920 by 1080.
These are diagnostic results only.

Use host elapsed time at capture completion to bin changes. Omit
the first observation, include intervals crossing minute boundaries.
CPU from process time, subject to accounting granularity. A change
between samples can miss intermediate positions. The temporary
decoder first selected CPU rows by sample index. Recomputed CPU
and sampler gaps by timestamp on the same logs.

| System and minute | Changes/s | p95 / p99 / worst ms | Over 33.3 / 50 ms | CPU s | Max sampler gap ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vista 1 | 55.75 | 32.285 / 49.827 / 217.292 | 111 / 28 | 52.297 | 31.596 |
| Vista 2 | 55.08 | 33.042 / 49.374 / 83.612 | 150 / 28 | 46.828 | 11.865 |
| Vista 3 | 56.77 | 18.748 / 34.081 / 490.051 | 79 / 5 | 46.078 | 481.886 |
| Vista total | 55.87 | 32.463 / 35.028 / 490.051 | 340 / 61 | 145.234 | 481.886 |
| Win7 1 | 56.55 | 31.731 / 34.459 / 75.634 | 105 / 11 | 36.500 | 49.234 |
| Win7 2 | 57.95 | 18.571 / 34.009 / 67.097 | 61 / 7 | 37.375 | 11.937 |
| Win7 3 | 57.82 | 18.649 / 34.096 / 67.762 | 72 / 7 | 36.188 | 14.107 |
| Win7 total | 57.44 | 18.971 / 34.132 / 75.634 | 238 / 25 | 110.078 | 49.234 |

Vista returned all 11760 movements, 196001 ms multimedia time and
no DWM query errors. A small area of the post-run result image was
obscured. Pixel redundancy first failed at byte 369215, after the
last central movement ends at byte 361023. Exclude the affected
tail, additional slow-call table and auxiliary CPU samples without
verified pixels. In particular the apparent 332600 ms gap near the
end of the buffer is invalid. Moved the result image upward for
Win7 after the workload only.

Separately use guest indices 480 to 11280. DWM frames / refreshes
by 3600 movement steps were 3606/3606, 3458/3603 and 3605/3605.
Apply the T44 S28 composition transition screen to distinct frame
advances. One continuous half-rate stretch from 7282 to 7570,
144 frames for 288 refreshes. In each of four interior seconds
(indices 7320 to 7560), 60 moves and 60 refreshes, only 30 frames.
Largest movement entry gap 21.82 ms, largest SetWindowPos 4.85 ms.
The 71.188 ms entry gap at 7210 included 62.920 ms in Sleep.
It preceded the transition but does not prove a trigger. The
largest entry gap at 3591 (estimated uptime 102.736 s) contained
204.074 ms inside the previous call. No sustained half rate there.

Observed 21540 host samples. At 137.667 s the 490.051 ms region
gap straddled a 481.886 ms sampling gap. Do not attribute this
whole span to the guest. At 51.760 s the corresponding 217.292 ms
gap had at least 208.052 ms between the end of the first changed
capture and the start of the last unchanged capture before the
next change. This bounds observation spacing only. Central guest
completion spans above 33.3 ms numbered 75, 64 dominated by
SetWindowPos and five by Sleep. No subtraction of startup work.

Win7 completed 11760 moves in 196000 ms, no query errors or
pixel redundancy mismatches. The first 8 seconds matter. The
same screen finds 144 frames for 288 refreshes between indices
120 and 406, before the central observation. Both guests therefore
showed a similar duration, with different onset. This supports
a sustained cadence change but cannot establish the DWM rule.
The central guest observations advanced by 10824 frames in 10824
refreshes with 450 adjacent repeated refreshes. Seven of ten
completion spans over 33.3 ms spent over half in Sleep. The two
largest ended near guest uptime 102.062 and 60.172 s.

The 21596 Win7 host samples showed 10339 changes. Of those, 9971
advanced the measured horizontal position by one 14 pixel step,
364 by two and three by three. One change showed no position
advance. Count absolute distance only. Reversals may hide steps.
There is no exact start alignment between host sampling and guest
movement indices, so do not subtract counters across the two.
Both guests shut down normally with process exit zero.

No performance pass. Keep the early half-rate episode, all sampler
interruptions and the rejected decoded fields. No change to the
published image or installed disks. Diagnostic only.

## S7 P4 Dependent draws and periodic delivery

P3 d4061401bc. A slot-only candidate collected an asynchronous
readback and immediately submitted one dependent group in the
same unfinished DMA list. The isolated GPU test passed with the
first pixels available, second draw in flight and no early fence.
A separate host diagnostic marked collection, submission, the
board completion, refresh requests and RTC service in memory.
The first diagnostic compile inherited the 32-bit guest toolchain
and failed on WHP declarations. Rebuilt with the x64 toolchain
in a separate command. A pending Win7 trace prevented the first
Vista launch before boot. Preserved it before starting Vista.

Same S5 workload, 76 s of motion, one VP and ambient 1280 by 720,
not native 1080p. Both serial Overlay boots loaded 1.18 after
restart with composition on, 4560 moves, zero DWM errors, intact
result pixels and normal shutdown. No historical run.

| Candidate measurement | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Host samples in central 60 s | 7196 | 4355 |
| Region changes after first per second | 58.20 | 55.97 |
| Gap p95 / p99 / max ms | 18.51 / 33.48 / 50.34 | 31.05 / 45.93 / 213.69 |
| Gaps over 33.3 / 50 ms | 44 / 2 | 60 / 16 |
| Largest sampling gap ms | 31.48 | 27.19 |
| Next scanout requests in host minute | 3494 | 3361 |
| DWM frame / refresh delta, moves 480 to 4079 | 3609 / 3609 | 3605 / 3605 |
| Move completion gaps over 33.3 ms | 5 | 42 |
| Of their total ms, SetWindowPos / Sleep | 3.61 / 150.65 | 1666.29 / 757.66 |

The host sampler missed many slots on Vista. Next scanout requests
are upstream of capture. DWM counter progress is not a visible
frame count. Do not subtract guest and host samples. The longest
Vista move span of 215.27 ms included 202.01 ms inside Sleep,
which includes time waiting to run again.

Use the first close pair of periodic events (under 2 ms in the
9.6 s before sampling) as the approximate high-rate onset.
S5 first second had 21 / 5 active collections returning idle
without final completion before the next service. All included
a VP entry. Gaps totalled 18.56 / 4.08 ms. In the candidate,
27 / 5 direct submissions in that first second, only 1 / 0 in
the host minute. Count only a previously submitted GPU group
with nonzero accepted count and another submit in the same turn.
Across the high-rate interval 26 of 29 / 13 of 14 such submissions
overlapped outstanding periodic flags, occupying 11.90 / 9.77 ms
before returning to the VP. Two of these Win7 flag intervals
included coalescing. This does not prove the change caused it.
Reject the candidate. Little steady opportunity and added work
ahead of an outstanding interrupt. No production or test change.

From high-rate onset until the return to sustained 64 Hz delivery
the trace contains 78159 / 77995 periodic events. PF was already
set on 340 / 182. Remaining periods at 1024 Hz account for
75995 / 75989 ms versus 76008 / 76001 guest multimedia ms.
Host spans between first and last marks were 76328 / 76172 ms.
In the central host minute both generated 61440 periodic events,
170 / 109 with PF already set. Thus the board produced the expected
rate while status reads merged periods. The boundaries differ
from timeBeginPeriod and timeEndPeriod. Do not infer a precise
HAL rule or compensate the clock. Retain native motion, timing,
idle and lifecycle obligations. No performance pass.

## S7 P5 Outstanding interrupts and pre-draw gaps

Reuse P4 3ffcf6a3fc, local verified compressed evidence
t45-s7-3ffcf6a3fc. No launch. Between adjacent board next scanout
writes wholly inside the host minute, mark the first queued
GPU service ready to decode or submit after any collection. This
is a Machine boundary, not the app or DWM call. Separately count
periodic events whose PF was already set and acknowledgements
whose mask contained the VSync bit.

| Next scanout intervals | Win7 | Vista |
| --- | ---: | ---: |
| Total | 3493 | 3360 |
| Over 33.3 ms | 31 | 101 |
| Of these, any PF merge inside | 5 | 4 |
| Including one preceding refresh period in merge search | 5 | 5 |
| First queued service later than 16.667 ms | 29 | 101 |
| Worst interval / first service offset ms | 49.94 / 42.00 | 200.61 / 192.83 |
| Worst interval PF reads / VSync acknowledgements | 51 / 3 | 206 / 12 |
| GPU service wall ms in worst interval | 4.60 | 3.97 |

Neither worst interval contained a periodic merge. The guest
continued servicing interrupts, ruling out a continuous VP stop
or a stalled GPU call spanning the entire gap. On Win7 a separate
38.15 ms interval did include a 10.43 ms GPU service call. No
inference that interrupts guarantee an application thread ran.
These records cannot distinguish the guest's thread waits from
runnable delays on individual frames. Keep both the application
and compositor scheduling questions open. The data argue against
treating PF correction alone as a solution to steady long frames.

## S7 P6 Periodic delivery, issue opportunity and observed positions

P5 a32280a59d. Reused S5, P4 and native T44 S28 captures. No
control, guest policy, timer change or new VM. All results below
are offline. Count extra periodic events from first PF assertion
to register C read before the vector 209 source take. In P4,
95 of 170 Win7 and 51 of 109 Vista merges were in this class.
Median first assertion to extra event 6.4 / 6.5 microseconds,
max 58.3 / 29.5. P4 excludes VP entry marks. In S5, which kept
them, the corresponding 103 / 24 events in 75 / 24 runs had no
intervening entry or Machine return. Every last native entry mark
to first assertion spanned more than both 1/1024 s and the entire
requested Machine budget. Includes exit and scheduler processing,
not a native runtime measurement. Vista S5 covers only 52.003 s.

### Which side of cancellation

Native drain71w had 91 merges, 52 with both assertions in one run
across 42 runs. Of complete timer arms in the minute, select one
timer callback and one external cancellation mark with active VP,
no GPU callback, in timestamp order before Machine return. Separate
the 36 arms with a same-run merge and cancellation mark before
its first assertion. The other arms are not necessarily merge free.

| Median / p95 ms | Selected 36 | Other 38771 |
| --- | ---: | ---: |
| Arm to callback less requested delay | 1.1254 / 1.7512 | 0.3811 / 0.6636 |
| Callback to active cancellation mark | 0.0008 / 0.0011 | 0.0006 / 0.0010 |
| Cancellation mark to Machine return | 0.1682 / 1.5002 | 0.0779 / 0.1365 |

In 28 of 36 the first interval exceeded callback to first assertion.
25 of 36 and 124 of 38771 exceeded one ms in the first interval.
Marks precede actual arm and cancellation. Cannot separate timer
expiry, thread pool dispatch or host preemption. Keep the lifetime
barrier. No evidence supporting a change to the callback body.

### Opportunity versus delivery

Use 3600 moves starting at index 480 and the S4 TSC calibration.
Maximize distinct 60 Hz bins over a single constant phase using
move entry times. For sensitivity only subtract cumulative merged
periods at each nominal target. From high-rate onset use the nth
PF read, n equal to the ceiling of 1.024 times the nominal integer
ms. Subtract n from periodic assertions through that read and
reference the first move. A read is not an application wake.

| Record | Entry bins | Shifted bins |
| --- | ---: | ---: |
| P4 Win7 scaled | 3555 | 3590 |
| P4 Vista scaled | 3451 | 3514 |
| Native drain71w | 3537 | 3593 |
| Native due56w | 3579 | 3600 |
| Native edge57w | 3599 | 3600 |

Changing the P4 read index by up to eight in either direction
at offsets 1, 4 and 8 gave 3589 to 3591 and 3514 to 3516.
Only 382 of 1000 equally spaced phases reached 3570 shifted
Win7 bins and none on Vista. This cannot predict new execution
times or establish visible throughput. Even the observed edge57w
schedule admits nearly perfect placement while delivery fell short.

### Previous scan already contains the latest position

Use each native run's own paired QPC and TSC endpoints. For the
3598 interior scan boundaries in the host minute, mark no first
B/P after a Flip in the following scan interval. Check the preceding
interval for movement entries. Require one X sample in the following
interval, width 244 and left coordinate eight pixels inside the
latest triangular position at the boundary. Exclude absent and
ambiguous multiple samples. Equal positions across reversals
cannot prove identity. ACK is the first VSync acknowledgement at
or after scan start.

| No first issue | drain71w | due56w | edge57w |
| --- | ---: | ---: | ---: |
| Total | 200 | 98 | 225 |
| No entry in preceding interval | 125 | 58 | 133 |
| One entry in preceding interval | 75 | 40 | 92 |
| Matching latest position, no entry | 120 | 57 | 126 |
| Matching latest position, one entry | 58 | 36 | 88 |
| Of all matches, next entry after ACK | 178 | 93 | 214 |
| Of all matches, over 1 ms after ACK | 51 | 17 | 42 |

In all matches the preceding interval had one first issue after
the latest entry. The scan could already reflect the move, even
where the previous interval was not empty. This locates a gap
before the next useful drawing opportunity. It does not establish
DWM internals, physical presentation or that delaying VSync would
help. Do not shift scan deadlines, replay interrupts or adjust
the mover. Keep Vista scheduling and native acceptance open.

## S7 P7 Timer dispatch and disposition

P6 ac10d1f2bb. Reused the 38807 selected native Win7 arm
durations in recorded order. A dual observer C fixture armed a
manual-reset high-resolution one-shot with timeBeginPeriod(1).
Register a thread pool wait after arming and wait directly on the
same signal on the owner thread. Record both observations against
QPC, synchronize callback completion and drain before reuse. The
production synchronization timer has one consumer. These probes
measure observer arrival, not exact expiry, and have no guest load.
The direct observer also has to be scheduled.

Using CreateThreadpoolWait the median lateness for the direct
and callback observations was 365.9 and 368.1 us. The callback
arrived first 14127 times. Of 139 callbacks over 1 ms late, 80
also had direct lateness over 1 ms. Another three had only the
direct observation over 1 ms late. Neither delay belongs wholly
to callback dispatch.

Evaluated [registration on the waiting thread](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-registerwaitforsingleobject)
with one-shot registration and [synchronous unregister](https://learn.microsoft.com/en-us/windows/win32/api/threadpoollegacyapiset/nf-threadpoollegacyapiset-unregisterwaitex)
in a second isolated fixture. No change to product or guest.
Direct and callback median lateness 374.2 and 378.7 us, callback
p99 823.3 us, worst 23.319 ms. 105 callbacks over 1 ms late,
33 also late directly. Per-arm registration median 6.2 us.
Later observation through owner wake and unregister median 16 us.
These two spans total 1049.93 ms, not a measure of unregister
alone. Reject this approach before VM testing. It requires fresh
per-arm registration and still exhibited delayed dispatch.
Both private desktop fixtures exited zero. No historical VM run.

S7 attribution covers P2 5ec41c7b90 through P6. P3 d4061401bc
retains the sampling interruption and rejects occluded fields.
P4 3ffcf6a3fc and P5 a32280a59d bound opportunities before GPU
work. The S1 scheduler trace proves runnable delay in its own
Vista calls. The original 300.792 ms release gap lacks a thread
trace and cannot be assigned to one service. Retain it. No
change to CPU policy, interrupts, scheduling, driver, workload,
shared code or published binaries. Qualification remains open.
One monitor reports 1920 by 1080 at 60 Hz, ambient 1280 by 720.
No DPI override. S8 retains four lifecycles, reset failures,
native motion, input, redraw, idle CPU and timing proof.

Verified the compressed temporary evidence under t45-s7-3ffcf6a3fc.
The standalone diagnostic directory was not a managed CTest
slot. After process exit and inventory verification moved it out
of current to the temporary root for the scoped cleanup owner.
Preview and removal matched 165 files and 65002035 bytes.

## S8 P3 published lifecycle observations

Admission 72cb317512. At fa8105fd16 the owner removed the native
1080p qualification requirement. Retain ambient scaling and actual
dimensions. No historical run. Release host SHA-256
0c03a3918de7abc6b0d3de7ed15b9bb30f52bd5dfa90f392120f208129d89785
and backend dac17ac6199cbc3a1ee580b98088f2dc2e4942cc435c9a994b8327825f3f3f5c.
One VP, 2 GiB, 256 MiB VRAM, ACPI, installed Overlay, no floppy
or enumerated optical volume, one NAT adapter, default IPv4 route,
released network module and dependencies. Confirmed NAT module load
in Win7 preparation. No connectivity or fresh XP service-group
measurement. Prior XP PlugPlay tuning remains the last known state.
One visible window at a time. Normal desktop at 150 percent,
1280 by 720 logical, client 664 by 521. No change to installed
images, published files or product behavior.

Seconds since process launch except X to exit. Sampled the client
after waits of 15 ms plus processing. Checked process and module
paths, taskbar, first visible Start frame after Ctrl+Esc and a second
frame 350 ms later. Dismissed Start. No resize in this workload.

| Guest | SCSI | Bar | Keys | Start | X | X to exit | Total |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Win2000 | PCscsi | 17.5021 | 17.9604 | 18.0010 | 37.5151 | 0.5010 | 38.0161 |
| XP | PCscsi | 8.4062 | 8.8513 | 8.8949 | 28.4130 | 5.0785 | 33.4915 |
| Vista SP2 | LSI | 17.5542 | 17.9954 | 18.1154 | 37.5676 | 25.7094 | 63.2770 |
| Win7 SP1 | LSI | 14.1513 | 14.6009 | 14.8746 | 34.1656 | 3.5070 | 37.6726 |

All exit codes zero. Win2000 showed Preparing network connections
around 15 s. Its short exit and Vista's long exit need phase evidence.
No S5 register or service identity inferred from exit alone.
The Win7 host load counter had an invalid delta. Discard load
estimates from that run. No timing depended on that counter.
These measurements do not establish DWM throughput or input latency.

Excluded Win7 setup with missing NAT payload and a title mismatch
after loading NAT. Closed only the identified test instances. The
first Win2000 capture included console pixels. Repeated only that
missing lifecycle with the owned window positioned within the
desktop. Reviewed all four sets of taskbar, Start and confirmation
images. No product retry policy change. S8 remains open for phase,
reset, motion, timing, idle, input and complete redraw evidence.

## S8 P4 Motion opportunities before composition

At 6b5eecfbec reused S7 P3 long7w and long7v, both 1280 by 720
with hardware Glass. No new VM. Use guest movement indices 480
through 11280 inclusive, entirely before the damaged Vista tail.
These are 10800 inter-entry intervals, distinct from the host
sampler's central 180 seconds. Convert the 256-cycle TSC units
using S4's 1996214 cycles per ms estimate. Do not normalize by
the multimedia clock under investigation.

| Entry interval measure | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Span ms | 180405.463 | 180228.090 |
| Median / p95 / p99 ms | 16.680 / 19.682 / 22.406 | 16.658 / 20.656 / 24.529 |
| Above 33.3 / 50 ms | 8 / 2 | 62 / 40 |
| Above 33.3 dominated by accumulated Sleep | 6 | 3 |
| Dominated by previous SetWindowPos | 0 | 55 |
| Dominated by previous return through timing query and accounting | 0 | 2 |
| Dominated by remaining elapsed time | 2 | 2 |
| Maximum ms | 60.468 | 205.822 |
| Empty 60 Hz bins at entry, min to max | 213 to 913 | 337 to 1221 |
| Empty bins at return, min to max | 295 to 1062 | 429 to 1450 |

Dominance requires more than half of the interval. Entry 3673
on Win7 followed 59.961 ms accumulated around Sleep. Vista
entry 3591 followed a 204.332 ms call. These durations include
time awaiting execution. S1 P5 proved Ready delays on another
boot. No thread identity assigned to this sample.

For each series start at the first timestamp. Divide relative
cycles times 60 by 1996214000. Use integer quotients as bin
indices. Sweep the fractional phase over one period, updating
indices in descending remainder order, applying ties together.
Count positive adjacent index differences beyond one. Unlike
the earlier 1000-phase sensitivity check this visits every
distinct partition for the stated calibration. No fixed
phase achieves fewer than 90 empty entry bins on either
system. This establishes irregular production of new positions.
Work queued across boundaries can still be displayed in
those bins. This is neither a measured drop count nor an upper
bound on presented frames. No frame delay, queue extension,
refresh adjustment or workload change follows from these data.

Retain separate guest scheduling and host presentation evidence.
In particular address missed deadlines before issue on Win7
and distinguish preempted calls from GPU execution on Vista.
The 481.886 ms host sampling gap remains excluded from causal
attribution. S8 qualification and the 60 Hz goal remain open.

## S8 P5 Win2000 exit disposition

After a8a4737328 the owner classified the P3 Win2000 interval of
0.5010 s from window close to process exit as a known issue requiring
no action. Retain the observation without further testing or repair.
It does not block S8 and does not establish guest shutdown phases.
Vista SP2's 25.7094 s exit still needs separate attribution.

## S8 P6 Installed desktop input and redraw

After fb2ecd2f98, P3 published host and backend. One VP, 2 GiB,
256 MiB VRAM, installed Win7 SP1 then Vista SP2 in Overlay,
isolated network and one temporary FAT12 marker floppy. No driver
installation, no DPI override. This is separate from P3 NAT boot.
Rebuilt the S17 guest marker (five popup squares). Launch through
Start search. Win7's initial synthetic Win+R only opened Start.
Checked desktop images and host process ownership before sampling.
No independent guest driver version or composition query in this
fixture. Do not infer GPU activity or DWM rate from the colours.

Predeclared 20 X down/up pairs per guest then ten maximize and
restore pairs. Measure host QPC before PostMessage to observing
the alternating centre colour in the client DC, nominal 1 ms
poll and 170 ms after observation before next input. Measure
ShowWindowAsync through GetClientRect and all four repositioned
guest markers at 1280 by 649 or 664 by 521. Poll with 2 ms sleeps
then wait 510 ms before next change. Host 150 percent, logical
1280 by 720. Different timestamps for dimensions and markers,
same request origin. Small samples, nearest ranks, not panel times.

| Median / p95 / maximum ms | Win7 | Vista |
| --- | ---: | ---: |
| Key to colour | 62.371 / 63.644 / 63.761 | 62.697 / 63.524 / 63.915 |
| Host dimensions | 9.574 / 15.083 / 60.259 | 8.431 / 15.074 / 81.208 |
| Four markers | 650.188 / 746.669 / 800.227 | 721.092 / 1642.836 / 1857.750 |
| Maximize markers | 701.967 / 800.227 / 800.227 | 834.458 / 1642.836 / 1642.836 |
| Restore markers | 629.902 / 713.247 / 713.247 | 652.863 / 1857.750 / 1857.750 |
| Per-event time after dimensions | 636.330 / 735.438 / 790.699 | 712.430 / 1635.121 / 1848.848 |

No timeout. The marker check requires the new dimensions and
all corners, not just a changed host size. It does not establish
every pixel, pointer targeting or the internal stage responsible.
The 30 and 200 ms targets both fail. All 19 adjacent colour
changes on each guest were within 1.72 ms of 14 periods at 60 Hz.
The next key depends on the last visible response.

Separately on the same Vista boot after restoring, 100 keys with
post-response delays 160 + (7 times zero-based index modulo 17)
ms gave median 29.794, p95 37.709, p99 38.296, worst 119.048 ms.
Of 99 observation spacings, nearest 60 Hz periods were 11 ten
times, 12 eighty-eight times and 17 once. Even the five keys
following 170 ms waits had median 29.587 ms. The earlier cluster
cannot be generalized to all input. Uptime, mode changes and
prior load also differ. No measured improvement attributed to
code or to phase alone. Retain both samples. Next distinguish
composition cadence and guest processing from host observation.
Both overlays closed via X after dismissing the marker. No other
RunOS module remained loaded. No lifecycle timing claim.

## S8 P7 Key response across composition cadence changes

At 8c7d20ceee used the P6 published pair and same installed
Overlay configuration. One VP, 150 percent ambient DPI, no driver
or policy change. Added guest QPC around marker key handling through
UpdateWindow and sampled [DWM timing](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ns-dwmapi-dwm_timing_info)
immediately afterwards. No explicit flush. Each guest reported
composition enabled and 120 keys with zero timing query errors.
Read back the result image after both groups. All 8192 bytes per
guest passed redundant colour checks. Both guests exited after X.

Each group posted 60 X keys. After visible response wait 170 ms
for the first 19 gaps then 160 + (7 times zero-based index modulo
17) ms. Between groups request maximize and restore with 3 seconds
per state. Both groups ran at 664 by 521. The intervening window
requests do not prove a guest mode transition. This is a sparse
input diagnostic, not continuous overlapping motion.

| Guest and group | Handler median / p95 / max ms | Host response median / p95 / max ms |
| --- | ---: | ---: |
| Win7 before | 0.133 / 0.204 / 0.282 | 62.410 / 69.120 / 70.875 |
| Win7 after | 0.128 / 0.152 / 0.163 | 62.672 / 69.953 / 96.439 |
| Vista before | 0.219 / 0.654 / 2.371 | 61.877 / 70.410 / 71.132 |
| Vista after | 0.213 / 0.356 / 0.525 | 29.110 / 35.834 / 38.350 |

Exclude the first snapshot in each group from cadence differences
because it can still describe work before the series. Of the 58
remaining adjacent intervals per group compare positive cRefresh
to cFrame advances. Pair each interval with the earlier posted key
as a cohort, not a present ID. All 116 Win7 intervals had two
refreshes per composed frame. Vista before had eight at 1:1 then
50 at 2:1. Corresponding host medians were 29.262 and 62.943 ms.
Vista after had one mixed interval then 57 at 1:1 with median
29.193 ms. No cFramesLate increase within those groups.

In particular Vista snapshots 8, 9 and 10 (zero based) reported
refresh/frame 2556/2557, 2568/2569 and 2582/2576. The difference
cRefreshFrame minus cRefresh moved from one to two. Late count
stayed 36. Responses for keys 8 to 10 were 27.997, 45.143 and
63.393 ms. The change occurred during fixed-spacing input.
Late count subsequently reached 54 across the group boundary
yet the second group returned to 1:1. New reported late presents
are not necessary to observe the slower cadence. Earlier history,
outstanding work and guest scheduling remain possible factors.

A handler ends before screen visibility. The last timing snapshot
can predate the key by many refresh periods. Neither cFrame nor
qpcVBlank identifies the key's displayed frame. Guest and host
timestamps are not synchronized. Do not subtract one clock from
the other or assign the remaining duration to GPU work. The
query itself took up to 9.931 ms on Vista. Retain P6 as separate
evidence. No latency pass or cause attributed to resizing.

## S8 P8 Installed graphics pair

Owner authorized Direct updates of the two installed NT6 disks
without backups after the temporary driver trials. The previous
near-60 observations in Overlay did not establish the daily driver
version. On Win7 both installed files still reported 7.14.1.9.
Vista reported primary driver revision 9 with 38400-byte UMD and
26624-byte miniport. During investigation, the central 60 seconds
after 60 sparse keys showed the following on those installed drivers.

| Guest | Region changes/s | Gaps median / p95 / p99 / max ms | CPU s |
| --- | ---: | ---: | ---: |
| Win7 SP1 | 22.82 | 34.552 / 67.237 / 68.189 / 69.134 | 43.906 |
| Vista SP2 | 27.83 | 33.373 / 66.299 / 82.949 / 199.380 | 48.922 |

Both attempted 4560 moves with composition enabled and no query
errors. Only use the first 3000 Win7 records (short bitmap export)
and 4399 Vista records (tooltip overlap). Of these, 2929 and 4310
reported composition at 60/2. From move 480 to 2999 Win7 advanced
1268 frames in 2536 refreshes with 971 more late frames. From 480
to 4079 Vista advanced 1802 in 3604 with only five more late frames.
The cadence alone does not identify the cause.

Built and verified separate 1.18 pairs with the RunOS WDK build.
Used the existing display installer for PCI 5255:0004 in Direct.
No guest policy or RunGuest changes. Package SHA-256 in order
RunWDM then RunUMD.

- Win7 `9b170e401f3b58f1d06b6c48cf03affeef81ef154259f41588a2853fe115181c`
  and `1bbe8e9ab8549678fffac8f120d03854a6e52e49476ba7c772f5a4a1e72e6b22`.
- Vista `7ea504882e58482909fb379a4d38b293b4c5ca6e1a9e618f83d83d0ae9a2f120`
  and `4b2bcbd6086430621e04abde349d779714b5cf2c16a53135db1ec03486a5b48c`.

After normal shutdown, cold booted each disk in a fresh Overlay
without a driver installer. Both reported 7.14.1.18 for the two
system files, primary revision 18 and active desktop composition.
The taskbar detector fired at 13.284 s on Win7 and 18.713 s on
Vista. These are diagnostic milestones, not interactive Start.
User waived native 1080p. Single VP, 664 by 521 at host scaling,
P3 published binaries. No old release rerun.

Move a 260 by 160 window across a 440 by 300 window in 14-pixel
steps at a requested 60 Hz for 76 seconds. Host samples a 540 by
160 client area for 60 seconds at nominal 120 Hz. In addition to
any changed pixel, track the start of the longest flat run on row
90. Check width 244 and the 21 expected positions. Exclude the
initial sample. The old Win7 series had 1352 position changes vs
1369 pixel changes. Vista had 1670 on both measures. Sampling can
merge changes. Guest moves 480 through 4079 and the host sample
have separate clocks. Do not subtract one series from the other.

| Guest | DWM frames / refreshes | Late delta | Changes/s | Gaps median / p95 / p99 / max ms | Above 33.3 / 50 ms | Process CPU s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Win7 | 3606 / 3606 | 1 | 57.40 | 16.715 / 19.165 / 33.886 / 65.633 | 61 / 2 | 38.359 |
| Vista | 3613 / 3613 | 36 | 56.47 | 16.718 / 31.693 / 34.341 / 216.673 | 92 / 10 | 48.203 |

All 7200 and 7197 host samples matched the position geometry.
Both methods counted 3444 and 3388 changes respectively.
141 and 166 position jumps exceeded one step. Maximum sampler
gaps were 14.969 and 29.127 ms. Guest queries succeeded and all
first 4080 entries reported 60/1. Win7 export mismatch from byte
291751 onward excluded, past the measured interval. Vista export
intact. The installed pair restored 1:1 cadence in these samples.
The visible target and interval tails remain open.

| Guest | Sparse 60 keys median / p95 ms | Separate 20 keys p95 ms | 20 redraws median / p95 / max ms | Host rect p95 ms |
| --- | ---: | ---: | ---: | ---: |
| Win7 | 29.272 / 36.035 | 30.429 | 221.478 / 275.667 / 698.773 | 27.837 |
| Vista | 28.865 / 36.757 | 30.569 | 757.056 / 939.922 / 988.312 | 11.532 |

P6 marker method, ten maximize and restore pairs each, all reached
four marks at 1280 by 649 and 664 by 521. From host rectangle
to four marks p95 was 266.593 and 931.271 ms. This bounds the
remaining path without assigning it to one component. Both test
instances exited after X. No input, resize or S8 completion claim.

## S8 P9 Movement stalls and mode timing

Reused P8 installed 1.18 data. At moves 480 through 4079,
226 Vista and 138 Win7 adjacent snapshots had no cFrame advance.
221 and 135 respectively had SetWindowPos returns less than one
refresh apart. This is sampling of DWM counters, not proof of
which positions reached a screen. S4 cycle calibration as in P4.
Vista had 22 entry intervals above 33.3 ms, 14 dominated by the
previous move, seven by accumulated time around Sleep and one
by the timing and accounting span. Win7 had two, one dominated
by Sleep and one by other elapsed time.

The Vista 216.673 ms visible gap at host second 29.019 had 25
unchanged intervening samples, maximum sampling gap 9.692 ms and
171.875 ms process CPU. Position advanced from 260 to 274.
The matching unique long guest interval after move 2218 spans
220.186 ms to the next entry. Of this 1.13 ms was in the move
and 218.94 ms around Sleep calls. At the following snapshot
cRefresh and cFrame had both advanced by 14 with cFramesLate
unchanged at 49. The following three samples shared that cFrame.
Duration, direction and location agree without equating clock
origins. No evidence of a continuous GPU stall. Cannot separate
the sleep count, expiry and runnable delay with these counters.

### RunGuest timing

Two fresh P8-style Overlay boots, Vista then Win7. No changes
to installation, scheduling or display policy. Rebuilt the current
RunGuest for a temporary floppy with guest QPC around current mode,
configure, enumeration and apply. Used the normal stop event to
replace the login instance for this boot. Buffered measurements
in process and displayed at stop. Same P6 four marker checks.
All 20 transitions per guest reached the requested dimensions
and markers. Both guests exited after X.

| Guest | Host four marks median / p95 / max ms | First API ms | First four marks ms |
| --- | ---: | ---: | ---: |
| Win7 | 222.736 / 249.711 / 644.707 | 87.188 | 644.707 |
| Vista | 626.356 / 795.720 / 1791.294 | 1573.378 | 1791.294 |

Win7 completed 20 configurations without GDI enumeration.
QueryDisplayConfig and SetDisplayConfig together took median
67.984 and p95 85.383 ms. Vista used ChangeDisplaySettingsW
20 times. Enumeration took 4.205 to 13.626 ms. On eight later
maximizes with legible values (exclude the seventh maximize
with cursor overlap), median apply was 493.572 ms. Ten restores
had median 205.983 ms and range 118.521 to 543.289 ms. On the
fastest restore, four marks took 590.079 ms. These are different
clock domains. Neither call time nor enumeration explains the
entire redraw. Keep the stock P8 series separate.

There were 22 additional iterations on Vista and two on Win7
that never advanced past current settings. This includes empty
bootstrap hints and same-size requests. No extra mode apply was
observed. The counts do not establish repeated device work.
Preserve registration before snapshot and the live mailslot
pending read. Next separate notification to apply entry from
Windows display change delivery and visible client redraw.

## S8 P10 Movement wake and runnable time

At 63e631e818 used the P8 release and installed driver pair in
fresh Overlay sessions. Same two window geometry, 664 by 521,
one VP, isolated network and ambient scale. Timed a new 76 s
motion series with the guest's own ETW scheduler records. No
change to policy, priority, timer delivery or motion deadlines.
These are diagnostic runs including trace writes, not a replay
of P8 or a throughput comparison.

Reused the S1 guest ETW reader with
[context switches](https://learn.microsoft.com/en-us/windows/win32/etw/cswitch)
and [ready events](https://learn.microsoft.com/en-us/windows/win32/etw/readythread).
Split guest QPC from each move entry to the next at each switch.
Ready includes switch-out in state 1 or a ready event until
switch-in. Other off-thread time includes state 5 until next
observed transition, so may include runnable delay. Scheduled
includes time interrupted inside a slice. No interpretation of
NewThreadWaitTime units. Separately count Sleep calls, total
and largest TSC span per interval using S4 calibration.

Both made 4560 moves with composition enabled and no DWM query
errors, trace errors, reported losses or switch ordering errors.
All 62 Vista and seven Win7 intervals above 25 ms reconcile to
the QPC tick. No export truncation of measured fields. Win7
had invalid pixels starting at byte 291751 after all used fields.
The first captures on both boots preceded the result window and
were discarded. Subsequent reads were of the same two runs.

| Entry gaps above 33.3 ms | Vista SP2 | Win7 SP1 |
| --- | ---: | ---: |
| Count by QPC, also by TSC | 45 | 4 |
| Total QPC ms | 2345.491 | 188.188 |
| Scheduled ms | 39.855 | 4.104 |
| Ready ms | 1918.956 | 167.169 |
| Other off-thread ms | 386.679 | 16.915 |
| Over half in Ready | 42 | 4 |
| Over half inside SetWindowPos by TSC | 41 | 0 |
| Single Sleep over 33.3 ms | 2 | 3 |

Win7 had 32878 mover ready events. In its worst 55.504 ms
gap after move 1534, five Sleep calls spanned 50.640 ms with
one at 43.696 ms. Ready accounted for 45.944 ms of the full gap.
All four long intervals had System as the longest intervening
scheduled slice. Neither a long Sleep nor its return time alone
measures delivery of a timer. Trace I/O can affect this sample.

Vista had no mover ready events. In 30 long intervals the longest
intervening slice belonged to TID 2796 in svchost PID 1000.
Do not carry a service identity across boots. In the worst
232.336 ms interval after move 3644, three Sleep calls spanned
230.801 ms with one at 225.731 ms. Scheduled 0.978, Ready 0.631
and other off-thread 230.727 ms. The longest single intervening
slice was System TID 72 for 16.551 ms. Cannot partition that
230.727 ms into actual wait and later runnable delay. This is
distinct from P8 and not evidence for advancing guest clocks.

Estimated guest uptime at that move was 104.946 s, versus about
104.970 s at P8 move 2218 (initial tick count plus calibrated
TSC elapsed). The earlier S1 and T44 boot trace rundown evidence
around 102 s suggests checking that phase explicitly. No boot
trace event identity was measured here. Retain the early workload.
Across moves 480 to 4079, frame and refresh counts advanced
3603 each on Vista and 3605 each on Win7. Counters do not prove
visible updates. Both exited after X. No scheduling changes or
performance pass. S8 remains open.

## S8 P11 Deadlines at the installed desktop size

Diagnostic build from P10 with board, GPU and scan timestamps.
One cold Overlay per installed revision 18 pair, isolated network,
single VP, ambient host scaling, 664 by 521. Both reported DWM on,
4560 moves, 60 key samples and no timing query errors. Use moves
480 through 4079. The Win7 export first differed at byte 291751,
beyond this range. Vista exported cleanly. Both exited through X.
No priority, driver, clock or scheduling change.

| Central motion, about 60 seconds | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Guest frame / refresh increments by move index | 3607 / 3607 | 3628 / 3628 |
| Host retrace samples / next scanout writes | 3599 / 3483 | 3596 / 3381 |
| Produced scans / observed region changes | 3475 / 3475 | 3377 / 3351 |
| Region changes/s | 57.92 | 55.85 |
| Visible interval p95 / p99 / max ms | 18.764 / 33.754 / 66.641 | 31.092 / 47.010 / 204.604 |
| Above 33.3 / above 50 ms | 57 / 5 | 88 / 18 |
| Process CPU seconds | 35.36 | 49.00 |
| First submission to Flip median / p95 ms | 7.721 / 10.169 | 7.690 / 10.491 |
| Flip to next first submission median / p95 ms | 8.995 / 11.199 | 9.084 / 13.634 |
| Flush calls / summed wall seconds | 18203 / 7.601 | 16926 / 7.310 |
| Texture comparison path / draw state setup wall seconds | 1.645 / 0.629 | 1.630 / 0.659 |

Use the host sampler QPC start to last capture for board and GPU
counts. Guest move indices span a different interval. Vista sample
spacing reached 40.114 ms, Win7 13.347 ms. Capture can merge updates.
Neither a frame counter nor equal aggregate counts prove presentation.
Call wall times include driver and thread waits and cannot be treated
as recoverable CPU or GPU time.

Between adjacent retrace samples count next scanout writes. For
Win7, 3481 intervals had one write. Of the 117 empty intervals,
113 had no new head or posted submit since the last Flip and four
had a submit without a Flip. Vista had 3379 with one write and
191 plus 25 empty respectively. Longest consecutive empty runs
were two and twelve. An open submit does not prove a GPU stall.
Of 4530 Win7 and six Vista overlapping readbacks, none had the
second posted write before the first Flush. Waiting for another
packet to share that Flush would introduce a new dependency.

The longest complete Flip interval split into 42.612 plus 7.839 ms
on Win7 and 210.402 plus 7.941 ms on Vista. The latter crossed
13 retrace samples. Vista move 2560 at estimated uptime 106.534 s
spanned 210.890 ms inside SetWindowPos using S4 TSC calibration.
Its QPC was recorded after the call, so the following 2.829 ms
QPC delta misses that stall. The two traces do not identify a
specific waiting thread or prove the same boot event as P10.
Investigate work before submission. Keep the long samples and
the outstanding visible cadence and recovery targets open.

## S8 P12 Overdue render wake trial

First correlate P11 RunOS scans and movement on Win7. For each
sampled position change within 16 ms after a scan, compare the
longest flat run's left edge with the expected window position
plus eight pixels. Use the last move returning the given DWM
refresh counter. Scan zero matched counter 4553 with unit slope.
3416 of 3440 comparable positions matched. Either adjacent offset
matched at most 19. Of 113 no-new-submit intervals, 98 lacked a
move reporting that counter. In 76 of these 98 the surrounding
move entries were under 19 ms apart. Median entry gap 18.165 ms,
accumulated Sleep span 17.617 ms. This is a phase association.
The counter is queried after the move and repeated positions near
turns cannot identify individual moves. Do not infer thread state.
Vista skipped scan periods and even after adjusting for the one
and two missing periods near indices 335 and 879 only 2730 of
3117 positions matched. Do not apply the Win7 attribution there.

Tested a Z-only candidate at 463fa1d791. With active VSync and
submitted GPU work, outside IDE writes, sample live time before
arming the VP timer if the next device determined the wait. Only
when the previously future deadline has already elapsed, limit
that wake to the existing overdue opportunity of 100 us. Keep
full device budget, actual clock, settlement and IRQ handling.
Unlike T44 P70, never shorten a still future request.

Same P11 workload and sample boundaries, no old version run.
Host logical desktop 1280 by 720 then 1280 by 800, both clients
664 by 521. Both reported composition active, revision 18, 4560
moves and no DWM errors. Same Win7 export boundary as P11 and
intact Vista export. Both exited after X.

| Host minute unless specified | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Changed arms / running timer arms | 10365 / 89822 | 8552 / 94415 |
| Prior requested wake median us | 380 | 354 |
| Changed arm mark to run return median us | 141 | 127 |
| Of these, returns within 100 us | 2944 | 2833 |
| Frame / refresh increments by guest move index | 3602 / 3602 | 3654 / 3654 |
| Retraces / Flips / produced scans | 3599 / 3493 / 3490 | 3599 / 3387 / 3382 |
| Empty intervals without / with new submit | 103 / 3 | 203 / 9 |
| Submit to Flip median / p95 ms | 7.432 / 10.018 | 6.866 / 9.212 |
| Visible changes/s | 58.15 | 56.07 |
| Gap p95 / p99 / maximum ms | 24.092 / 33.449 / 66.855 | 31.174 / 44.850 / 207.277 |
| Above 33.3 / 50 ms | 40 / 5 | 67 / 10 |
| Process CPU seconds | 33.72 | 35.58 |

Vista move 2381 at estimated uptime 105.495 s preceded a 203.040 ms
entry gap with 201.525 ms accumulated around Sleep. Same long tail
in board Flips (205.306 ms) and produced scans (199.94 ms).
Host sampling gaps reached 25.438 / 40.986 ms. Returns include
other causes, so shorter requests do not measure saved time.
No consistent improvement in cadence or tail. Reject the branch,
retain production behavior and keep S8 open.

## S8 P13 Draw state reuse

At 54f71df490, one VP with the P11 workload and installed 1.18.
Independent temporary builds in the configured workspace. No
historical reruns, timer change, disk writes to the installed
images or additional frame delay. Count state setup from before
blend through raster and all sampler bindings. Draw totals below
count those setups, not hardware operations or visible frames.

* Reading back the bound descriptors on Win7 matched all 51369
  raster states but no blend or sampler states. Setup took 603 ms.
  No attribution of mismatches to driver normalization. During the
  key sequence GetPixel failed on key 37, the window was 0 by 0.
  Restored it, checked the new colour and completed the remaining
  23 keys. Exclude the key timings. Motion started at uptime 121.89 s.
* Retaining the previous requested descriptor per binding on Vista
  matched 15441 blend, 56578 raster and 43320 sampler requests in
  56578 draws. Setup 513 ms, 54.58 changes/s, max 222.215 ms.
  The first temporary build included Windows headers before main's
  target version. Restored the source version at compile time.
* Two entries per kind matched every measured raster and sampler.
  Win7 blend hits 32428/51826, Vista 23228/58179. Setup 288/399 ms.
  Visible 59.70/56.60 per second, p95 24.564/31.298 ms and p99
  25.717/34.603 ms. Win7's 149.443 ms visible gap included two
  capture spans of 60.781 and 55.075 ms while scans continued.
  The worst Flip interval in the minute was 35.533 ms. Keep the
  outlier, cannot separate delayed presentation from observation.
  Vista reached 234.198 ms visible and 233.327 ms between Flips.
* Four entries on Vista still missed 10643 of 56449 blend requests.
  Setup 524 ms, visible 54.83/s, max 265.864 ms. There were five
  distinct raw factor, operation, blend and mask combinations.
  Replaying those keys from empty under FIFO for capacities one
  through five gives 41035, 33919, 26585, 16515 and 5 misses.
  The live device enters the minute with state from earlier draws.
  Use actual creation counts.

All trials exited through X. Retain host scaling and actual client
size. Win7 bitmap exports had invalid pixels starting at byte
291751, after the motion range used. Vista exports were intact.

### Five-slot implementation

Machine retains at most five immutable blend, rasterizer and
sampler objects each, per device. Original zero-initialized D3D11
descriptors are the identity, with FIFO replacement per kind.
All packet validation precedes reuse. Bind on every draw, including
after ClearState. Blend factor, sample mask, sampler unit and
scissor rectangle are dynamic. No image, pointer into guest RAM,
clock policy, interrupt, queue or fence lifetime changes.

Rebuilt the affected scanout fixture against the uninstrumented
sources with the x64 Release graph commands in a private slot.
Corrected a response file destination in the two-slot harness.
Both selectors passed including masks, scissor, eviction after
six distinct masks, device destruction and fresh pixel output.
Instrumented the same five-slot sources in a separate slot. Both
installed 1.18 Overlays reported DWM on, 60 keys, 4560 moves,
zero query errors and normal exit after X. Same client and P11
measurement boundaries. Neither is a release qualification.

| Central minute except keys and indexed counters | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Draw state setups | 50695 | 58869 |
| Blend / raster / sampler creation calls in interval | 0 / 0 / 0 | 0 / 0 / 0 |
| State setup wall ms, P11 to candidate | 629 to 117 | 659 to 111 |
| Guest frames / refreshes by move index | 3604 / 3604 | 3605 / 3605 |
| Retrace / Flip / produced | 3600 / 3514 / 3511 | 3599 / 3449 / 3441 |
| No Flip, no new submit / unfinished | 85 / 1 | 147 / 4 |
| First submit to Flip median / p95 ms | 7.430 / 9.820 | 7.132 / 9.228 |
| Visible changes/s | 58.52 | 57.35 |
| Gap p95 / p99 / max ms | 24.234 / 33.496 / 64.317 | 18.507 / 34.415 / 216.037 |
| Over 33.3 / 50 ms | 50 / 1 | 72 / 18 |
| Maximum sample interval ms | 13.404 | 11.461 |
| Process CPU seconds | 38.484 | 46.500 |
| Key to observed marker p95 / max ms | 36.340 / 40.143 | 55.066 / 75.228 |

Keep the reduction in state creation work. This cannot establish
a causal whole-machine speedup across boots. Win7 process CPU and
p95 gap exceeded P11. The two-slot peak rate did not persist.
Vista's longest complete Flip gap still included 208.975 ms
before first submission. Neither meets the motion or input gate.

Relative to 54f71df490 production +71/-12 and tests +38/-0.
Manual C decision counts per coding rules on these files. Lookup
new 5. Blend 13 to 14, raster 7 to 8 and sampler 23 to 24 for
creation on miss. Strip binding 40 to 42 for lazy allocation
and failure. Destruction 18 to 22 for partial per-kind ownership.
Total changed production decisions 96 to 109, file maximum 42
unchanged. New test 3, test maximum unchanged at 51.

## S8 P14 Vista stall counters

At cd94f549da in the P13 workload, Vista SP2 installed 1.18
Overlay, single VP, isolated adapter, ambient DPI, 664 by 521.
Temporary diagnostic only. Sample cumulative WHP Runtime and
Intercepts at the first VP return at least 4 ms after the prior
sample. Buffer in memory until exit. 33555 samples, no failed
counter calls. Measure IDE service around the board call, not
the time an outstanding device request spends waiting.

DWM on, 4560 moves, zero query errors. Move 2362 started at
estimated guest uptime 105.882 s. To the next move 250.724 ms,
3.731 in SetWindowPos and 246.875 across Sleep calls by TSC.
That includes scheduling delay. Longest Flip interval 250.259 ms,
including 242.475 before first board submission at the end of
the gap starting 31.296 s into the host window. No sampler gap
over 10.126 ms around this stall. The recurrence near 105 s does
not identify a service or a specific caller in this boot.

Use only whole counter intervals within that pre-submit gap.
Compare with whole intervals inside other complete Flip pairs,
excluding the first pair. Each column has different exposure.

| Counter | Stall | Other pairs over 33.3 ms | Pairs under 18 ms |
| --- | ---: | ---: | ---: |
| Flip pairs | 1 | 71 | 2687 |
| Covered ms | 238.179 | 2392.968 | 31991.946 |
| RunVP wall ms | 180.532 | 1648.301 | 20137.748 |
| VP runtime ms | 99.905 | 730.486 | 8543.961 |
| Hypervisor runtime ms | 56.296 | 286.104 | 2900.120 |
| I/O intercept ms | 51.510 | 203.359 | 1447.399 |
| Nested page fault ms | 4.001 | 46.138 | 912.804 |
| IDE service ms | 9.260 | 77.822 | 147.962 |
| HLT intercept count | 2 | 1043 | 16067 |
| PM exits / all port exits | 12650 / 13320 | 19227 / 37593 | 187766 / 268921 |
| PM exits per second | 53111 | 8035 | 5869 |

RunVP includes waits and transitions. Its 80.627 ms excess over
VP runtime is unassigned. Hypervisor runtime is within VP runtime.
Do not add intercept times to either or charge all I/O time to PM.
PM pressure is nine times the fast interval rate but the observed
I/O counter alone cannot explain the stall. Outside RunVP there
are 57.647 ms including IDE and instrumentation. Neither IDE
service nor the graphics queue accounts for most of the delay.
Next distinguish repeated timer callers and actual CPU execution
from wait time. Preserve every timer read and guest deadline.

Central minute 3600 retraces, 3421 Flips, 3417 produced, 175
without new work and 3 unfinished. Submit to Flip median and p95
7.224 and 9.619 ms. 3415 visible changes, 56.92/s, p95, p99 and
max 19.257, 34.201 and 248.552 ms. 88 over 33.3 and 7 over 50 ms.
Maximum sampling gap elsewhere 35.223 ms. Process CPU 46.688 s.
60 keys p95 36.775 ms. Normal exit after X. No release claim.

## S8 P15 Vista caller and host CPU attribution

P14 workload at 10d17d2fa0. Two independent temporary Vista
SP2 Overlay captures. First sampled the PM exit IP, top return
and up to eight bounded increasing frame returns every 61st PM
exit. Second also enumerated 118 loaded driver bases and names
in the guest after motion, using EnumDeviceDrivers and
GetDeviceDriverBaseNameA. Reused export space after the central
movement range. Match addresses only within that boot. Nearest
lower base and frame walks are evidence for module attribution,
not symbols, proof of an individual function or a time weighting.

| Longest pre-submit gap | Caller sample | With modules |
| --- | ---: | ---: |
| Estimated mover uptime s | 102.714 | 103.811 |
| SetWindowPos ms | 0.573 | 5.901 |
| Across Sleep calls ms including scheduling | 240.886 | 248.780 |
| Flip to next board submit ms | 243.704 | 258.606 |
| Whole counter intervals ms | 237.504 | 254.753 |
| Machine thread kernel / user ms | 78.125 / 140.625 | 46.875 / 156.250 |
| RunVP wall / runtime / hypervisor ms | 160.796 / 102.982 / 61.614 | 172.558 / 111.280 / 66.467 |
| I/O intercept ms | 58.654 | 63.401 |
| PM / port exits | 13001 / 13703 | 13034 / 13743 |
| HLT intercepts | 3 | 5 |
| IDE service ms | 8.613 | 9.192 |
| Two dominant return chains / PM samples | 174 / 214 | 171 / 214 |

GetThreadTimes includes nested activity and has coarse 15.625 ms
increments. Do not add its CPU time to VP figures. The Machine
thread consumed substantial CPU in both gaps. Treating RunVP
wall minus runtime as starvation would not follow from these
measurements. The difference still includes transition overhead.

In the second gap, 172 of 214 samples included fileinfo.sys,
versus 62 of 6583 outside it in the same minute. Two paths
through fileinfo offsets 6f2b and 66d2 returned at 5f51 and
5fb1 (88 and 83 samples). Both lead through ntkrnlpa and HAL
to hal.dll+15da0. Consistent with the earlier image rundown
and name queries. No simultaneous ETW trace proves their exact
initiator. No RunWDM or dxgkrnl frames in those 214 samples.
Outside the gap 514 samples included RunWDM, 391 returning at
2af4 and 51 at 2a16. The P8 Vista binary hash matches. These
sites follow the DMA and VSync interrupt notifications. Preserve
both. No justification for suppressing guest diagnostics, skipping
timer reads or dropping completion notifications.

| Central minute except keys | Caller sample | With modules |
| --- | ---: | ---: |
| Visible changes/s | 56.47 | 56.48 |
| Gap p95 / p99 / max ms | 23.195 / 35.193 / 249.081 | 19.115 / 48.981 / 265.227 |
| Over 33.3 / 50 ms | 96 / 17 | 90 / 23 |
| Max sampler interval ms | 27.578 | 48.831 |
| Submit to Flip median / p95 ms | 7.147 / 9.182 | 7.341 / 9.487 |
| No new submission / unfinished | 198 / 2 | 197 / 4 |
| Key marker p95 ms | 36.460 | 36.265 |

Both DWM on, 4560 moves, zero query errors, 60 keys and normal
exit after X. Sampling can distort tails. The large gap accounts
for only part of the missing updates. Investigate the remaining
clusters separately. These are diagnostic results only.

## S8 P16 Vista IDE bursts and quiet intervals

Reclassified P15 with modules by interval between Flips. In the
portion before first submission, 289 of 508 sampled PM returns
included partmgr.sys for 86 intervals over 33.3 through 150 ms,
versus 768 of 3045 for 2723 intervals up to 18 ms. This is
sample frequency, not storage duration. The separate 258.606 ms
pre-submit stall still belongs to the P15 analysis.

At 3cfdb9b2c8 instrumented the actual DMA service, PRD transfer,
VHD window fills and native port exits in the P14 temporary
workload. Vista SP2, installed revision 18, isolated Overlay,
single VP, 664 by 521, ambient scaling. 6685 primary transfers
(5560 reads and 1125 writes), 312310784 bytes. In 424.35 ms
controller wall time, 10704 fills took 207.72 ms, PRD and RAM
transfer 44.32 ms, remainder including writes and per-sector
accounting 172.31 ms. Slowest transfer 0.511 ms. No estimate
of guest filesystem wait or host physical disk busy time.

Count actual primary DMA services starting between Flip and
next first board submission. Use 3398 complete pairs. Exclude
the one 199.134 ms pair for the following split. Of 82 other
pairs over 33.3 ms, 51 had neither DMA nor native primary
task file or bus master ports (1f0 to 1f7 and c060 to c067)
in that part. The other 31 had 1110 reads and 83 writes.
For the counters use only whole P14 sampling intervals inside
the same boundaries. The two groups span different durations.

| Before submission | No DMA | DMA |
| --- | ---: | ---: |
| Wall ms | 1332.871 | 1033.025 |
| Whole counter windows ms | 1093.707 | 910.466 |
| HLT intercepts | 891 | 64 |
| VP runtime ms | 240.553 | 479.833 |
| Hypervisor within runtime ms | 81.582 | 149.651 |
| Port exits including PM | 6371 | 26297 |
| PM exits | 5104 | 12246 |
| I/O intercept ms | 40.619 | 131.022 |
| Pairs over 50 ms | 1 | 6 |

In the 31 pairs DMA service itself took 63.47 ms including
34.05 ms of reads into the window. Across all 3398 pairs
subtracting every pre-submit DMA call duration arithmetically
would leave every interval over 33.3 ms still above 18 ms.
This is not a causal estimate across scheduling deadlines.
Do not enlarge the disk window or bypass per-sector errors.
Investigate wake and movement timing separately from I/O bursts.
The exceptional 199.134 ms pair had 31 DMA calls totaling
7.96 ms. Do not assign a module without a same-boot trace.

DWM enabled, 4560 moves, zero query errors and normal X exit.
3600 retraces, 3399 Flips, 197 intervals with no new submission
and three unfinished. Submit to Flip median and p95 7.765 and
9.706 ms. 3385 observed changes in the central minute, 56.42/s.
Intervals p95, p99 and max 31.627, 34.652 and 201.089 ms.
95 over 33.3 and 21 over 50 ms, sampler maximum 22.472 ms.
60 keys p95 37.069 ms. Diagnostic only. No release claim.

## S8 P17 Paired TSC, wake and actual movement windows

At 22ab537285, P16 instrumentation with QPC brackets around
WHP TSC reads at VP return samples and markers for Machine arms,
listener callbacks, budget yield flag clear and return. Same
installed driver pair, one VP, isolated Overlay, 664 by 521,
ambient DPI, no production changes. Both reported DWM on and
4560 moves with zero timing query errors. Win7 export differed
from byte 291751, past the last movement used (4249). Both
exited normally. Keep these diagnostic observations separate
from P13 and release data.

| Central host minute | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Timer arms | 85127 | 96666 |
| Timer / GPU callback marks before clear mark | 0 / 1 | 1 / 1 |
| Retraces / VSync ACKs | 3592 / 3591 | 3599 / 3599 |
| Observed changes/s | 57.07 | 56.97 |
| Gap p95 / p99 / max ms | 19.257 / 34.520 / 70.032 | 18.784 / 34.956 / 234.922 |
| Over 33.3 / 50 ms | 77 / 9 | 79 / 20 |
| Sampling max ms | 48.108 | 15.576 |
| Process CPU s | 37.891 | 47.938 |
| Key marker p95 ms, 60 keys separately | 36.625 | 37.510 |

Only three marks preceded the clear marker. Their enclosing
Flip durations were 16.94, 18.68 and 19.26 ms. Mark order does
not prove an actual lost wake. No evidence to change the lifetime
barrier. The Win7 sampler itself stalled. No attribution of all
visible gaps to actual rendering stalls.

Interpolate guest TSC at call entry and return between adjacent
guest TSC samples using the midpoint of each host bracket.
Over the host minute plus five seconds either side, both TSC
series are increasing. Absolute residual from endpoint line
p99 / max us 14 / 157 and 10 / 150. These are not guarantees
on individual timestamps. Moves 480 to 4079 span 60318.445 and
60057.517 ms at entry. Guest QPC after the calls spans 60294.700
and 60056.828 ms. Both report only 60/1 in that range. Do not
treat the guest move range as the same minute as the host ROI.

For each internal VSync ACK, ask whether the interval through
the next ACK lacks a first B or P after a Flip. Split by primary
DMA in the **preceding** ACK interval. This differs from P16.
Multiple gaps may overlap one long call.

| No first submission | Win7 | Vista |
| --- | ---: | ---: |
| With DMA / without DMA | 7 / 149 | 74 / 102 |
| With DMA and previous call over 16.667 ms | 0 | 45 |
| Without DMA and no move entry in preceding interval | 103 | 75 |
| Without DMA and next entry within 1 ms after ACK | 100 | 66 |
| Without DMA, median next entry after ACK ms | 0.201 | 0.276 |
| Without DMA, previous call median ms | 0.613 | 1.173 |

Offline sensitivity at 1000 fixed phases across one 60 Hz
period from first ACK. Use 3597 consecutive slots. Best counts
with a new call starting inside a slot are 3508 and 3485.
Allowing any point between entry and return, greedily matching
each call to at most one ordered slot gives 3529 and 3500.
Both below 3568 required at 59.5/s over these slots. This tests
the recorded supply without carrying queued work across slots.
It is not a hard limit on physical presentation or evidence
for delaying frames. Preserve real retrace and application
behavior. Target movement wake variability and long guest
execution separately. S8 remains open.

### S8 P18 Page-aligned primary pairs

At 32e82bc5e8 the 664 by 521 surface contains 1383776 bytes,
but the second starts at 1384448. The 672 byte gap changed the
WHP observation range on every flip. Preserve the observed
spacing on return to zero. Bound writes relative to each origin,
exclude padding and invalidate the peer relative to that origin.
Unknown spacing falls back to a single view. A missing clean
proof still invalidates both surfaces. The native scanout and
GPU checks passed including packed and padded peer erase, writes
across and within the gap and a last-pixel flip without VP proof.

One VP, ambient 150 percent, two overlapping windows, 1.18 on
both installed disks in serial Overlay. Same diagnostic markers
as P13, 60 s host motion window. No historical run. Count N to G
after the dirty query through scanout and M to N for the query.
Win7 export errors start at byte 291751 after the motion range.
Both exited through X.

| Changed scans only | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Clean proof, P13 then P18 | 0/3511 to 3506/3506 | 0/3441 to 3420/3420 |
| P18 partial width | 3505 | 3420 |
| N to G median us | 168 to 106 | 153 to 98 |
| N to G cumulative ms | 598 to 380 | 570 to 350 |
| M to N cumulative ms | 257 to 267 | 224 to 275 |
| Submit to Flip median / p95 ms | 7.615 / 9.914 | 7.284 / 8.857 |
| Flip / observed changes | 3506 / 3506 | 3426 / 3418 |
| Changes per second | 58.43 | 56.97 |
| Visible p95 / p99 / max ms | 18.435 / 33.620 / 36.417 | 19.119 / 34.519 / 199.943 |
| Over 33.3 / over 50 ms | 46 / 0 | 91 / 15 |
| Input p95 ms | 35.553 | 35.848 |
| Process CPU s during motion | 34.406 | 45.734 |

The bounded scan saves work even including the larger dirty
query. No overall update rate gain claimed. Of 3599 complete
scan intervals 91 / 173 lacked new work and 3 / 0 had unfinished
work. Vista's longest Flip interval was 199.563 ms, with a
maximum pre-submit gap of 193.189 ms. Host sample intervals
peaked at 18.298 / 14.537 ms. These are diagnostic results,
not a release or evidence of sustained 60 Hz. S8 remains open.

### S8 P19 Movement delivery and time before the ACK

Offline at cbf99b8c3d. Reuse P17 paired TSC samples and interpolate
as above. For each ACK in the host minute require both no movement
entry since the preceding ACK and **no** B or P in the following
interval up to the next ACK. Even a continuation of an earlier
submission disqualifies the interval here, unlike P17. Use adjacent
events outside the window at its boundaries. Count actual overlaps
of Machine run calls and Flush calls with the last 3 ms before the
ACK. Run calls include waiting and virtualization.

| P17 subset | Win7 | Vista |
| --- | ---: | ---: |
| Qualifying / total ACKs | 98 / 3591 | 145 / 3599 |
| No Flush overlap | 90 | 145 |
| Median time inside Machine run in last 3 ms | 2.559 | 2.610 |
| Next move starts within 1 ms after ACK | 84 | 73 |
| Of those, no Flush overlap | 78 | 73 |
| Previous move still running at ACK | 0 | 50 |
| Distinct moves spanning those ACKs | 0 | 26 |

The last two categories of timing (next entry within 1 ms and
previous move still outstanding) did not overlap. Do not infer
ordering within the P17 timing uncertainty or runnable state from
entry time. A blanket asynchronous Flush change cannot explain
these missed opportunities. Keep the cold worker boundary.

Independently on P18, measuring scan time relative to the earliest
phase of a 60 Hz grid indexed by the 3600 observed scans, the
largest residual on interior intervals without B or P was 0.620
and 0.903 ms respectively. In Vista the longest adjacent post-move
QPC interval was 221.12 ms ending at move 2485. The call itself
occupied about 206 ms by guest TSC, with 15 ms of preceding Sleep
calls, using the whole 76 s average cycles per reported ms.
Approximate uptime at entry 106 s. P14 instead stalled between
calls. There is no thread trace for this P18 incident. Distinguish
late entry from long calls before attributing losses to the
scheduler or guest workload. No workload or timing changes.

### S8 P20 Sparse input and short movement gaps

Offline after 5ca02402ec. In P18 match the host key post to the
first observation of the requested colour. All 60 intervals on each
guest contain a first B or P after a VSync ACK, exactly one F
(NEXT_SCANOUT), one retrace between F and the changed scan, and
exactly one changed scan before observation. These are temporal
matches, not guest present IDs. The WDDM address callback writes
NEXT_SCANOUT only for FlipOnNextVSync. Preserve that boundary.

| P18 sparse input, median / p95 ms | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Post to first board submission | 11.242 / 18.258 | 11.813 / 18.386 |
| First submission to F | 1.177 / 1.788 | 1.220 / 1.754 |
| F to changed scan completion | 14.868 / 15.461 | 14.648 / 15.203 |
| Post to changed scan completion | 27.278 / 34.023 | 27.550 / 34.444 |
| Scan completion to observed colour | 1.792 / 2.782 | 1.653 / 2.630 |
| Post to observed colour | 29.355 / 35.553 | 29.242 / 35.848 |

In each guest six keys span two ACKs before submission. All six
exceed 30 ms before observation, as do 16/54 and 18/54 with one
ACK. Even at scan completion alone 14 and 12 keys exceed 30 ms.
Do not sum percentiles. Earlier window delivery alone cannot meet
the target on these samples. Input remains open.

Separately group P10 move entries 480 through 4079 by adjacent
post-call refresh count. For increases above one with entry gap
under 25 ms, Win7 has 139 pairs, median gap 18.07 ms and observed
Ready 4.60 ms. For 3319 single increments these are 16.69 and
4.62 ms. Median Sleep call counts are seven and six. Vista has
203 short multi-increment pairs, median gap 17.33 ms, with 80
second calls above 5 ms versus 122 of 3132 single increments.
Vista lacks Ready events. Entry intervals exclude the second
call but its duration can shift the sampled refresh counter.
These counts cannot establish a dropped frame or justify a
priority change. Keep the P10 long runnable delays separate.

### S8 P21 Single VP work preceding missing submissions

At 8b0f1e04ce reuse P17. For each VSync ACK in the host minute
take only complete WHP counter intervals between the previous
ACK and this one. Group by whether B or P follows before the
next ACK. With no such submission, separate calls still inside
SetWindowPos at this ACK, then a next entry over 20 ms away,
then no entry since the previous ACK and next entry within 1 ms.
Split pending calls by primary DMA read transfer in the preceding
ACK interval. All intervals classified including those with no
whole sample. Counter error deltas zero.

| Guest / condition | ACKs | Covered ms | VP runtime % | Hypervisor % | I/O intercept % | IDE service % | PM exits/s | HLT/s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Win7 submission | 3445 | 42590.627 | 18.40 | 6.83 | 1.97 | 0.07 | 0 | 547 |
| Win7 late entry within 1 ms | 84 | 1016.450 | 14.65 | 6.67 | 1.87 | 0.04 | 2 | 555 |
| Vista submission | 3424 | 42514.641 | 26.15 | 10.26 | 5.79 | 1.41 | 6135 | 412 |
| Vista late entry within 1 ms | 73 | 960.307 | 24.34 | 8.80 | 4.27 | 0.24 | 4664 | 469 |
| Vista pending with read | 45 | 575.870 | 37.96 | 18.26 | 15.09 | 10.05 | 10422 | 5 |
| Vista pending without read | 18 | 230.581 | 30.01 | 8.84 | 3.90 | 0.06 | 4215 | 425 |
| Vista next entry over 20 ms away | 12 | 153.731 | 41.97 | 24.11 | 22.24 | 3.15 | 54960 | 0 |

Rates use covered time, rounded to nearest whole event/s.
Other cases (62 Win7, 27 Vista) excluded from this table.
Hypervisor time is within runtime. Intercepts cover all ports.
Do not add these percentages or count the remainder as CPU idle.
IDE is the Machine service call, not guest filesystem time.
The twelve Vista ACKs span 32.949 to 33.132 s of host motion
inside a single 235.696 ms move gap. No HLT intercept was
counted there. The high PM rate is specific to this incident.
Neither guest shows higher aggregate I/O intercept share on
the near-edge late entries. Skipping clock reads or increasing
disk read-ahead would not address that common case. Preserve
the deadline and storage contracts. No production change.

### S8 P22 Sampler identity and observed motion

At e11792411e, temporary builds only. Single VP, 664 by 521,
ambient scaling, isolated Ethernet, installed 1.18 in Overlay.
Win7 trial retained the last verified slot-zero area within a
stopped-VP group, excluding disjoint atlas footprints. Neither
containment nor same-binding misses fired in the measured minute.
3451 Flips, 3447 changed scans, 3025 observed changes. After
52.344 s the client reading stayed at position 134 width 244
through the end despite 292 changed scans in the last five seconds.
The subsequent result page was readable. No simultaneous internal
position or occlusion proof. Keep this failure unassigned. Discard
the prototype, no production branch or Vista rollout.

Instead record ordinary slot-zero checks between group start and
staging, keyed by address, size, pitch and sample flags. Require
a single earlier non-tiled rectangle containing the request.
This is an upper bound on reuse, not a proof of resource lifetime.
Win7 had zero such matches. Vista had 3224 hits totalling 2.09 ms
of check time. Largest unchanged-view cost was 804 ms across 6979
Win7 hits at 1357 by 780 and 786 ms across 6780 Vista hits at
1199 by 774. Retain comparisons across submissions for direct
writes, DMA and aliases. The same address cannot prove clean pixels.

Record the longest constant colour run on the motion line at
scanout and client sampling. Search the next three client reads
for the same position and length. Consecutive changed scans all
had distinct codes. Turns can revisit positions. This match is
not a presentation timestamp. Every clip box covered the logical
client, never minimized, but WindowFromPoint at the region centre
returned a different HWND throughout. Treat as client DC evidence
only, not unobscured physical visibility or an explanation of the
earlier freeze.

| Central 60 s, diagnostic | Win7 | Vista |
| --- | ---: | ---: |
| Flips / changed scans / matched codes | 3489 / 3483 / 3483 | 3385 / 3380 / 3375 |
| Maximum changed scan gap ms | 66.732 | 233.570 |
| Client samples / changes per second | 7193 / 58.05 | 7184 / 56.22 |
| Client p95 / p99 / maximum ms | 18.448 / 33.519 / 72.799 | 31.918 / 35.528 / 234.156 |
| Maximum sampling interval ms | 45.939 | 76.234 |
| Above 33.3 / 50 ms | 45 / 4 | 104 / 17 |
| Motion process CPU s | 34.828 | 44.125 |
| Sparse key p95 ms | 68.321 | 35.972 |

All three runs completed 4560 moves with composition on, zero
query errors and normal X exit. Win7 invalid export pixels begin
at byte 291751 beyond the analysed range. Vista export intact.
Both footprint traces report 60/1 for moves 480 through 4079.
Win7 reported 293 earlier readings at 60/2. Do not extrapolate
central cadence to the separate key period. S8 remains open.

### S8 P23 Motion supply and reversal aliasing

Diagnostic only on P22's instrumented current build, installed 1.18
drivers, serial single VP Overlays and ambient 150% DPI. Keep the
664 by 521 overlapping windows, 280 pixel travel and 840 pixels/s.
Request 7 pixels at 120 Hz in place of 14 at 60 Hz to test whether
the compositor has a fresh position. Both completed 9120 moves in
76 s with composition enabled, no move or timing API failures and
normal X shutdown. Retain every second movement record. Win7 export
damage starts at byte 291751 beyond the central records. Vista intact.

| Diagnostic boundary | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Guest records 480 to 4079, frame / refresh delta | 3611 / 3611 | 3602 / 3602 |
| Host central 60 s, retrace scans / Flips / changed scans | 3597 / 3569 / 3459 | 3600 / 3518 / 3478 |
| Between scans, no new work / unfinished without Flip | 15 / 14 | 74 / 7 |
| Flip but unchanged, interior intervals / direction reversals | 109 / 107 | 40 / 40 |
| Changed scan p95 / p99 / maximum ms | 17.245 / 33.561 / 82.116 | 17.146 / 33.557 / 200.162 |
| Process CPU s / separate key p95 ms | 38.703 / 35.327 | 47.563 / 35.942 |

Use the P22 flat run start as a position proxy. Carry it through
unchanged scans and count opposite nonzero steps bracketing a repeat.
The sampled positions include 267, 281, 281, 267. A forward and a
backward step can land on the same pixel. Keep all repeats in the
result. P22's original Win7 trace has zero such reversals in five
interior repeats. Extra requests change the workload and cannot
qualify the original test. Guest counts use distinct boundaries
and cannot establish delivery to the host.

Test client root ownership at the centre and four inset corners.
Win7 had 2725 of 6795 samples clear, initially 22.70 s at 57.35
changes/s. Vista had 376 of 7196 clear. A separate interruption
accounted for 2350 minimized samples and a 19.740 s client
change gap. Reject both runs for sustained visible rate. Neither
guest counters nor client DC capture prove physical presentation.
Investigate remaining service gaps separately from reversals.

### S8 P24 Long scans and guest position delivery

Offline at 70d545500d. Keep the original movement and supplemental
request rates separate. Between consecutive changed scans in the
central host minute, count intervals over 33.3 ms. First isolate
multiple Flips. For single Flips classify by at least one 60 Hz
period from the previous changed scan to first B or P, then over
13 ms from first submission to Flip, then all remaining intervals.
Submission spans include intervening work and waiting.

| Source | Single Flip submit to Flip median / p95 ms | Long gaps | Multiple | Before submission | Submission | Other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| P22 Win7 | 7.324 / 9.917 | 67 | 5 | 61 | 1 | 0 |
| P22 Vista | 6.996 / 9.002 | 107 | 5 | 101 | 0 | 1 |
| P23 Win7 | 7.871 / 10.807 | 72 | 58 | 9 | 2 | 3 |
| P23 Vista | 7.652 / 9.608 | 60 | 27 | 29 | 2 | 2 |

P23's longest changed scan intervals were 82.116 and 200.162 ms.
First submission at 49.5 and 184.2 ms, Flip at 66.1 and 190.9 ms
relative to the previous changed scan. Both occurred under cover,
neither while minimized. These are internal timings only.

Reuse P17's paired clocks and original 60 requests/s. For each
VSync ACK in the host minute with no B or P before the next ACK,
take the last movement entered before this ACK. Split open calls,
calls returned before the preceding ACK, then remaining returns
by entry before or after the preceding ACK. Count overlaps per
ACK, so a long call can appear more than once. Match the expected
flat run start (window x minus 12 plus 8) and length 244 at least
once from 2 ms after this ACK to 1 ms before the next. This is
a client DC position observation, not a unique frame identity.

| Last move, intervals / matched positions | Win7 | Vista |
| --- | ---: | ---: |
| Still inside SetWindowPos | 6 / 0 | 63 / 50 |
| Already returned before previous ACK | 68 / 60 | 52 / 52 |
| Entered before previous ACK and returned since | 30 / 30 | 43 / 43 |
| Entered and returned since previous ACK | 42 / 26 | 17 / 14 |

Of 116 and 159 matches, 110 and 88 had the next movement
return within 3 ms after this ACK. All waited over 10 ms from
that return to first B or P, median 15.871 and 15.810 ms.
109 and 86 still qualify with returns between 0.2 and 2.8 ms.
81 and 62 of the original subset are over two positions away
from either turn. This identifies a one-period delay before
submission even with quick movement returns. It does not locate
the compositor's consumption point. Do not assume a call in
progress means its pixels are missing, advance VSync, or count
these gaps as GPU execution. S8 remains open.

### S8 P25 Composition phase on quick returns

Reuse P17 at b2fbba65b9. Start with every interval from an
ACK in the host minute to the next ACK without B or P. Select
the first move entered after the first ACK if it returns within
3 ms of that ACK. Do not require a position match here. From its
post-call QPC and paired return time project qpcVBlank onto host
time and keep readings within 3 ms of the ACK. Use signed
low-word differences over these short intervals. The documented
[DWM timing fields](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ns-dwmapi-dwm_timing_info)
identify a composition time and frame number. They do not
specify when the compositor consumed a window move.

| P17 diagnostic, medians in ms | Win7 | Vista |
| --- | ---: | ---: |
| No B or P / quick returns / matched blank | 146 / 121 / 111 | 175 / 88 / 87 |
| qpcCompose minus qpcVBlank | 0.102 | 0.133 |
| Post-call QPC minus qpcCompose | 0.778 | 0.832 |
| ACK to next B or P | 16.753 | 16.771 |

Split matched samples by cFrame increment since the prior move.
Crossing means the prior call spanned the preceding ACK by P17
interpolation. Report entry spacings and previous call durations
as separate medians.

| Guest / increment | Cases | Crossing | Entry spacing ms | Previous call ms |
| --- | ---: | ---: | ---: | ---: |
| Win7 / one | 36 | 25 | 17.809 | 7.302 |
| Win7 / two | 75 | 4 | 18.459 | 0.496 |
| Vista / one | 48 | 34 | 18.091 | 4.587 |
| Vista / two | 39 | 4 | 18.494 | 0.542 |

Subtract the call TSC duration scaled by the post-call QPC to
return TSC ratio over moves 480 to 4079. Estimated entry follows
composition by median 0.073 and 0.080 ms. Only 36 and 20 estimates
exceed 0.2 ms. Do not resolve sub-sample ordering from the medians.
Both populations exceed one nominal period between move entries.
The two-increment group does so even with short previous calls.
A cFrame increment alone cannot stand in for a changed surface.
No clock, application cadence or presentation change adopted.

### S8 P26 Periodic requests at the display boundary

At b5638e95d1 build a private diagnostic DLL on Z. Keep the
P17 TSC brackets and P22 motion line. Record accepted WHP
interrupt requests, CMOS index and data transfers including
continuations, device deadlines and display acknowledgements.
No production, frozen source, guest, scheduling or timer change.
An initial launcher returned 5 before the taskbar with a mixed
set of cached and current objects. Rebuild the full affected
object set, including the product, session, scanout and GPU.
The status is from the launcher, not a diagnosis of a WHP call.
The first Win7 trace omitted APIC requests and software port
continuations. Reject it for attribution. Keep both failures.

Serial Win7 SP1 and Vista SP2 Overlays on installed 1.18,
one VP, isolated network, ambient 150% scale, 664 by 521 client.
Original 4560 moves per 76 s and 60 separate keys. DWM on, no
timing API errors, normal shutdown. Win7 export errors start
at byte 291751 beyond the analysed records. Vista export intact.
All client samples had at least one covered test point. None
were minimized. Do not claim unobscured visible performance.

| Central host minute unless noted | Win7 | Vista |
| --- | ---: | ---: |
| Flips / changed scans | 3507 / 3503 | 3409 / 3403 |
| Scan gap p50 / p95 / p99 / max ms | 16.674 / 17.200 / 33.457 / 50.060 | 16.679 / 17.488 / 33.574 / 233.565 |
| Scan gaps over 33.3 / 50 ms | 51 / 1 | 86 / 12 |
| Process CPU s / separate key p95 ms | 43.828 / 35.473 | 38.984 / 36.425 |
| Vector 209 requests / register C reads with PF, padded 61 s | 62317 / 62317 | 62358 / 62358 |
| Request to PF read p50 / p95 / p99 / max ms | 0.066 / 0.104 / 0.164 / 1.902 | 0.062 / 0.104 / 0.174 / 2.346 |
| VSync ACKs / no B or P through next ACK | 3600 / 93 | 3600 / 190 |
| Of those, next move returned within 3 ms | 84 | 123 |
| Of these quick returns, PF read between scan start and ACK | 74 | 102 |
| Scan start to ACK median ms for quick returns | 0.446 | 0.483 |

Pad by 500 ms on each side for pairing. Exactly one accepted
209 per PF read including the first, none left over. Use only
complete inter-read intervals for latency. At all 3600 ACKs
on each guest the latest accepted 209 already had its PF read.
This measures service after WHP accepts the request, not time
from the oscillator edge. The next board deadline is not tagged
by source. Neither merged periodic edges nor delayed guest
thread dispatch are excluded. No case for advancing VSync or
changing interrupt priority. S8 remains open.

### S8 P27 Display-first wake trial

At dc57aa1c0b reuse P26. Estimate the 60 Hz phase from the
minimum scan entry less its ordinal times the period. Inspect
the last arm before nominal retrace. Select arms of at most
1 ms where the preceding settlement marker plus requested delay
falls within 20 microseconds of nominal retrace and the next
reported device deadline follows retrace by less than that
delay. Settlement marker time approximates the earlier clock
sample. This cannot identify the device or exact oscillator time.

| P26 central minute | Win7 SP1 | Vista SP2 |
| --- | ---: | ---: |
| Selected arms | 832 | 838 |
| Later device deadline already due at scan entry | 764 | 666 |
| No B or P after corresponding ACK until next ACK | 18 | 46 |

Even crediting one extra changed scan for each of those empty
intervals would give 58.68 and 57.48/s with other work fixed.
This is sensitivity only. Changes in scheduling can affect
subsequent frames.

Test a private Z candidate with the P26 markers. Extend the
device-first host wake cap to the reverse order. For a running
VP with active VSync, two distinct future deadlines and a wait
through the earlier edge within the requested host timer period,
cap the one-shot at their separation rounded up to microseconds.
Retain IDE write slices, real device and refresh deadlines,
VP budget, idle waits, interrupt arbitration and scanout.
Same original motion and installed 1.18 serial Overlays. Both
completed 4560 moves, 60 keys and normal exit with DWM enabled
and zero timing query errors. Win7 first invalid export byte
291751, Vista intact. Covered samples preclude visible acceptance.

| Central host minute, diagnostic | Win7 | Vista |
| --- | ---: | ---: |
| Additional shortened requests | 935 | 1042 |
| VSync ACKs / intervals without B or P | 3591 / 111 | 3600 / 148 |
| Flips / changed scans | 3474 / 3475 | 3448 / 3443 |
| Changed scan p95 / p99 / max ms | 17.171 / 33.490 / 199.833 | 17.218 / 33.584 / 250.040 |
| Over 33.3 / 50 ms | 62 / 3 | 70 / 12 |
| Process CPU s / separate key p95 ms | 31.656 / 37.023 | 46.859 / 37.337 |
| Vector 209 requests / PF reads over padded 61 s | 62336 / 62336 | 62271 / 62271 |

Win7 had a 170.753 ms gap from settlement to next arm within
a 204.582 ms independent client sampling gap beginning 35.560 s
into motion. No proof of a common cause. Preserve it. Flips
and changed scans are independent counters. Against P26 Win7
lost 28 changes while Vista gained 40, both key p95s increased
and Vista retained 12 scan gaps above 50 ms. No consistent
improvement under actual workload. Reject the candidate.

## S8 P28 release

P28 ead3699f3d publishes P13 cd94f549da and P18 cbf99b8c3d after
P27 7446fd4aa1 rejected the wake experiment. From the accepted
0a9f853a14 baseline only RunOS was affected. The P3 host hash still
matches. Released runoswhp.dll SHA-256
f0f2ae3613a5060e3f662a77b12d3e694ced56750b5497c89dd8aa8e98d284f3.

* App run-b0fd5375-86f0-479d-9f2e-57a8ed6f1e83 built in 34.694 s.
  Publication run-72f61cea-7b15-40de-9235-2b76f43ec56f.
  Eight jobs, gate and units passed. Console, lease, guest-dos,
  guest-qualify and guest-pci reported machine failure 7. Guest-sp2
  timed out with execution status 5, VP 7 and linear FFFFFFF0.
  Initial attempt 66.889 s. No attribution to memory pressure from
  concurrency alone.
* Resume run-34ba4283-96f4-4794-9858-eda29b077039 rejected the changed
  job count before tests in 7.325 s. With the same publication and
  two jobs run-5bc9dc8e-87f1-4753-b48b-f2e8678e301d passed gate 1/1,
  units 8/8 and integrations 21/21 in 59.221 s including 47.533 s
  tests. Reused inventory and binaries. Repeated successful checks
  because the lower concurrency required a new test receipt.
* Review run-ef54d17a-d113-437d-9752-7a392278f687, commit receipt
  run-298b4c47-710d-4521-9d9d-5c84f7d83a5a and verified push
  run-1e714b1c-6971-4652-bba9-5727186ec926. No other receivers changed.

## T45 closure

S8 P29 closes T45 at owner direction using existing guest evidence.
The owner requested transfer of remaining gaps. This is acceptance of
the measured scope with open limits. Stable 60 Hz and complete native
WHP ratios remain unproven. No driver, VHD or display setting changes
in this closure. The P3 and P8 published samples predate P28. The
P13 and P18 diagnostic runs cover the retained changes separately.

| Ledger | Accepted evidence and disposition |
| --- | --- |
| S1 time | Keep phase boundaries, independent guest and host clocks and sampling uncertainty. P8 visible 57.40 / 56.47 changes/s on Win7 SP1 / Vista SP2. |
| S2 exits | Preserve the exit and yield breakdown. The [comparison](../proposals/m2-vm-comparison.md) receives missing matched reference work. |
| S3 continuation | Keep e80f1a7075 and the S3 consumer releases. Compare completed work and re-entry cost, including unsuccessful searches. |
| S4 clocks | Keep ambient DPI and existing active time. Transfer the QPF outlier and independent absolute clock proof. |
| S5 interrupts | Retain PIC masking, reset and APIC observations. P26 paired 62317 / 62358 periodic requests with reads. Keep startup failures open. |
| S6 halt | Idle diagnostic 5.76 / 24.84 percent of one core. Separate background work, HLT, PM and cancel costs. |
| S7 stalls | P24 found pre-submit waits in 61/67 and 101/107 long gaps. Keep the original 300.792 ms stall unassigned. |
| S8 qualification | P3 four lifecycle samples, P8 installed 1.18 cold checks and 20 redraws each, P26 timing, P28 publication. Preserve misses and failed trials. |

### Eight review gates

1. P13 reduced draw setup wall time from 629/659 to 117/111 ms
   per diagnostic minute. P18 reduced cumulative N to G from
   598/570 to 380/350 ms. No equivalent FPS gain inferred.
2. Retain P13 decision review and its unchanged maximum of 42.
   P18 bounds ranges relative to each primary and preserves the
   single-view fallback. Closure changes no production branches.
3. Machine owns device states and scan damage. Board supplies surface
   layout. No guest-driver protocol change.
4. Since 0a9f853a14 production +91/-24 and tests +70/-12 lines.
   Keep bounded descriptor reuse and the existing scan path.
5. No reverse dependency, frozen extension, per-guest tuning or
   change to Soft timing in this release.
6. Console, GPU and scanout fixtures cover the affected paths.
   P28 documents the repeat and exact accepted selection.
7. Reused S1 through S8 profiling and one scoped build. No old
   version rerun or new comparative performance claim.
8. Preserve packed and padded pairs, CPU write visibility, conservative
   invalidation, binding and release symmetry. P27 remains rejected.

Next investigate [nested faults](../proposals/m2-whp-nested-faults.md),
then compare platforms and address the [ranked gaps](../proposals/m2-performance-gaps.md).
Keep [residual risks](../states/TODO.md#t45-residual-risks) visible through
[combined acceptance](../proposals/m2-acceptance.md). Dual VP remains last.
