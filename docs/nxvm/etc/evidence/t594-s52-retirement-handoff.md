# T594 S52 - Core retirement handoff research

Baseline: clean pushed 14b2d755b. Research complete; select the local timing
reuse candidate for S53 implementation/qualification. No permanent source,
test, manifest or artifact change is made in this research packet.
[Receipts, exact prototype and scripts](t594-s52-retirement-handoff.json).

## Finite boundary review

The proposed local reuse does not remove or move a loop/control/publication
edge. It moves the existing `timing_result` temporary outside the loop and
initializes it from CPU only when entering a run with pending retirement.
Every actual CPU refresh still replaces it through the same public copied
result. Pending retirement reads its event subtotal instead of copying the
same CPU result again. Scratch candidate is +6/-2 lines in `machine.c`, with
no persistent state, interface, owner or additional execution path.

| Boundary | Required behavior and disposition |
| --- | --- |
| Fresh run, no pending work | No initial CPU capture is needed; refresh supplies the result before retirement. Zero initialization makes the local's defined value explicit to the compiler. |
| Resumed partial retirement | Capture the existing completed round once on entry, then continue the existing pending owner and remaining budget. |
| Successful instruction | Refresh completes timing and entry dispatch before returning. Capture remains at the original location. |
| Event-only round | `wait_retires` is false; pending service uses its owned remaining completion ticks, not the cached retirement event field. |
| Retirement plus event | Preserve the instruction/event split, retirement observation order, and subsequent event-only service. |
| Tick budget split | Remaining completion ticks are decremented by the same CPU-execution publication. A new run recaptures the same completed CPU result. |
| Instruction budget | Pending retirement continues despite instruction-count limit exactly as before; unchanged outer predicate. |
| READY or external wait | Same one-tick service and overflow checks; no refresh/decode while pending. Bus service does not modify completed timing. |
| Refresh or DMA hold | Same boundary order and arbitration/time publication; no skipped attachment query. |
| Stop | Keep atomic/CPU request consumption and cold reset before pending service. Local copy dies when the call returns. |
| Processor reset | Same reset branch discards pending work and returns. No reused pre-reset snapshot reaches another instruction. |
| Debug pause | Same request checks before pending service and after retirement. A later run recaptures; register mutation rejects incomplete pending retirement. |
| Fault/shutdown | Same lifecycle fault return, event-only settlement and board-controlled reset. No new fault suppression or synthetic retirement. |
| HLT/WAIT/system state | Same early returns and CPU wait progression; no execution while hardware denies it. |
| Observer/physical qualification | Their existing independent capture remains. Reuse does not replace their validation or callback-owned observations. |

## Writer and callback proof

The public timing result contract says it is cleared per CPU round, with event
entry contributing a separate subtotal. The writers are CPU context setup,
`_execution_refresh`, timing selection and `_e_timing_charge`. The latter's
callers are instruction/entry/system-boundary processing inside refresh.
Core has one refresh call and captures its result immediately afterward.

Reviewed outside-refresh service: `execution_advance_wait` only updates wait
polling/HALT; `execution_advance_bus` changes bus/cache service bookkeeping;
prefetch reservation and grant update prefetch/access state. None writes the
completed timing result. Public Machine reset rejects RUNNING, and debug
register mutation rejects RUNNING and incomplete retirement. Stop/processor
reset control branches return rather than reusing the local afterward.
Attachments receive their declared Machine operations, not CPU private state.
Illegitimate concurrent mutation or a test manually writing private storage is
not a new cache invalidation contract.

## Retained loop edge

Do not skip the post-execution loop re-entry. CPU execution can itself produce
reset/debug/stop requests; I/O/MMIO callbacks and host stop can change control
inputs, and READY/refresh remain observable before retirement time. Folding
execution and retirement without that service boundary changes the existing
ordering. This S does not introduce a new fast-path predicate or mirror to
guess that those checks are unnecessary.

## Fixed-work and boundary results

Use existing prefetch-locality, external-time-trace, retirement-observation,
stopped-lifecycle, debug, scheduler and executor-run fixtures in both widths.
They retain their assertions and compile-time trace mode. Additional system
power and V30 time/execute fixtures cover delayed non-Intel and shutdown work.
Fixed-work comparison uses the existing nine-case research guest across AMD,
486 reset-cache and enabled-cache mappings, with both profiled source units
recompiled without PGO. Production source and stable profiles remain intact.

The first scratch build exposed an uninitialized-local compiler warning;
explicit initialization fixes the prototype, not a production regression.
An exploratory command selector then chose Emulator's same-basename file
flags, causing a trace-symbol link failure. It is corrected to the exact Core
source path; failed receipts remain evidence, not passing tests. No production
build graph, warning policy or linked product was changed to bypass either.

All ten selected fixtures pass for baseline and candidate in both widths
(40 executions). The nine workload cases preserve exact final register output,
1,549,105 instructions per case and each profile/mapping's original tick total.
One sequential uninstrumented no-PGO screen measures:

| Width | Baseline | Candidate |
| --- | --- | --- |
| x64 | 6.818s | 6.780s |
| x86 | 9.293s | 8.638s |

These single observations are not statistical confidence intervals. A separate
instrumented build counts Core timing captures: both widths change from
23,236,575 to 13,941,945 for identical work. Instrumented throughput is not
used as the uninstrumented comparison. The total execution remains O(N+W)
for instructions and wait service. Timing captures alone change from N+W+Q
to N+R+Q, where R counts resumed runs with pending retirement and Q denotes
the retained observation/qualification reads. This does not claim that 40%
of total execution work disappears.

With LTO the standalone workload inlines `machine_run` and timing capture;
an attempted named-function disassembly therefore has no function body. The
capture count is a source-level operation count, not proof of that many native
calls or 40-byte memory copies. Do not infer physical traffic from the C ABI.
Actual no-PGO PC110 receiving is recorded separately before candidate selection.

## Actual startup and selection

One sequential actual x64 PC110 pair, with both profiled source units compiled
without PGO and the same current product inputs, reaches the real 640x475 pen
prompt CRC 68a22286:

| Build | Wall to prompt | Process CPU |
| --- | --- | --- |
| Baseline | 78.659s | 77.891s |
| Local timing reuse | 78.256s | 77.656s |

Both pass pause/resume/normal exit and original input identity. No synthetic
pen input, firmware bypass, guest clock change or presentation shortcut is
used. Native private desktop is not manual RDP or completed pen calibration.
The small difference does not establish a stable whole-boot gain. Actual x86
candidate boot was not run in research; both-width fixed work and fixtures
are separate evidence. Publication/full qualification belongs to S53.

Select this bounded source simplification because it eliminates redundant
same-round observations, preserves the finite control/time contract, has no
observed material regression and introduces no persistent state. Do not claim
it solves the remaining startup latency. Reject skipping the post-execution
control edge; its live semantics remain necessary.

## Exact implementation receiver and review

S53 applies the archived +6/-2 `src/x86-core/machine/machine.c` patch and updates
its manifest. No new permanent fixture is needed: the ten existing tests
exercise the changed lifetime, partial budgets and retained control/event
paths. No Lib/Emulator, CPU public API, product configuration or guest input
change. Preserve all independent observation/physical qualification captures.
The explicit local initialization covers the compiler's conservative alias
analysis without weakening warnings. The one temporary already existed;
its scope is extended to its actual round lifetime, not promoted to a Machine
field. Positive net four lines pay for resumed-run initialization.

Before S53 delivery: cached dual-width full unit/integration qualification,
all sixteen product builds/publications and identity checks, original owner
input hashes, actual published PC110 dual-width receiving, actual diff review,
scoped immediate pushes and clean coordinator closure. These checks have not
been run or claimed in S52. Do not repeat unrelated performance trials to
select a preferred runtime sample.

S52 permanent production/test diff is zero; all 1,513 tracked source/test/asset
hashes remain at the baseline. Archive only research source, selected build
commands, logs, receipts, prototype diff and hashes; no copied EXE/ROM/media.
Owned processes must be terminal before preview-first
[cleanup](t594-s52-cleanup.json). Persistent Ninja/ccache/profile storage stays
untouched. Documentation/LF/diff gates and coordinator actual-change review
precede research acceptance; T594 remains open.
