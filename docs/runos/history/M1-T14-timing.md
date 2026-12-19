# M1 T14 Board timing and host waits

## S1 acceptance

P1 345724ed0 after [T13](M1-T13-vga.md#s6-acceptance). Windows, no
production changes. Recomputed from [archived rows](../etc/m1-vga-access.md#host-waits-and-interactive-checks).
No original ABCD zip found in build or O:/tmp. No raw replay claim.
Difference C minus A, ms. Excess is actual minus requested duration.

| Phase | Wall | Requested | Excess | Actual wait | Wall less actual wait | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| off | 1282 | 753 | 594.9 | 1347.9 | -65.9 | -235 |
| desk | 1273 | 781 | 799.7 | 1580.7 | -307.7 | -578 |

All four historical samples timed out at the wake event. Both more
requested time and excess delay explain the additional wall. Do not
add process CPU to the blocking duration. Other threads run during it.
No proof of a specific kernel timer cause.

Diagnostic A, installed Overlay with the T13 S6 inputs and QPC around
the existing event wait. Initial scratch compile lacked Windows
declarations. With those included, exact SP2 login at 16.453 s and
clean pause/exit. 1028 one-ms waits, one signal, 11.632881 s observed.
Seconds 17 through 23 from first driver entry, grouped by wait start,
472 timeouts requested 472 ms, actual 5403.792 ms, maximum 17.4404 ms.
Process CPU over the post-match 10.016 s was 2.203125 s (22.00% of
one logical processor, includes settling). Driver and launch epochs
differ. S4 must measure wake overshoot independently from deadline
rounding. No latency comparison with a different workload.

### Observer inventory

RunOS board/pc.c, board-at/parity.c, board-base/machine_board.c
and board_deadline.c. Counts refer to the [10.004 s diagnostic](../etc/m1-vga-access.md#deadline-owners),
not the launch above. 1990 + 1299803 + 649886 - 166 ties = 1951513
advances. No exclusive CPU attribution from event counts.

| Source | Consumer and obligation |
| --- | --- |
| PIT0, 1193182 Hz input | 1990 edges. Preserve IRQ0 assertion and PIC ordering. |
| PIT1, same clock | 1299803 transitions. Port 61h bit 4 samples OUT1. AT rising edge sets refresh pending and invalidates external cycles. Non-AT DMA binds channel zero. Keep profile-owned wiring. |
| PIT2 | Port 61h gate, bit 5 and speaker must observe programmed phase. |
| Core refresh | 649886 next-tick grants. scheduler.c commits even zero-length holds. Preserve pending and busy ordering where wired. |
| DMA, 4772728 Hz | Requests can project a clock tick. Keep normal DRQ, service and hold transactions. |
| RTC, 32768 Hz and PIC | Next programmed IRQ and PIC event participate independently. Keep cascade and acknowledgement. |
| VGA | Dot clock and three phases drive status. No substitute for retrace reads. |
| Host | driver.c waits only after zero-tick interrupt wait. heartbeat.c samples unpaused QPC and advances one overdue event or rounds up to 1–10 ms. Control can signal the event. Keep IDE service, input and bounded stop. |

Core transaction.c invalidates external_cycle on pulse. Soft
machine/cpu_bus.c consults this state for page hits. MyDeskPro386 uses
2048-byte pages. WHP machine.c requires page_bytes zero. RunOS has no
page cost. B can omit the physical refresh wire on RunOS while keeping
Port B, normal DMA, the default, and every historical profile intact.
Do not key policy on backend. Evaluate B before C and defer backlog
aggregation. Keep the T13 S6 preview a5a42728, checks and local
wait.csv through S5. Remove S1 binaries after exit.

## S2 acceptance

B, after P1 4125a9c69. Added refresh_disconnected at the end of the
Board DMA wiring declaration. Rebuild owners for the struct layout.
No change to Core ABI. Explicit in RunOS only. Check the same selection
both at DMA setup and PIT rebind. Leave PIT counter programming, its
ordinary deadline, Port B and speaker, external DMA and management
inputs unchanged. Zero retains the original profile, AT and DMA cases.
No backend selectors. No PIT projection claim.

Existing AT assembly, 5160 and board plan positional initializers
now name fields. The strict local build detected the omitted new
member. The old executable target was absent. Resolved the current
board clock suite through Ninja and selected the single authority test
through CTest. The direct edge after configuration and 40 ticks on
each of two resets showed no latched request. Both OUT1 levels were
read at Port 61h. Historical HOLD, DMA0 and profile tests retained.

Windows receipt baseline e89a6e984. Shared Board and RunOS,
six historical PCs with all variants, independent Board and
unchanged other products. Build run-1d2e7e07-1c9d-494d-8848-ca44a417606a
729.111 s including 711.403 s build, 1400 C compilations, 625 EXE
links including tests, 126 static libraries. Nine configurations
regenerated and two reused. This is not a private App delta.
Publication run-bc51306a-fcd1-49f3-bd1d-271509af4aef took 8.841 s.
16 installed hashes and eight frozen trees verified. Preview
6043e8adbf1d93ddaa04648970e3e19d638039613fefbc7b7baa8b0197b984f7.
Test run-21a9643f-b5ba-4649-9e5c-5ff9dcff5e5a took 385.155 s.
1187 executions plus 18 equivalent, all 131 batches passed. RunOS
20 integrations spanned about 29.29 s, cumulative 76.662 s.

Installed diagnostic B at exact login in 16.047 s. Pause/exit OK.
CPU 1.984375 s over 10.000 s, 19.84% vs S1 22.00%. Last seven full
driver seconds 18–24 had 474 one-ms timeouts taking 5735.698 ms
(maximum 16.779 ms). Whole run 1055 waits, one signal. Removing
refresh grants alone did not remove the OUT1 deadline. No statistical
speed claim. Use B for the next diagnostic and retest these observations
before final timing acceptance. Retain the small S2 diagnostic source
and receipts until S5. Coordinator removed own binary scratch.

P2 27bab7270, P3 95c435f90 and P4 13dca4010 pushed and verified on master.

## S3 acceptance

P1 cb4d7c056. Diagnostic C linked a private Board deadline object over
the B libraries. Only a disconnected, non-profile-owned primary counter 1
was excluded from wake selection. Counter advancement, fractional conversion,
PIT0/2, RTC, all device bindings and historical paths remained intact.
No new production API or binary. Reuse B preview and S2 release proof.

The 8254 fixture compared single ticks with intervals bounded by the next
observed output or read. Modes 0–5, reloads 2–65, gate changes, reprogramming,
reset and attaching then detaching OUT1 covered 635904 ticks, 61440 intervals
and 61824 ordered callbacks. All three output levels, read-back status and
both count bytes matched after each interval. This checks the chip and
selection rule, not Board rebind or the full simultaneous DMA/NMI matrix.
A production binding change must invalidate the projected deadline. Direct
output replacement currently does not. Keep all bound outputs scheduled.

Installed SP2 Overlay verified 800×600 at 15.641 s. Process CPU after
match was 0.984375 s over 10.015 s (9.83% of a core vs B 19.84%).
Seconds 17–23 contained 435 timeouts requesting 2498 ms but taking
6235.251 ms, maximum 21.766 ms. One signal in the complete run.
The single faster login does not clear the earlier active regression.
Proceed to S4 then combined S5 gates before promotion. No historical
or guest changes. Local build/t14s3 retains source, response and text
evidence for S4–5 under RunOS ownership. Removed temporary executables,
firmware copies and Overlay configuration after exit.

## S4 acceptance

P1 c343dd39b. A private C build used a high-resolution one-shot timer,
a threadpool wait signalling its own Base event and wait-any with the
original control event first. No change to millisecond rounding, the
10 ms fallback, global timer policy, device settlement or Core. Cancel
and drain before reuse, reset only the alarm event. A separate fixture
exercised 32 pre-signals and 32 control races with a deliberately delayed
callback, checked both queues and destroyed each generation cleanly.

Installed SP2 Overlay reached verified login at 15.562 s, 0.906250 CPU s
over 10.016 s idle (9.05%). In bins 17–23, 642 waits requested 6008 ms
and consumed 6237.707 ms, longest 11.131 ms. C excess fell from 3737.251
to 229.707 ms while actual total wait hardly changed. Different numbers
of deadlines and requests preclude attributing a 79 ms login difference
to the timer. Retain this candidate for S5 control and release review.
Do not infer queue-to-service latency from total waits.

B remains the preview. RunOS retains build/t14s4 source, logs and the
login PNG for joint review. Removed diagnostic binaries, local config,
firmware copies and raw captures after exit. No production or frozen diff.

## S5 acceptance

P1 73b5bc170. Windows x86 and x64, verified base 13dca4010. Shared
x86-nxvm adds an optional polled-counter wake query. The full observation
and its cache retain all three edges. PIT callbacks override polling,
binding invalidates projections, and clock conversion and counter advance
are unchanged. Only the disconnected non-profile primary uses the new
query. No Soft, WHP, Machine contract, guest or historical bus change.
RunOS owns the one-shot timer and listener through executor join.
An unsupported high-resolution timer flag retains the bounded Base wait.
Other creation failures unwind. A pre-build wiring error in the fallback
was fixed before qualification. No system timer resolution change.

| Phase | Receipt | Wall s |
| --- | --- | ---: |
| Build | run-dd497f00-c5de-43b4-9de0-21ff3384c70c | 740.573 |
| Publish | run-22da7ee9-d71d-490d-be20-196bb859996f | 8.732 |
| Test | run-60a0792a-c114-46bd-8c0a-e770f0295e17 | 372.183 |

Build command 728.9 s, 1509 C actions, 639 executable links including
tests. Nine generated configurations, two standalone configuration hits.
131 batches, 1187 executions plus 18 equivalents, 1243.333 cumulative
batch seconds. No failure or replay. All 20 RunOS integrations including
SP2 and DOS gates as registered. Six consumer PCs, independent component
and RunOS selected. MyNES and MyRaidenII unaffected. Eight frozen trees
and all 16 installed hashes checked. Preview c53ba1a7bb67902bd1d627d970ef7a867cdbd1c000a64437960f1a0930ca7b4f.

### Real Windows checks

Control qualification, 21 samples per state. p95 in ms including the
observer poll, not injection-only time. Busy reset/pause/resume/stop
85.181/16.924/16.702/16.266. HLT 51.012/17.511/16.405/16.455.
Maximum observed terminal lag 1.240/9.876 ms. The 20 ms pause and
resume targets held in the fixture.

SP2 Overlay, first text / first linear / exact login in seconds from launch.
Ordinary 1.859 / 14.250 / contaminated. The upper right showed the host
background outside the login panel. A requested repaint recovered the full
hash at 66.094. Exclude this time and the late CPU sample from comparisons.
Targeted check with one resize repaint 1.812 / 13.984 / 15.062,
859.375 ms CPU over 10.016 s (8.58%). Graphical without intervention
2.813 / 23.281 / 24.578 and 10.00% over 10 s. Separate signed-in run
with resize repaint 1.860 / 21.719 / 22.985. A wrong relative helper
path before launch was corrected. First text to login 21.765 and
21.125 vs T13 median 20.782. Most of the slower sample preceded graphics
(first 640 at 7.547 vs 6.797). Do not claim a whole-boot speedup.

The stock GUI run reached the desktop, received Alt+F4 and Ctrl+Esc,
and shut down through the guest dialog. From the first 640 frame to
the final safe paint 4.088 s (500 ms polling), still above 3 s. Same
green intermediate and final raw SHA-256 ec4e9d3a8f27d7ca498b9a0f81d603f17f57d605df3b32d1ee8914e2d68b9a88
as the earlier final reference for the latter. T16 must trace first
paint across guest, retained frame and native client. No Window blame.

### Separate instrumented sample

Private diagnostic copies of current driver, heartbeat, Board and PIC
objects linked against the same remaining inputs. 176 s wall, zero
refresh grants. Seconds from first probe. CPU is process time per
logical CPU. Due counts host settlement calls on a due deadline, not
every intermediate counter transition or every internal advance.
IRQ0 from first assertion to master acknowledge, not ISR execution.
Overlapping assertions before acknowledge share the original timestamp.

| Interval | CPU % | Due/s | Wait count | Requested/actual ms | IRQ0 raised/ack | Mean/max ms | Peak/final due lag ms |
| --- | ---: | ---: | ---: | ---: | --- | --- | --- |
| Boot 9–19 | 81.68 | 119.73 | 283 | 2123/2193.57 | 1098/1097 | 0.010/1.148 | 3.051/0.292 |
| Login 25–31 | 4.91 | 194.57 | 678 | 6312/6580.36 | 700/692 | 0.053/15.706 | 9.148/0.909 |
| Desktop 54–64 | 3.84 | 199.27 | 1092 | 10145/10598.32 | 1099/1099 | 0.009/1.321 | 11.482/0.581 |
| Scroll 90–141 | 102.04 | 18.23 | 0 | 0/0 | 5193/3206 | 1.649/34.635 | 10.581/1.610 |
| Settled 162–169 | 3.13 | 199.75 | 799 | 7487/7771.81 | 799/799 | 0.008/0.154 | 7.686/1.090 |

The listing completed 1438 files and 23 directories. 1987 assertions
arrived while a prior IRQ0 awaited acknowledgement in the scroll bins.
This is not a count of missing guest instructions. Track PIC service and
responsiveness under load in T15–16 and interrupt work. No sustained
settlement debt in these intervals and no wait to optimize in scrolling.
No additional D grouping. Attack the active path separately. The desktop
diagnostic passed 5% but missed 2% and 1%. Do not extrapolate to long
runs or claim matched release CPU from diagnostic data.

### Decision and review

Keep the observable deadline selection and interruptible wait. A/B/C
uses S1–4 and archived interactive pairs, plus S5 release and instrumented
checks. No fresh factorial or SDK replay. Compare [T13](M1-T13-vga.md)
for operand, translation and VP evidence. This task did not alter that
path or remeasure every exit. S5 is combined timing validation, not a
new isolated MMIO score. Recheck interactions in T16.

S5 P2 c85289495 Shared, P3 87d836ee6 NXVM, P4 c3fac1388 RunOS
pushed and confirmed. Seven gates reviewed. No dual event abstraction
or guest-facing timer shortcut. Base owns event semantics, Board owns
selection and PIT owns projections' invalidation. Shared nearest-output
loop, single HLT wait path and separate cleanup keep branches local.
Matching PIT and control tests, release gates once, independent diagnostics
above. Cleaned 129 temporary files (158350942 bytes) after exit. Keep
build/t14s5 CSV, source, logs and selected PNGs through RunOS T16 review.
Next T15 under continuous authorization.
