# T594 S4: Execution throughput and receiving review

Measured on 2026-12-05 after owner acceptance of S3. Production remains
39c39047e; research started at 31a69628e. The
[machine-readable results](t594-s4-performance-results.json) record commands,
hashes, retired work, clocks and all sixteen unchanged release artifacts.

## Outcome

The measured workloads are compute-bound inside the existing Core execution
path. DIR is one symptom, not a special-case optimization target. Boot, input
and pause meet the inherited budgets in these runs; DIR does not. S2/S3 removed
proved redundant work, but this evidence does not establish adequate overall
emulator throughput or a controlled percentage speedup over T593.

No production, permanent test, manifest, configuration or release file changes
in S4. No instruction, device, clock or DOS behavior is bypassed. T594 remains
open for owner review of the unmet performance goal.

## Fixed guest work

The project-owned traffic probe executes one million instructions on the current
Am386SXLV neutral Machine. Every case checks the result 53,392 and exact retired
count; ticks agree across host widths. Stable Release PGO/LTO Core archives are
reused. Measurements are serial, with no concurrent project build.

| Workload | Guest ticks | x64 wall / thread CPU, s | x86 wall / thread CPU, s |
| --- | ---: | ---: | ---: |
| Register MOV/INC/JMP | 3,750,000 | 0.3442 / 0.3438 | 0.4599 / 0.4531 |
| Direct RAM load/store | 4,250,000 | 0.3444 / 0.3438 | 0.4637 / 0.4688 |
| ModRM direct load/store | 4,500,000 | 0.3290 / 0.3281 | 0.5037 / 0.5156 |
| Indexed load/store | 4,500,000 | 0.3459 / 0.3281 | 0.5209 / 0.5313 |
| ROM code with partial provider | 4,250,000 | 0.5378 / 0.5313 | 0.7853 / 0.7969 |

GetThreadTimes has coarse accounting; small differences, including CPU slightly
above QPC wall time, are not a paradox or a precise ranking of short cases.
Simple neutral-Machine paths retire roughly 1.9-3.0 million instructions/s;
the deliberately routed ROM case is slower. That case also has a declining
partial provider and an unrelated overlay: it is not a measurement of every
ROM configuration or proof that ROM lookup alone caused the difference.

A separate existing CPU fixture executes the same register instruction bytes
and verifies one million completions and result 53,392. Its scratch entry keeps
fault diagnostics, omits per-instruction diagnostic copying and uses the
fixture's memory bus rather than Machine routing/arbitration. CPU results are
0.2034 s wall / 0.1875 s thread CPU on x64 and 0.3049 / 0.2813 s on x86.
They establish CPU-only throughput, not a subtractable
measurement of Machine overhead: the bus and time-publication contracts differ.

## Real guest receiving measurements

Reuse the original disposable DOS fixture, original CONFIG and fresh CMOS.
Only the scratch AUTOEXEC replaces automatic Windows launch with the existing
DOS timing marker. The actual App main, board, CPU, Machine and Emulator driver
are linked from current source/Release archives. The probe replaces the product
interactive runner to observe published frames and submit neutral key events.
This is an actual guest execution probe, not a new native Window/RDP test.

| Observable boundary | x64 | x86 | Existing budget |
| --- | ---: | ---: | --- |
| F1 prompt detected | 20.838 s | 33.071 s | Diagnostic boundary |
| DOS prompt | 40.946 s | 63.016 s | 60 / 90 s: pass |
| DOS VER response from cold start | 41.321 s | 63.388 s | Additional boot proof |
| DIR Enter to ready prompt | 4.436 s | 6.080 s | 1 s: **fail both** |
| Maximum of ten key echoes | 47 ms | 33 ms | 250 ms: pass |
| Pause completion | 17 ms | 16 ms | 1 s: pass |

The wrapper measures each real Core run quantum, with two thread CPU reads and
two QPC reads, not a timer on every guest instruction.

| Phase | Host | Retired | Guest ticks | Core wall, s | Core thread CPU, s |
| --- | --- | ---: | ---: | ---: | ---: |
| Start through VER and typing DIR | x64 | 46,143,626 | 255,999,837 | 43.4294 | 42.7031 |
| Start through VER and typing DIR | x86 | 45,770,890 | 253,791,949 | 65.2551 | 63.7344 |
| DIR Enter through key checks/pause | x64 | 3,706,880 | 16,653,551 | 4.9772 | 4.9219 |
| DIR Enter through key checks/pause | x86 | 3,608,576 | 16,070,826 | 6.6068 | 6.2969 |

Phase zero includes command typing after the prompt, so it must not be compared
as if it ended at the boot timestamp. Phase one includes the ten subsequent key
checks and pause, not only DIR. A quantum crossing a phase boundary is attributed
to its entry phase. Polling and asynchronous input produce different retired
counts; these are not fixed-work pre/post comparisons.

Core thread CPU is about 98% of Core wall in phase zero. This locates the major
cost inside execution/routing/time advancement, rather than seconds spent asleep
outside Core. It does not identify one guilty function. The real board-equipped
phase retires about 1.06 million/s on x64 and 0.70 million/s on x86, much below
the simple neutral probe, but different instruction mixes and board contracts
prevent attributing their difference entirely to Board or scheduler overhead.

The observed quanta contain about 4096 instructions each. Source review confirms
that this is the existing Turbo branch: it has no pacing throttle and publishes
display outside the Core quantum. Thus removing a DIR-specific delay, changing
the help/UI or merely increasing the quantum is not supported as the cure.

## Observer qualification and limits

A separate 100,000-pair GetThreadTimes/QPC loop records the clock-call cost in
JSON: 0.0484 s x64 and 0.0652 s x86. Applying twice that per-pair cost to
the actual total quantum counts gives roughly 0.012 s and 0.016 s. This estimates
instrumentation magnitude; do not subtract it as exact corrected production
time. There are about twelve thousand quanta per guest run, not millions of
timer calls. Thread CPU excludes work outside these Core calls.

An attempted internal linker-wrapper sample around CPU refresh and elapsed-time
publication produced zero intercepted calls under LTO on both widths, including
the synthetic Core-run wrapper. These counters are invalid for attribution,
not proof those functions cost zero. Their logs are retained as a rejected
measurement. Do not disable release optimization and call that result the
release component split. Exact CPU-versus-scheduler percentages remain unmeasured.

The first CPU-only scratch link omitted its required FPU archive and failed;
the corrected link includes the existing archive. No product build failed or
source workaround was introduced. The reused traffic probe also emits a const
owner-pointer diagnostic; no production warning suppression was added. Future
replay should correct that scratch declaration before strict compilation.

## Architecture reconciliation

| Ledger | Final disposition after implementation/measurement |
| --- | --- |
| A1 | Existing timing-prefix boundary reused; evaluator ordering and dynamic formulas retained. |
| A2/A3 | Restart checkpoint and pre-interrupt completed observation retained; S1 negative tests reject unsafe live reconstruction. |
| A4 | Plain-page proof reused by writes; common write tail still performs snoop/parity/observers; dynamic routes are not cached. |
| A5/A6 | Existing sparse port buckets and event heap retained; no measured reason to add a second index or allocator. |
| A7 | Unconsumed provider conversion omitted; pre-arbitration refresh sample reused, post-DMA query retained. |
| A8 | Before/after/deadline phases retained because callbacks can mutate subsequent inputs; no blanket deadline cache. |
| A9 | Local KBC observations/BAT work and RTC arithmetic reduced; response order, periodic flags and wide fallback retained. |
| A10 | Existing bounded runner, control rendezvous, pacing and generation-based publication retained. |
| A11 | Transaction relocation remains rejected: synchronous BEGIN would observe stale state. |

Actual S2/S3 diff review confirms one production path, no new persistent cache,
state, public API, thread or timing downgrade. The six functional production
files total +100/-103, net -3; the version declaration and manifests are separate.
Correctness and reduced operation counts support retaining these changes. The
remaining latency cannot be declared solved by that small net reduction.

## Delivery and next decision

All sixteen published EXE hashes and PE widths match S3's final inventory.
Production/test/assets are unchanged. Reuse the accepted 717 unit and 48
integration passes on each width; no redundant full rebuild/test run is claimed.
External master card/disk hashes are unchanged; both temporary protected copies
were removed after the two child processes exited. Small replay sources/logs
remain within the active packet budget for review and cleanup at acceptance.
The retained S4 scratch inventory is 56 files / 5,807,618 bytes, below 2 GiB.
NXVM documentation governance, repository LF (1/1, 6.56 s), and actual diff
whitespace checks pass. The coordinator reviewed the six evidence/governance
files separately from the executor's measurement work, including the failed
budgets, invalid attribution experiment and original S4 exit requirements.

No new manual desktop, RDP, ROM Windows, or controlled old-versus-new production
speed comparison occurred. Historical T593 numbers remain historical. A genuine
next optimization must reduce the generic retired-work cost and preserve event,
fault and memory ordering; it cannot be justified by a DOS-only special case.
S4 presents the measured shortfall for owner acceptance. T closure or additional
implementation requires an honest disposition of the unchanged one-second
budget, not a declaration that all performance goals passed.

## P2: Validate the attribution boundary before optimizing from it

Continued research from 7a4379ace leaves production and artifacts unchanged.
The zero-count LTO experiment is superseded only as a call-count method, not
as a release timing measurement. Compile the scratch caller, observer and the
unchanged Machine translation unit with O3 without LTO; link the remaining
cached release archives. This preserves the linker boundaries being observed.
The reused scratch traffic declaration's const owner-pointer warning is fixed.

On both widths, each register/RAM/ROM workload still completes one million
instructions, result 53,392 and its original tick total. Each has exactly one
million CPU refresh calls and one million elapsed-time publications. Count-only
and one-in-257 sampled variants agree. A separate depth counter finds zero
publications nested inside CPU refresh in all six workload/width pairs. This
rules out duplicate retirement/publication in these neutral cases; it does not
prove the same for external waits or a real board's split scheduler advances.

The short-interval timing estimates are rejected as percentages. For example,
x64 register sampling estimates 0.3770 s CPU plus 0.0623 s publication against
0.3791 s total. The nesting check rules out overlap as the explanation in that
case. QPC-call perturbation, sampling extrapolation and the changed compilation
boundary prevent interpreting those figures as exclusive production costs.
No optimization, rollback or performance claim is selected from them.

The useful next measurement is operation counts inside the actual board-equipped
path: publication calls versus scheduler iterations and the reason each advance
is split. Keep those distinct from elapsed-time attribution. If exact release
function shares are needed, use qualified non-intrusive sampling rather than
scaling nanosecond-sized intervals around every candidate boundary. In
particular, do not assume the 1:1 neutral-case result means the live Board path
has no repeated work.

Source review also rejects a naive opcode guard around the string/port timing
evaluator: its non-string path clears `source_repeat_active`. Merely skipping
the call would leave state with a different lifetime. This is a reason to
preserve ownership while researching dispatch costs, not proof that all timing
selection is optimal. A new production optimization still requires a concrete
equivalence argument and the normal receiving qualification.

## P3: Count the real Board scheduler work

From 678aa0bf9, replace only the scheduler translation unit in the disposable
guest probe with an O3/non-LTO copy containing worker-owned counters. The rest
uses cached release archives. Count publication, scheduler entry/iterations,
deadline queries, split reasons and before/after callbacks; do not put timers
around these short functions. Both host widths complete the original actual
guest boot, VER, DIR, ten input checks and pause. Temporary card/disk copies are
removed after the child exits. No production or published artifact is replaced.

| Aggregate whole guest probe | x64 | x86 |
| --- | ---: | ---: |
| Retired instructions / time publications / scheduler entries | 49,436,810 | 49,121,418 |
| Scheduler iterations | 52,359,113 | 52,023,919 |
| Deadline queries inside scheduler | 51,703,957 | 51,372,704 |
| Earlier-deadline splits | 2,922,303 | 2,902,501 |
| L1 or blocked one-tick fallback | 0 | 0 |
| One-tick intervals, all causes | 1,308,665 | 1,301,088 |
| Guest ticks advanced | 270,199,617 | 268,334,030 |
| Before callbacks and after callbacks, each | 52,359,113 | 52,023,919 |

Every publication enters the scheduler once. Iterations equal publications
plus earlier-deadline splits exactly. The aggregate retired count equals the
publication count on each width. Phase-specific retired/publication counts
differ slightly because the control thread changes phase within a Core quantum;
their aggregate is the relevant invariant. JSON retains the separate phases.

This rejects the proposed explanation that these runs degenerate into one
iteration for every guest tick: scheduler amplification is about 1.059 on both
widths, not 5.5. It also rejects an active L1 compatibility fallback as their
cause. It does not establish an exclusive percentage of runtime: this local
object changes compilation and adds counters, so its elapsed times must not
replace P1's release-path measurements.

The real repeated workload is still substantial: about one full deadline scan
and two Board phase callbacks per instruction. Only about 5.65% of deadline
queries shorten that iteration. The remaining queries are not automatically
redundant; CPU I/O, input, DMA, IRQ callbacks and profile hooks may change the
next event. A cached answer without complete invalidation would be incorrect.
The measured frequency motivates research into reducing ordinary per-instruction
device work, rather than deleting the relatively few genuine event splits.

Source review confirms that Board-before advances PIT, optional profile logic,
PIC and media readiness; Board-after advances RTC, keyboard, PIC and video.
Clock ratios already have identity and below-one-tick arithmetic shortcuts.
The earlier eligibility-copy optimization is also already present: deterministic
machines without an observer omit that Machine observation reconstruction.
Neither an already-implemented shortcut nor disabling tracing/timing can be
reported as a new fix. Existing S1 rejection cases remain binding.

A further optimization needs a bounded design for the common device-work owner,
with all mutating entry points and event ordering accounted for. These counts
alone authorize no blanket clock batching, new deadline cache or downgrade.
They narrow the next research question; they do not close the performance goal.

## P4: Local arithmetic candidate and device-order exclusions

Read the current clock/PIC/PIT paths rather than treating every frequent call
as redundant. The forward clock conversion already shortcuts identity ratios;
the inverse `x86_core_machine_clock_domain_source_ticks_until()` does not.
For a valid identity domain with numerator = denominator = d and phase p < d,
ceil((k*d-p)/d) is exactly k. A candidate can return k after the existing
argument/overflow checks. Keeping those checks matters: existing tests require
overflow rejection even when the mathematical identity would yield a result.
Malformed phases keep the original path, so this does not silently widen the
public contract. No cache, persistent state or new interface is needed.

The scratch probe compiles the actual current function alongside a candidate
with only that four-line branch. On each host width, 1,000,000 deterministic
cases agree on status and output, including zero ticks, identity/nonidentity
ratios, valid/invalid phases and 32/64-bit/overflow boundaries. Seed is 12345;
the xorshift sequence and exact candidate are retained temporarily in
`build/t594-s4/clock-equivalence.py`. Both runs print
`CLOCK-EQUIVALENCE:OK cases=1000000`. This is differential arithmetic evidence,
not an end-to-end speedup or exhaustive proof over all 64-bit inputs; the
identity above supplies the mathematical justification for valid domains.

OB300's KBC clock uses the default identity ratio; PIT/RTC use explicit
nonidentity ratios. Therefore this candidate cannot be advertised as removing
all deadline division or explaining the observed execution deficit. It remains
a prospective X86 Core change: approximately +4/-0 production lines and a few
additional rows in the existing rational-clock cases, not a new test framework.
S4 does not change production or declare this candidate delivered.

Other reviewed paths must retain their semantics:

- PIC refresh is not safely removable just because IRQ mutations also refresh.
  Board-after advances delayed unmask timers; the subsequent Board-before
  refresh selects the newly eligible slave request and updates the master
  cascade. Moving that observation changes the existing phase ordering.
- An unchanged-level shortcut in `x86_pic_set_inputs()` is not established:
  level-triggered requests and cascade masks depend on controller state too.
  An input-level-only cache would omit those dependencies.
- PIC advance already avoids its eight countdown updates when all are zero;
  PIT already has a bounded quiet-advance path; clock advance already handles
  identity and sub-tick cases. These cannot be counted as new optimizations.

The remaining large design question is still reducing per-instruction device
work without stale deadlines or changed IRQ delivery. This bounded review does
not prove that the current architecture is optimal, nor justify batching away
observable boundaries. No actual release, desktop or RDP test was rerun here.

## P5: External native instruction-pointer sampling

Use the unchanged cached x64 libraries and P1 guest runner/quantum observer,
with no per-instruction instrumentation or changed production object. A separate
hidden native sampler selects the thread with greatest accumulated CPU time
after two seconds. It samples its control context using suspend/context/resume
and sleeps 10 ms between samples. Map ASLR-adjusted executable addresses to the
nearest `nm` text symbol. Inline callees remain attributed to their containing
compiled symbol; external-module samples are explicitly unclassified.

An initial run collected 3,738 samples but treated a final SuspendThread failure
as an unconditional error. Do not count that tool run as passed. The corrected
sampler checks thread termination, reusing the identical probe EXE for one
confirmation run. It observes error 5 with GetExitCodeThread succeeding and
exit code zero: the worker has terminated, not remained suspended. Target and
sampler both exit zero. This addresses the instrumentation race, not production.

The confirmed run collects 3,827 samples; cumulative suspend/context/resume
intervals total 0.488756 s. Guest boot, VER, DIR, ten keys and pause complete;
temporary protected inputs are removed after both processes exit. The JSON
records the sampler source, EXE/log hashes, all symbol counts and target log.

| Compiled symbol / grouped clones | Samples | Share of samples |
| --- | ---: | ---: |
| memory_read_routed, both constprop clones | 494 | 12.91% |
| _execution_refresh | 234 | 6.11% |
| ExecInit | 144 | 3.76% |
| cpu_bus_read_memory | 127 | 3.32% |
| machine_run | 118 | 3.08% |
| kbc_keyboard_inputs | 116 | 3.03% |
| machine_advance_scheduler | 116 | 3.03% |
| Outside executable | 111 | 2.90% |

These are instruction-pointer sample shares, not exact CPU percentages or
inclusive call-tree costs. The sampler perturbs execution and Windows sleep
granularity need not equal 10 ms. This run's boot 54.774 s and DIR 4.707 s do
not replace P1 release-path timings or constitute an optimization comparison.
Sampling is x64 only; it cannot establish the x86 hotspot distribution.

The result changes the next research priority: examine ordinary memory-read
routing and CPU initialization alongside scheduler work, rather than assuming
the Board alone explains the deficit. Source review shows routed reads may
scan raw providers, selected aliases and decoded providers; existing two-entry
page geometry caching only bypasses this for proven plain RAM. Dynamic provider
acceptance must still be queried, and byte/whole-span routing may differ.
Do not cache provider results or widen accesses merely because routing is hot.
First distinguish plain-page hits, misses, provider scans and split accesses;
any route-index design must preserve priority, decode, failure and mutation
semantics. This is a concrete next measurement boundary, not a delivered fix.

## P6: Count memory-route work and bound a candidate

Compile a disposable copy of current memory.c with aggregate counters, O3 and
no LTO; retain the other cached libraries and the same actual-guest probe.
The x64 run completes boot/VER/DIR/input/pause and exits zero. This changed
object is for counts, not release timings. Protected copies are removed after
exit; source hashes and the instrumentation script are in the results JSON.

| Whole probe, 49,272,970 retired instructions | Count |
| --- | ---: |
| Routed-read entries, including inspection | 189,066,366 |
| Instruction fetch entries | 115,626,603 |
| Plain-RAM shortcut accepted | 65,126,624 |
| Route resolution, all consumers | 211,159,494 |
| Raw-provider candidates examined | 1,900,435,446 |
| Raw-provider query callbacks | 0 |
| Decoded-provider candidates examined | 1,181,318,571 |
| Decoded-provider query callbacks | 332,716,063 |
| Partial-route candidate checks | 792,954,626 |
| Actual split reads / parity bytes checked | 0 / 0 |
| Read page-key current / previous hits | 106,586,331 / 78,441,994 |
| Negative decisions among those hits | 73,093,390 / 49,593,212 |
| Read page-key misses | 4,038,041 |

Raw checks equal nine times route calls exactly. Alias checks are zero. Page-key
hits plus misses equal read entries exactly. Merely growing the two-entry cache
does not remove the dominant negative-hit path: a remembered nonplain page
still needs correct device routing. Decoded query count exceeds route calls
because a higher-priority device can decline and a lower one can accept.
Those callbacks are not automatically redundant. No split reads or parity work
was observed, so neither explains this workload's sampled read hotspot.

One bounded candidate is an address lower bound for the raw-provider scan:

1. In the existing `memory_order_devices()` owner, derive the minimum
   physical_start among raw_decode providers; use UINT32_MAX when none exist.
2. Route resolution below this bound skips only the raw loop. At or above it,
   execute the original loop and callbacks unchanged. The no-provider address
   UINT32_MAX conservatively takes the empty/original scan, which is harmless.
3. Keep the selected-alias, decoded-provider, split, failure and fallback paths
   unchanged. This is not a cached provider response or a second route policy.

Proof: every accepting raw candidate already requires physical >= its start.
If physical < minimum start, no candidate can reach query, irrespective of
width, CPU-only flags or device state. Registration and unregister/rollback
already rebuild order. Raw start/size cannot be changed by the public range
setter (it rejects raw_decode), while reset leaves registration intact.
Zero initialization is conservative before the first rebuild; finalization
sets provider_count to zero. Thus no new invalidation graph is needed.

Prospective scope is memory.h and memory.c: one private lib_u32 lower bound,
roughly +8-12/-0-2 source lines, no public API. Extend existing route/registration
tests for the bound, UINT32_MAX, rollback and removal; do not add another test
framework. Exact layout padding and diff remain to be checked. This improves
the below-bound scan from O(provider count) to O(1), with unchanged worst-case
scan. It cannot remove all decoded scans or prove an overall speedup by itself.
The observed zero raw callbacks motivates this candidate; the exact number of
skippable raw checks still needs a candidate/old-path comparison, since not
every geometric rejection necessarily lies below the minimum start.

S4 remains research-only. No production candidate, x86 rerun, release artifact
or new full-suite qualification is represented by these counts.

## P7: Raw-bound differential qualification

Build the proposed lower bound only in disposable source/header copies. The
candidate has memory.c +7/-1 and memory.h +1/-0: net +7 production-equivalent
lines, one private lib_u32 field. Actual t_ram size grows 376 to 384 bytes on
x64 and 248 to 252 on x86 because of alignment. No public API or new callback.
The standalone probe uses its matching private header; do not link this changed
layout into old Machine objects and treat that as production qualification.

Reuse the S1 16,000-configuration/eight-access differential, now emitting query
order/results as well as reads, writes, failures, snoops and data. Add actual
raw registration/removal cases at 0x1000 and UINT32_MAX, before/at/after bounds
and with no raw providers. Both host widths compile with warnings as errors.
Stock and candidate each produce 987,069 identical behavior records. Both retain
121,487 query calls and 373,431 resolutions; raw candidate checks fall from
1,909,345 to 718,903 (about 62.3%). This is an operation-count reduction for the
synthetic matrix, not the actual guest's measured speedup or saved-check count.

Full trace comparison and SHA256 agree on both widths. The legacy harness
produced approximately 18.55 MB per trace, exceeding S4's 2 MiB output budget;
this is an execution deviation, not silently waived. After comparison, archive
the digest/results and remove the four task-owned traces. Future runs must use
stream comparison or compact digest output rather than retaining large logs.
The current-source candidate diff and generator are archived in the JSON.

The candidate has not passed full Machine/batch rollback receiving tests or
actual guest qualification. Public batch rollback already calls the same order
owner, which supports the design argument but does not substitute for running
that path. Production source, manifests and sixteen published EXEs are unchanged.
This closes the standalone equivalence question sufficiently to prioritize the
candidate; implementation/receiving scope still requires the task's normal gates.

Documentation governance passes. The LF gate first times out while the Git cmd
launcher is stalled, including unrelated `git --version` invocations. The same
installation's mingw64/bin/git works. After stopping only this run's identified
stalled checks and prepending that directory for the check process, the unchanged
LF test passes in 7.17 s; diff whitespace check passes. No system setting,
repository configuration or test timeout is changed to obtain this result.

## P8: Complete Machine candidate receiving

Rebuild all sixteen Machine translation units for stock and candidate on each
host width with matching private headers. Use paired O3/LTO Machine archives
without PGO and reuse the cached CPU/FPU archives. Do not compare these times
against the earlier fully PGO release. Six existing memory reconfiguration,
registration, RAM/port, immutable ROM, ROM transaction and inspection tests pass
for both variants and both widths: 24 distinct successful runs.

Extend the disposable copy of the existing registration atomicity fixture to
run its five modes with raw overlays as well as replacement routes. Check the
lower bound after partial-registration rollback, successful registration and
removal. Both widths pass CORE-MEMORY-DEVICE:OK. This exercises the real public
batch installation path; it is not only a direct private-array test.

Five fixed one-million-instruction workloads retain identical retirement,
guest ticks and answer 53392 for both variants on each width. Wall seconds:

| Workload | x64 stock | x64 candidate | x86 stock | x86 candidate |
| --- | --- | --- | --- | --- |
| Register | 0.299056 | 0.296522 | 0.412763 | 0.401056 |
| Control RAM | 0.336708 | 0.327927 | 0.420911 | 0.423998 |
| ModRM | 0.349918 | 0.340609 | 0.486956 | 0.430155 |
| Indexed | 0.355342 | 0.326078 | 0.510324 | 0.459977 |
| ROM route | 0.589980 | 0.557350 | 0.744076 | 0.732878 |

These are one short pass, with coarse thread-CPU timing and changed private
layout/code generation. Non-ROM workloads have no providers; their differences
cannot measure the removed raw scan. The x86 control difference of about 3 ms
is not established regression, just as the larger favorable differences do not
establish causal benefit. No repeated timing suite is justified by this alone.
The complexity proof and equivalence evidence support selecting the candidate,
not a claim that overall emulator speed has been repaired.

A scratch traffic fixture initially failed strict compilation because its owner
identity discarded const; use a separate mutable identity byte. No production
warning suppression was added. Stock x64 objects already completed at that
point were reused. LTO reports serial LTRANS jobs during links; this affects
build duration and is not evidence about guest execution cost.

Production-equivalent scope remains two files +8/-1, net +7, one private lower
bound. Full Machine layout and public rollback receiving are now qualified.
Actual guest candidate throughput, release/full-suite qualification and native
Window/RDP behavior have not been rerun. Production, manifests and all sixteen
release artifacts remain unchanged. The next implementation batch should
combine this bounded change with the already-proved identity-clock shortcut,
then perform actual guest receiving after the batch, rather than repeatedly
booting DOS for each isolated arithmetic change.

## P9: Actual guest raw-bound work reduction

Use the P6 counters on the candidate memory source, the P8 matching-layout
Machine archive and cached outer archives. An include/type search confirms
X86 NXVM and OB300 do not directly reference private t_ram/t_ram_connect.
The existing hidden x64 interactive driver completes DOS startup, VER, DIR,
ten key echoes and pause; exit zero. Temporary card and disk are removed after
worker exit. A first hidden launcher exited before creating runner/media or
results; after verifying it absent, the managed background run completed.

Across 213,630,405 resolutions, raw checks and raw query calls are both zero.
The original scan would examine all nine registered providers per resolution:
1,922,673,645 candidate checks for this measured run. This is a counterfactual
operation count from the unchanged nine-provider configuration, not an elapsed
time estimate. P6's separate run had 211,159,494 resolutions and 1,900,435,446
checks; host-paced input means total work is not byte-for-byte identical.

The candidate still performs 1,198,289,186 decoded checks and 337,072,891 decoded
queries, plus 799,836,756 partial-route checks. These remain real work, not proof
that their dynamic decisions can be deleted. The lower-bound optimization fixes
one generic hot path; it does not resolve all execution overhead.

Recorded candidate observations are DOS prompt 53.144 s, VER 53.529 s, DIR
4.968 s, key echo at most 48 ms and pause 16 ms. DIR still exceeds its 1 s
budget. Counters and non-PGO Machine objects differ from release configuration;
these times are not release qualification or a causal speedup against P6/P1.
No native Window/RDP run or x86 guest rerun is claimed. P7/P8 retain both-width
semantic coverage. Production, permanent tests and sixteen releases unchanged.

Coordinator conclusion: the actual workload now substantiates the raw-bound
selection, in addition to its algebraic guard and differential proof. Batch it
with the identity-clock shortcut for a separately admitted implementation;
require normal shared-code publication gates after source changes. Do not use
this research result to close the overall performance goal.

## P10: Reuse existing order for partial-span checks

All production writes to partial_claim are false on append or true only for
REPLACEMENT_PARTIAL in memory_interface.c. Therefore a possible partial splitter
is necessarily a replacement provider. The existing decoded_provider_order
already lists replacement providers first, retaining registration order within
that tier. Iterate that order and stop at the first non-replacement or the
selected provider. Keep the existing higher-provider predicate and all overlap,
CPU-access, zero-size and overflow checks. Raw selection still returns early.

Proof: for a replacement selection, only preceding same-tier partial providers
can outrank it. For an ordinary/fallback selection, all possible partial splitters
are in the replacement prefix. No callback occurs inside this helper; querying
all byte routes still follows the original path when splitting is possible.
Range changes retain live overlap checks. Registration, removal and rollback
already maintain the order. Setting partial_claim after registration does not
change replacement tier, so it does not need another order rebuild.

The scratch production-equivalent diff is memory.c +2/-1, net +1, without a
new field, helper or interface. Cost becomes O(replacement-prefix length + 1)
instead of O(all providers), with unchanged worst case. The final stop entry
still costs an index load and branch; do not claim it is zero-cost.

Both widths match SHA256 across 987,029 behavioral records, including query
order. Full partial predicates decrease 18,999 to 3,941 in this synthetic matrix;
the counter excludes the terminating sorted entry. Query/resolution counts
remain unchanged. Stream hashing avoids retaining the oversized legacy traces.
The existing public registration smoke also passes both widths, including its
partial word read/write and error contract. No permanent test was added.
An initial scratch link accidentally used the differential translation unit's
main; separate candidate-production.c corrected the harness, not production.

Decoded route queries are different: they return live device disposition and
error precedence. A cached winning provider would need device invalidation that
does not currently exist, so do not extend this optimization into that cache.
No actual guest or performance rerun is warranted for this isolated two-line
candidate. Combine it with the proved raw bound and identity-clock arithmetic
in the next implementation scope, then perform actual guest and release gates
once for the batch. Total production-equivalent candidate scope is three X86
Core files, +14/-2 net +12 before explanatory comments; one private raw-bound
field, no public API. S4 remains research-only.

## P11: Combined candidate boundary

Combine the raw bound, existing partial order and identity-clock shortcut in
scratch only. Replace the two objects in copies of P8 matching-layout Machine
archives; reuse cached CPU/FPU. Both widths pass existing memory registration,
rational-clock and scheduler tests (six runs). No new production helper or test
framework is used. Individual differential evidence remains P4/P7/P10.

The source batch is ready for implementation admission. The active packet still
excludes production changes, so an owner scope confirmation was requested rather
than silently turning research into Shared implementation. Existing tests cover
partial failure and clock overflow; extend them only for missing raw-bound and
nonzero identity-phase cases. After admission, update manifests, perform cached
full dual-width receiving and publish all sixteen artifacts. This focused result
does not establish release performance or satisfy the inherited DIR budget.

## P12: Production implementation and receiving

The owner challenged the redundant approval request and resumed the goal.
Standing authorization covers necessary generic optimization and intra-T scope
planning. The coordinator corrected S4's self-imposed research-only restriction;
this is not a new public contract or an authorization to change unrelated code.

Implement the three previously qualified mechanisms at X86 Core Machine:
production +17/-2 including three explanatory comments. Reuse two existing test
files (+25/-7), covering a real raw provider at UINT32_MAX, raw registration and
rollback/removal alongside the existing replacement cases, and nonzero identity
clock phase. Both corpus manifests are refreshed. No Lib/Emulator/App source,
public API, timing precision or device-query result cache changes.

Execution notes to retain in final review: optional CTest JSON inventory stalled
before a build or test ran; only the identified discovery process was stopped,
and the generated registration supplied the three exact focused targets. The
first strict build rejected stale PGO coverage as intended. Existing trainer
regenerated both widths' counters in the same stable Ninja trees, preserving
strict profile-use checks. A new address-boundary test initially registered
after freezing and used an address-specific callback; move registration before
freeze and use the existing address-neutral callback. No production workaround
or test-assertion relaxation was used. Focused tests then passed 3/3 per width.

Production dependency and src/test manifest checks pass. Cached sixteen-product
publication and complete unit/integration qualification are in progress; no
full-pass, deployment, speedup or closure claim is made by this interim record.

Coordinator actual-change review: the raw lower bound only excludes accesses
whose starting physical address precedes every registered raw range. Original
full-containment checks, query order and failures remain authoritative. Register,
rollback and removal rebuild the bound through the existing ordering owner; an
empty zero-initialized registry remains safe because its provider count is zero.
The UINT32_MAX sentinel does not suppress a real provider at that address.
Partial splitting reads the existing replacement-first stable order, stops at
the selected provider or the end of the replacement prefix, and retains live
range/CPU-access checks. No dynamic query result is cached. Clock identity is
after the original validation, and requires normalized phase; out-of-contract
phase retains the old formula. Existing overflow rejection is unchanged.

Fresh receiving checkpoint: sixteen product publications completed (529.89 s).
The x64 unit target rebuilt successfully (1249.122 s), followed by 717/717
unit tests passing (324.497 s including launch). X64 integration and full x86
receiving remain pending; these partial results do not qualify the whole batch.

X64 integration also passed 48/48 (248.90 s CTest time; 341.867 s including
its dependent build). The pipeline now builds x86 unit receivers. The default
NXVM integration target uses the existing POST_BUILD deployment; final receipt
reconciliation compares its asset hash to the actually tested target rather
than treating the earlier explicit-publication hash as immutable.

X86 full unit build also completed successfully (1386.387 s); its 717-test
execution has started. These build durations are qualification/link costs,
not guest throughput measurements. No additional production edits were made
while either full build ran.

Full qualification passed: 717 unit and 48 integration tests on each width;
all sixteen deployed PE identities and asset hashes were checked. Real guest
DOS prompt: x64 51.276 s, x86 59.793 s; DIR 4.689 s and 5.718 s respectively,
so the 1 s DIR target remains unmet. Fixed-work outcomes and ticks agree with
baseline. X64 wall times were initially slower, requiring investigation.

An alternating old/new/new/old x64 probe using the preserved binaries and the
same disposable DOS image produced 45.170/40.505/44.224/45.990 s to prompt.
The original single 51.276 s is not a reproducible proof of regression; the
recheck shows significant host variability. These binaries have different PGO
profiles, so this does not isolate the three changes or prove their individual
speedup. No latency goal was relaxed. Results and hashes are recorded in
[t594-s4-implementation-results.json](t594-s4-implementation-results.json).
Native window and RDP performance were not revalidated in this batch.
