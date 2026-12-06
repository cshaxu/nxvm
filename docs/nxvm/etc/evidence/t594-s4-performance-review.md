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
