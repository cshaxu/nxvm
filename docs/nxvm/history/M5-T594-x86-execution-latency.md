# M5 T594: Shared x86 execution architecture and latency

Owner admission: 2026-12-04, former queue candidate 5, after T593 stage closure.
Baseline: f08d8a031, with published production through 50860418a.

[Proposal](../proposals/m5-x86-execution-latency.md) defines scope and planned
receivers; [Current](../states/CURRENT.md) owns active status.

## S1 research

The [architecture ledger](../etc/evidence/t594-s1-execution-architecture.md)
records static findings, rejected shortcuts and estimated implementation scopes.
No production, test, manifest, INI or EXE changes belong to this research batch.
Historical performance numbers are explicitly not a new measurement.

The executor inspected the current execution, timing, memory/port, timeline,
board-deadline and adapter paths and reconciled the held T593 candidates.
Coordinator actual-change review confirmed the six documentation paths,
unchanged remaining queue order, next task allocation and no runtime changes.
NXVM documentation governance and `git diff --check` passed on 2026-12-04.
The research delivery leaves S1 open for owner review; it does not admit the
speculative public contracts described as constraints in the ledger.

## S1 P2 research correction

The owner rejected P1's depth and explicitly prohibited S1 closure. The corrected
brief requires decisions, proof and implementation design within S1 rather than
assigning open research to later S tasks. Production remains at 50860418a;
P1's governance commit is 6765715991b56b6f64cb27beaa03dd8743904b56.

The executor traced lifetimes/mutators and used existing cached build trees for
36 selected tests on each width plus isolated candidate and negative experiments.
The [detailed report](../etc/evidence/t594-s1-research-design.md) records exact
semantics, counts and known limits; [JSON](../etc/evidence/t594-s1-research-results.json)
archives source/log hashes and results without machine-local paths.

Six local designs are selected. Completed observation and post-DMA refresh
mutants fail existing/extended fixtures as intended. The initial plain-write
candidate's invalid-boolean bypass is corrected. The prior transaction candidate
passes its old checks but fails a new synchronous BEGIN-state observation on
both widths and is rejected. No rejected alternative is assigned to a later S
as unfinished design. The implementation sequence is narrowed to Core S2,
chip-local S3 and final reconciliation S4.

S1 remains open for owner acceptance. No tracked src/test, manifest, INI or EXE
change, desktop/RDP run, real firmware boot or whole-repository qualification
belongs to this corrective research. Its documents do not claim that the
selected changes alone meet the inherited usability budget.

Coordinator review of the corrected evidence checked the positive and negative
results, exact source scope and unchanged release inputs. Documentation
governance and whitespace checks passed. Generated large scratch outputs are
cleaned after all owned workers exit; small replay material remains while S1 is
open. P2 is a research correction, not S1 closure or implementation admission.

## S1 P3 acceptance and S2 admission

On 2026-12-04 the owner approved execution of the completed research. A final
combined Core substitution passed nine existing fixtures per width (18/18),
without source, test or artifact changes. The sanitized S1 record now includes
that result. Coordinator reviewed P2's actual seven-document diff, all A1-A11
dispositions and the combined evidence; S1 is closed as research, not product
performance qualification. No unresolved design is transferred to implementation.

S2 is admitted for the four Core designs A1/A4/A7, with the active packet owning
the exact scope and receiving gates. S3 chip work and S4 final latency review
remain planned. S1 replay sources are retained only as S2 implementation inputs;
S2 owns their final cleanup. All research subprocesses have exited.

## S2 implementation delivery

The executor implemented A1/A4/A7 at their existing Core owners: reuse the
timing prefix boundary and existing pure-page proof, skip unconsumed provider
conversion, and share the pre-arbitration refresh query. The common write tail,
post-DMA query and instruction/transaction lifetimes remain. Core production
is +31/-27; four existing tests are +86/-6. No new target, public API or
persistent state is added. X86 NXVM changes only its shared PC version to 0594.

The [review](../etc/evidence/t594-s2-core-reductions.md) and
[verification](../etc/evidence/t594-s2-verification.json) record 28 focused,
717 unit and 48 integration passes on each width, refreshed PGO inputs and
all sixteen receiving Release products. Six PC pairs use 0594; receiving
MyNES 0044 and MyRaidenII 0007 keep their versions. Non-EXE asset hashes are
unchanged. Integration's normal post-build refresh of the default NXVM pair
was reconciled against the actual tested binaries before final publication
hashes were recorded.

One session then performed coordinator actual-change review against the
accepted design, retained paths, complete gate results and target boundaries.
Delivery uses separate Shared, MyNES, MyRaidenII and NXVM P commits. This is
S2 delivery awaiting owner acceptance, not S/T closure or a measured claim
that the inherited guest-latency target is now met.

P1 Shared 9e4b3ba9f, P2 MyNES dea07daf7 and P3 MyRaidenII f64eb9482 were
individually pushed before NXVM P4's final PC/evidence delivery. The sixteen
final artifact hashes map to P1 production. Cleanup removed 44 generated
research binaries/objects after process-exit verification; small review inputs
remain under S2 until owner acceptance.

## S2 P5 acceptance and S3 admission

The owner accepted S2 on 2026-12-04 and requested continuation. Coordinator
review reconciled the actual four implementation commits, unchanged user
inputs, all sixteen final hashes, both widths' 717 unit/48 integration results
and the admitted A1/A4/A7 scope. S2 closes without claiming T-level latency
success. P5 is governance only; accepted binaries are not rebuilt for closure.

S3 is admitted for the two already-designed A9 chip reductions. It retains
response/BAT ordering, callback mutation boundaries and the RTC wide-arithmetic
fallback. No new Shared contract or App source change is required. Small S1
chip replay inputs transfer to S3; S2 raw logs may now be removed after process
verification because the indexed hashes/results are committed. S4 remains
planned and T594 remains open.

## S3 chip implementation and receiving delivery

S3 implements the fixed A9 design: phase-local 8042 observations and RTC
cause/enable and periodic-deadline arithmetic. Production is +69/-76, net -7;
two existing fixtures are +60/-2, net +58. No public API, persistent state,
new test target or App source changes. Review retained BAT/response priority,
one-byte serial admission, mutation-boundary re-observation, PF without PIE,
IRQ edges and the full-width remainder fallback.

The [review](../etc/evidence/t594-s3-chip-reductions.md) and
[verification](../etc/evidence/t594-s3-verification.json) record sixteen focused,
717 unit and 48 integration passes on each width, sixteen Release products,
unchanged user assets and final PE/version/hash reconciliation. Stable cached
build graphs and existing Core PGO profiles were reused. Source quality and
actual-change review precede target-separated delivery commits.

S3 is delivered for owner acceptance, not closed. S4 remains the receiving
throughput and architecture review; no measured usability or latency-budget
success is inferred from fewer calls or passing correctness tests.

P1 Shared 39c39047e, P2 MyNES 948dae71d and P3 MyRaidenII 03cf0e5d0 were
individually pushed before P4's NXVM artifact/evidence delivery. All sixteen
final artifact hashes were rechecked against the recorded production commit.

## S3 P5 acceptance and S4 admission

The owner accepted S3 on 2026-12-05. Coordinator review reconciled the actual
two chip implementations, existing fixtures, manifests, sixteen final artifact
hashes and 717 unit/48 integration passes per width. S3 closes with a
governance-only commit; no binary refresh is necessary for acceptance.

S4 receives the final performance review. The owner emphasized generic
execution efficiency: DIR is an end-to-end symptom, not an optimization target.
Fixed guest work and host CPU versus wall time precede boot/DIR conclusions.
No DOS-specific production shortcut is admitted; unchanged full qualification
is reused. Missed usability budgets remain explicit.

## S4 P1 throughput and receiving review

Serial current-release probes execute one million guest instructions with
matching results/ticks on both widths. CPU-only fixture, neutral Machine
RAM/ROM paths and actual board-equipped guest runs are reported separately;
different contracts are not subtracted as measured component overhead.

Actual DOS prompt is 40.946 s x64 / 63.016 s x86, DIR is 4.436 / 6.080 s,
maximum key echo 47 / 33 ms and pause 17 / 16 ms. Boot/input/pause pass;
both original one-second DIR budgets fail. Core thread CPU closely tracks
Core wall time, identifying execution cost rather than an external sleep as
the major measured expense. Internal LTO wrapper counters were zero and are
explicitly rejected as cost attribution. No new optimization is fabricated.

The [review](../etc/evidence/t594-s4-performance-review.md) and
[results](../etc/evidence/t594-s4-performance-results.json) reconcile A1-A11,
observer limitations, source diff and unchanged sixteen release hashes/widths.
Prior complete S3 qualification remains applicable; S4 changes no production,
permanent tests or assets. Temporary protected copies were removed after exit.
Executor evidence review and coordinator scope/claims review precede the
governance-only delivery. S4 awaits acceptance; T594 is not closed and does not
claim that the emulator performance goal has been achieved.

## S4 P2 measurement-boundary qualification

The continuing goal prompted a bounded follow-up to P1's zero-call LTO probe.
An isolated non-LTO Machine object restores observable call boundaries while
the other cached archives remain unchanged. Both widths and three neutral
workloads preserve counts, ticks and results; CPU refresh/publication are 1:1.
Separate nesting checks reject overlap, while short-interval sampling estimates
exceed total time and are therefore rejected as production cost percentages.
The [review](../etc/evidence/t594-s4-performance-review.md) and existing JSON
retain this distinction. Board scheduler split counts remain to investigate;
no root-cause fix or complete performance qualification is claimed. No tracked
source, tests, configuration or release artifact changed.

## S4 P3 actual Board scheduler counts

Both host widths complete the real guest probe with an isolated counted
scheduler object. Aggregate retired instructions equal time publications and
scheduler entries. Iterations are about 1.059 times publications; every extra
iteration is accounted for by an earlier deadline. L1/blocked fallback is zero.
About one deadline query and two Board callbacks per instruction remain.
The existing review/JSON retain counts, source hashes and measurement limits.
No release elapsed-time percentage, new optimization or solved-performance
claim is inferred. Temporary protected copies were removed after process exit.
Production/test/assets remain unchanged; S4 and T594 still await the required
acceptance/disposition rather than closing on completed measurement work alone.

## S4 P4 bounded device-path review

An identity-ratio inverse-clock shortcut passes one million current/candidate
C comparisons per host width, with original overflow rejection preserved.
The existing S4 review records its proof, small prospective diff and limits.
PIC unmask/cascade phase ownership prevents blindly dropping periodic refresh;
several other apparent shortcuts already exist. This is research evidence only,
not a production fix or a claim that overall emulator throughput is resolved.

## S4 P5 native worker-PC sampling

A separate native sampler gathers x64 actual-guest execution locations without
per-instruction timers. After correcting a sampler shutdown-race classification,
target and sampler both exit zero; 3,827 samples put routed-read clones at
12.91% and the scheduler symbol at 3.03%. Counts, sampler source and limits are
archived in existing S4 evidence. These are sample shares, not inclusive CPU
costs or speedup. Memory-route work now warrants direct counting before any
new route-index design. Production, tests and sixteen releases remain unchanged.

## S4 P6 memory operation counts

The actual x64 guest probe completes with a counted local memory object.
Raw-provider scanning checks nine candidates per resolution, 1.900 billion
checks total, without invoking a raw query. Decoded queries remain necessary
dynamic decisions; no split reads or parity checks occur. The review records
one conservative raw-address lower-bound candidate, mutation ownership and
prospective diff. Its reduction and equivalence are not yet delivered, and
the counted object's elapsed time is not a release comparison. No production,
permanent tests or artifacts changed; temporary protected inputs were removed.

## S4 P7 raw-bound candidate equivalence

Both-width standalone stock/candidate probes match 987,069 behavior records,
including query order and raw registration/removal boundary cases. Query count
is unchanged; synthetic raw scanning falls 62.3%. Production-equivalent diff
is +8/-1 across two private files, not applied. Matching private headers avoid
stale-layout linkage; full Machine receiving remains outstanding. Oversized
legacy trace output was hashed and deleted, with the budget deviation recorded.
No production code, permanent tests, manifest or release artifact changed.

## S4 P8 complete Machine receiving

Both-width stock/candidate Machine archives use matching private layouts.
Twenty-four existing checks and two raw-overlay batch failure probes pass;
five fixed-work pairs per width preserve guest semantics. The evidence records
short timing results without attributing plain-RAM variation to raw-scan work.
The bounded candidate is ready for implementation selection, not merged or
release-qualified. No source, permanent tests, manifests or artifacts changed.

## S4 P9 actual guest candidate counts

The x64 candidate completes the existing DOS/input/pause driver. Its raw-bound
guard skips all raw scans across 213.6 million resolutions, eliminating about
1.923 billion candidate checks for this workload. Decoded/partial work remains;
instrumented timing is not a release comparison and DIR still misses budget.
Disposable media removed; no production or artifact changes. Evidence supports
the implementation candidate without claiming the performance goal achieved.

## S4 P10 partial-prefix qualification

The existing provider order eliminates scans of impossible partial splitters.
Both host widths preserve the streamed differential and public registration
contracts. Candidate +2/-1, no state/API, is ready for the bounded implementation
batch with raw bound and identity-clock arithmetic. No actual guest rerun,
production change or new release qualification is claimed.

## S4 P11 combined candidate receiving

All three candidates pass the existing registration/clock/scheduler tests on
both widths. Shared production admission remains separate from this focused
scratch result; scope confirmation is pending. No source or release change.

## S4 P16 acceptance and closure

Owner accepted S4 on 2026-12-05. Accept production P12 (8df5eb396) and
artifact/verification delivery P13ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã¢â‚¬Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã†â€™Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡Ãƒâ€šÃ‚Â¬ÃƒÆ’Ã¢â‚¬Â¦Ãƒâ€šÃ‚Â¡ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â¬ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã†â€™Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€¦Ã‚Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â¬ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã‚Â¦ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€¦Ã¢â‚¬Å“P15 (3917b053d, ba65dc774, 2243a35c1).
The coordinator reviewed the actual X86 Core source, tests and manifests;
only the raw lower bound, existing replacement order and exact identity
clock conversion changed. Both widths passed 717 unit and 48 integration
tests, and all sixteen published EXE identities and hashes were reconciled.
Non-EXE assets were unchanged. This closure does not change the release.

Boot, input echo and pause met their existing budgets in the DOS probe.
DIR took 4.689 s x64 and 5.718 s x86 against 1 s. Same-session x64 alternation
did not reproduce a stable regression, and the profile changes prevent
assigning the difference to any one optimization. Native Window and RDP
latency were not remeasured. [Results](../etc/evidence/t594-s4-implementation-results.json)
contain the measurements and the release hashes.

S4 is closed. T594 remains open with the latency gap and the cost of decoded
device routing still under investigation. Its completion conditions stand.

## S5 decoded route geometry delivery

S5 caches two pages of geometric candidate membership per Machine. The
actual diff retains one route resolver, dynamic callbacks and provider
precedence, with no public interface or timing changes. Both widths passed
717 unit and 48 integration tests and all sixteen release identities were
verified. Boot and DIR observations improved versus the S4 delivery replay.
DIR remains above its target. S5 awaits owner acceptance and T594 is open.
[Review](../etc/evidence/t594-s5-route-geometry.md)

## S5 P5 acceptance and closure

Owner accepted S5 on 2026-12-06. Accept Shared production P1 (229595dbc)
and receiving and publication P2 through P4 (56eed1dbf, a6d8fdd3b, f4f26a19c).
The actual-change review confirmed the decoded page membership cache is
instance-local, with live route claims and precedence retained. The only
source and test changes are in X86 Core. The release records reconcile
all sixteen EXEs and show 717 unit and 48 integration tests per host width.
No non-EXE assets changed in the delivery.

The DOS probe met boot, input and pause budgets on both widths. DIR reached
the prompt in 3.262 s on x64 and 4.443 s on x86 against the unchanged 1 s
target. Native Window and RDP latency were not measured in S5.
[Receiving and release evidence](../etc/evidence/t594-s5-receiving-results.json)
records the limits and hashes. S5 is closed and T594 retains the original
performance obligations.

## S6 PIT deadline aggregation delivery

S6 moves the nearest output deadline query into the PIT and removes the
Board's per-counter query loop. The PIT remains the sole timer owner;
Board clock conversion and output callback order are preserved. Both
architectures passed 717 unit and 48 integration tests. All sixteen
final EXE identities were verified. The fixed firmware trace matches on
both widths. DOS boot, input and pause meet their budgets. DIR remains
above one second on both widths. S6 awaits owner acceptance. The owner
requested a pause after S6 closure with T594 still open.
[Review](../etc/evidence/t594-s6-pit-deadline-research.md)

## S6 P5 acceptance and closure

Owner accepted S6 on 2026-12-06. The accepted production change is P1
(615fc9d88). The accepted receiver publications and evidence are P2
through P4 (1a9f636b0, 5a84b99cf, 6050af371). The PIT waveform, fixed
firmware trace and dual-width unit and integration results remain the
qualification basis for all sixteen published EXEs.

DOS boot, input and pause met their budgets. DIR measured 3.506 s on x64
and 4.312 s on x86 against the unchanged 1 s target. S6 is closed. T594
remains open and performance implementation pauses at owner direction.

## S7 exact card route coverage delivery

S7 reindexes the MyOB300 System Card's active decoded ranges when the map
changes. The existing Core resolver keeps ownership of provider ordering.
Metadata-only reindexing clears derived lookup proofs and preserves queued
instruction bytes. The two widths matched 4,158 route observations and the
fixed firmware checkpoint. Each passed 717 unit and 48 integration tests;
all sixteen deployments were checked. Paired DIR-to-prompt latency fell
from 3.379 to 2.901 s on x64 and from 4.410 to 3.893 s on x86. The 1 s
target remains open. S7 awaits acceptance.
[Review and results](../etc/evidence/t594-s7-route-coverage.md).

## S7 cumulative follow-up

After the P4 release, the owner directed eligible optimizations to land
together. The cumulative delivery clips address decode, ends idle DMA
and absent storage work earlier, removes unused clock state, compacts
the 8042 endpoint snapshot, and drops unneeded CPU timing observation
work. Production code is +56/-76 across fourteen files.

Both widths passed 717 unit and 48 integration tests, and all sixteen
final EXE identities were verified. Paired first-DIR latency improves
from 2.950 to 2.784 s on x64 and from 3.829 to 3.771 s on x86. Equal
retired counts within each pair give 9.58% and 6.99% lower worker CPU
cost per instruction. The absolute one-second target and T594 remain
open. See the [cumulative review](../etc/evidence/t594-s7-cumulative-reductions.md)
and [optimization disposition](../etc/evidence/t594-candidate-disposition.md).

## S7 P177 acceptance and closure

The owner directed S7 closure before admitting S8 on 2026-12-09.
The final S7 release is 88ed41f43. P173 through P176 deliver the native
memory-string consolidation and verified receiver binaries. Cached x64
and x86 qualification passed 717 unit and 48 integration tests per width;
all sixteen deployed EXEs were reconciled against the release receipt.
MyOB300 boot, key echo and pause met their limits. First DIR was 2.046 s
on x64 and 2.578 s on x86. The 1 s target remains in T594, which is open.
[Release evidence](../etc/evidence/t594-s7-memory-string-release-results.json)

## S8 joint execution release and closure

The owner directed the combined work and S8 closure on 2026-12-09.
The source and receiver commits are indexed by the
[release receipt](../etc/evidence/t594-s8-joint-release-results.json). The published object
is 7f5410157. Each architecture passed 716 unit and 48 integration
tests with refreshed PGO and the existing stable cached Ninja trees.
The private event heap's isolated fixture was retired; live callback
coverage preserves delivery, ordering and reset. All sixteen EXEs
were compared by version, PE architecture and SHA-256. Production source
was +75/-315 (-240 net).

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 26.750 s | 2.046 s | 156 ms | 63 ms |
| x86 | 33.937 s | 2.578 s | 172 ms | 344 ms |

The 1 s DIR target remains open. T594 remains open at the accepted S8 release, with
no next implementation subtask admitted.

## S9 comparison-string release and closure

The owner accepted the published S9 release 2353981d3. CMPS and SCAS
share the existing memory-string control definition. The source change is
+18/-294 lines, excluding the manifest. The optimized no-PGO instruction
object text matches S8 on both widths.

Each architecture passed 716 unit and 48 integration tests. The release
receipt records all sixteen deployed EXE identities.
[S9 release receipt](../etc/evidence/t594-s9-string-consolidation-release.json)

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 27.609 s | 2.046 s | 187 ms | 344 ms |
| x86 | 35.219 s | 2.453 s | 219 ms | 344 ms |

T594 remains open. The one-second first-DIR target carries forward.

## S10 integrated review and closure

The owner accepted the S10 review at 816680aa9. The
[S10 evidence](../etc/evidence/t594-s10-execution-latency-review.md)
records the fixed-work proof, the original DOS comparison and the
reversed x86 pair. The startup benefit reproduced. The initial
first-DIR regression did not reproduce. The one-second target remains
open. No production code or release artifacts changed during S10.

The next implementation is the previously screened S11 Core and Board
batch. The live-provider span proposal remains a separate S12 receiver.

## S11 Core and Board release and closure

The owner accepted release d6550277d and reported a noticeable
improvement in DOS startup. Shared P1 b233658a1 delivered the screened
Core and Board batch. Each architecture passed 716 unit and 48
integration tests, and all sixteen published EXEs were verified.
[S11 release receipt](../etc/evidence/t594-s11-core-board-release.json)

The x64 paired receiving check reached DOS in 22.156 s versus 29.656 s
for S9. The first x64 key-echo check was 406 ms. A matched retest reached
219 ms against 78 ms for S9. Retain this difference and the unresolved
one-second first-DIR budget in T594. S11 is closed; T594 remains open.

## S12 live-provider fetch release and closure

On 2026-12-10 the owner authorized coordinator acceptance and automatic
closure of optimization subtasks after verification, publication and push.
Coordinator actual-diff review accepted release 619e9fa17: the existing fetch
path receives an opt-in capability, preserves live mapping, scalar fallback
and guest transaction semantics. Production +84/-12; existing test +114/-1.
All sixteen artifacts and 716 unit plus 48 integration cases per width passed.
[Evidence](../etc/evidence/t594-s12-live-fetch-spans.md) and
[receipt](../etc/evidence/t594-s12-live-fetch-release.json) retain the scope,
non-PGO equivalence and receiving results. Windows x64 Program Manager
improved from 60.875 s to 50.500 s and the same icon checkpoint from 80.969 s
to 69.047 s. Mouse latency is not qualified. First-DIR remains above one second.
S12 is closed; T594 remains open. The RTC desktop hotspot is the next receiver.

## S13 RTC alarm search release and closure

Coordinator actual-change review accepted release 6ee8347e5 under the owner's
2026-12-10 automatic optimization acceptance authorization. Shared dd10ef8e2
changes only the existing RTC query and existing test: production +29/-0,
test +63/-0; two manifest hashes change. The valid-alarm/DST search and malformed
time fallback remain necessary, separate semantics. No state or API is added.
All sixteen EXEs were published, verified and pushed. Each width passed
716 unit and 48 integration cases. Fixed-work differential and complete encoding
checks pass; [evidence](../etc/evidence/t594-s13-rtc-alarm-search.md) and
[release receipt](../etc/evidence/t594-s13-rtc-release.json) preserve proof.
The immediate x64 Windows pair reduces desktop-to-identical-icon process CPU
time from 18.547 to 16.031 s, but does not establish an overall startup gain.
DOS first DIR remains above one second; physical mouse/RDP latency and x86
Windows timing are unmeasured. Actual source, artifacts and remote identity
were reviewed, rather than relying on aggregate pass counts. S13 is closed.
T594 remains open for the wider protected-mode execution/latency investigation.


## S14 protected-mode desktop research and closure

Coordinator accepts this documentation-only batch under the owner's automatic
optimization acceptance. [Research](../etc/evidence/t594-s14-protected-memory-research.md)
attributes the released execution thread, counts actual repeated classifications,
compares bounded cache designs and audits actual generated code. Direct indexing
is selected: no-PGO actual-read replay reduces thread cycles on both widths;
a native pair reduces icon-interval cycles 3.3%, while earlier negative pairs
and host variance are explicitly retained. No blanket Windows gain is claimed.
The sequential enlarged caches are rejected, not left as orphan candidates.
S15 receives the single-index implementation, collision/invalidation regression
and normal full release qualification. S14 changes no production or artifacts;
its disposable reference/probe inputs transfer to S15 with bounded ownership.
Documentation gate and actual diff review pass. S14 is closed; T594 stays open.

## S15 direct-index page proofs release and closure

Coordinator actual-change review accepts release e81bc4a18 and Shared
677f7dc32 under the owner's automatic optimization acceptance. The private
sixteen-slot index replaces FIFO lookup/shifting: production +14/-18, existing
test +7/-1, no public ABI or Lib/Emulator/App source change. Collision and
whole-array invalidation are covered; restoring the old two-slot clear fails
the existing regression. All sixteen current EXEs are published and pushed.
Both widths have 716 unit and 48 integration passing cases. The initial x86
MyNES native-window event wait failed; unchanged isolated and complete-group
rechecks passed. Its cause remains unproven, not described as fixed.
[Evidence](../etc/evidence/t594-s15-page-proof-index.md) and
[receipt](../etc/evidence/t594-s15-page-proof-release.json) retain identities
and verification. The ordered published x64 icon interval falls from 27.500
to 21.234 wall seconds, 16.000 to 15.297 process CPU seconds, and 8.44% fewer
process cycles. Identical final icons and pause/resume/exit pass. Host variance
and earlier negative experiments remain explicit; desktop latency is not solved.
The complete scoped delivery reached origin/master with a clean worktree.
After confirming owned jobs exited, the reviewed cleanup tool removed S14/S15
scratch (178,231,848 bytes, 739 files), preserving Ninja/ccache and source media.
S15 is closed; T594 remains open for continued general desktop investigation.


## S16 desktop research acceptance and closure

Coordinator reviewed actual research documents, final typed differential
harness/results, exact release text identity and native checkpoint images.
Implementation 3a10f8ecf reached origin/master with a clean worktree. Both host
widths pass 3,801,088 classifier cases; local timing retains the x86 MOV +2.79%
case alongside the mixed improvements. Process/thread CPU reconciles, but the
profile remains intrusive attribution rather than a release speed comparison.

[Research](../etc/evidence/t594-s16-desktop-execution-research.md) and
[receipt](../etc/evidence/t594-s16-desktop-research.json) select the bounded
classifier for S17 and explicitly retain or reject the other examined paths.
Documentation governance and whitespace/LF checks pass. Production, tests,
media and all sixteen assets remain unchanged; no new full-suite or RDP claim
is made. Owned processes have exited. S16 scratch transfers to the immediately
following receiver with the existing bounded ownership rather than becoming a
permanent cache. S16 closes under the owner's automatic acceptance; T594 stays
open and S17 requires its own packet before implementation.

## S17 primary classification acceptance and closure

Coordinator actual-change review accepts Shared 9f90664d7 and complete release
c7148d142, including MyNES 1e97fcc76 and MyRaidenII 37e0329c2. All commits reached
origin/master with a clean worktree before closure governance. Production is
+35/-33 (net +2), manifest +1/-1, test source unchanged. No API, new persistent
state or alternate execution path is introduced. Existing early classification,
rejection writes and both callers' timing/failure behavior remain owned in CPU.

Both widths pass 13 focused timing cases, 716 unit and 48 integration cases.
All sixteen EXEs pass deployed hash, PE width and version verification. Existing
valid PGO counters remain unchanged. [Evidence](../etc/evidence/t594-s17-primary-timing-classification.md)
and [receipt](../etc/evidence/t594-s17-classifier-release.json) retain the
failed relative-directory invocation and two interrupted native reference
attempts; these are not counted as passing measurements or product repairs.

The completed native x64 pair shows icon interval 16.266 to 15.344 wall seconds,
15.484375 to 12.859375 process CPU seconds and lower process cycles, but cumulative
startup wall time rises 70.266 to 72.469 seconds. Final icons, pause/resume on the
same window and exit zero agree. This is one ordered receiving pair with host
variance, not a stable desktop-gain claim or physical RDP acceptance. The
no-PGO local classifier proof remains separate from the published receiving.

Original media and INIs are unchanged. After actual process-exit verification,
the reviewed cleanup removed S16/S17 research scratch: 72,741,581 bytes in 172
files. [Cleanup receipt](../etc/evidence/t594-s17-cleanup.json) preserves native
probe/orchestrator hashes and reviewed disposable input identities. Stable
Ninja/ccache and original input seeds remain. Documentation and whitespace
checks pass. S17 closes under automatic acceptance; T594 remains open for
remaining generic execution cost and the owner's desktop latency objective.

## S18 device calculation research acceptance and closure

Coordinator actual-change review accepts 1601baade under automatic optimization
acceptance. The complete three-member batch has dispositions: select RTC
periodic shift representation; retain the distinct keyboard observation and
physical geometry/route-proof boundaries. [Research](../etc/evidence/t594-s18-device-calculation-research.md)
and [receipt](../etc/evidence/t594-s18-device-calculation-research.json) specify
one private helper and its three consumers, arithmetic proof, actual scratch
diff +15/-17 and the existing regression owners for S19.

Both host widths agree on 1,310,720 query/square-wave states and 6,553,600 advance
cases. Separate no-PGO translation units reduce the periodic-query median
cycles 19.02% x64 and 16.93% x86; this is not a Windows speed claim. Source,
tests and all sixteen published hashes are unchanged. Documentation and diff
checks pass, research process handles have exited, and the complete research
commit reached origin/master with a clean worktree. Scratch transfers only to
the immediate receiver under its recorded budget. No new full-suite, native
Windows or physical RDP validation is claimed. S18 is closed; T594 remains open.

## S19 periodic arithmetic acceptance and closure

Coordinator actual-change review accepts Shared 14df111af and release
85683838c, including MyNES c4b6b734d and MyRaidenII 36eb30102. All four commits
reached origin/master and the worktree was clean before closure governance.
The complete S18 selected batch is now implemented: RTC source +15/-17,
net -2; source manifest +1/-1; no test source or public/state changes. All
three periodic consumers share the sole exponent definition, while oscillator
frequency remains owned by the existing update-window helper.

[Release evidence](../etc/evidence/t594-s19-rtc-periodic-release.md) and
[receipt](../etc/evidence/t594-s19-rtc-periodic-release.json) retain exact
candidate identity, S18 independent no-PGO equivalence/cost proof, both widths'
eight focused rtc-name cases, 716 unit and 48 integration passes each, and all
sixteen deployed PE widths/banner versions/hashes. Tests and assertions were
not weakened. Compatible PGO counters are unchanged; no native desktop latency
or physical RDP improvement is claimed. The initial nonpersistent sandbox
launcher is recorded and is not counted as a test attempt or passing build.

Actual process-exit verification precedes formal cleanup of S18/S19 scratch:
35 files, 1,030,575 bytes. The cleanup receipt preserves the preview and result.
Older task directories and stable caches remain outside this cleanup. INIs,
media and non-artifact App files are unchanged. Documentation and whitespace
checks pass. Automatic owner-approved acceptance closes S19; T594 stays open
for generic execution cost behind Windows desktop icon latency. No active S
packet remains until the next bounded research admission.


## S20 segment-range research acceptance and closure

Coordinator actual-change review accepts adf5ddefe under the owner's automatic
optimization acceptance. [Research](../etc/evidence/t594-s20-segment-range-research.md)
and its receipt dispose all three scratch replacements rather than retaining
an unbounded candidate queue. Each passes 10,110,080 finite reference/candidate
cases per host width, but native cycle measurement confirms unfavorable x64
ordinary-path changes in the refined variants. No production replacement is
selected; this is not a claim that protected-mode optimization is exhausted.

Production, permanent tests and all sixteen published artifacts remain exactly
at S19. No full-suite, native Windows or physical RDP pass is claimed for this
research batch. Actual process-exit review precedes safe task-only cleanup of
138 files and 8,900,862 bytes; the receipt retains patches, outcomes and hashes.
Documentation and whitespace checks pass. The reviewed research commit reached
origin/master with a clean worktree. S20 is closed; T594 remains open for the
owner's still-slow Windows desktop icon phase.

## S21 research acceptance and S22 admission

Coordinator actual-change review accepts the [S21 research](../etc/evidence/t594-s21-ct-vga-research.md)
under the owner's automatic optimization acceptance. Both widths pass the
complete differential and existing CT-VGA contract checks. Native V2 reaches
complete icons, pauses/resumes the original Window and exits zero. Reference
pause failure and single-plane x86 costs are retained, not hidden. Source,
permanent tests and sixteen artifact hashes remain unchanged; no full-suite
or physical RDP qualification is claimed. S21 is closed; its owned scratch
transfers to immediate S22 for implementation and final cleanup.

S22 admits precisely the V2 helper replacement and manifest, then full cached
dual-width tests and sixteen published artifacts. No additional guest state,
API, timing or display policy is admitted. The execution owner remains CT-VGA.

## S22 packed-plane acceptance and closure

Coordinator actual-change review accepts Shared d6ffffbdb and release 5a4eb74cf,
including MyNES d3b4dd93f and MyRaidenII ebad37f33. All reached origin/master;
the worktree was clean before this closure record. The owner authorized
automatic optimization acceptance without a manual waiting stage.

The [release](../etc/evidence/t594-s22-ct-vga-release.md) and receipt prove the
exact selected S21 V2 source: +29/-15, net +14, manifest +1/-1, no permanent
test/API/state changes. Both widths pass 716 unit and 48 integration cases,
plus their existing CT-VGA contracts. Sixteen artifacts have verified PE widths,
product versions and deployment hashes. CPU/Core PGO counters were reused
unchanged. No test or budget was weakened. The S21 JSON patch header is also
normalized to repository-relative paths; its patch and measured facts are unchanged.

Native V2 reaches complete icons and passes pause/resume/exit; reference pause
failure and residual x86 single-plane microbenchmark costs remain explicit.
This incremental device optimization does not establish a stable whole-Windows
latency gain. Physical RDP and native x86 Windows receiving were not repeated.
No App source, INI, user media or original CMOS changed. After actual process
exit, formal cleanup removes only 204 owned S21/S22 files, 31,871,930 bytes;
stable caches and older inputs remain. Documentation/diff checks pass.

S22 is closed. T594 stays open for the unresolved desktop execution objective;
no active S remains until a new bounded investigation is admitted.

## S23 research closure and S24 admission

Coordinator actual-change review accepts the [research](../etc/evidence/t594-s23-ram-prefetch-research.md)
and exact patch receipt under the owner's automatic optimization authorization.
All four scratch run receipts complete on both widths; actual CPU work preserves
1,549,105 retirements, 6,668,907 ticks and DX=15552. Guard, parity fault and
existing ROM/A20/trace contracts pass. Source, permanent tests and all assets
remain unchanged. No native desktop or full-repo qualification is claimed.

The selected combined memory change is +6/-4, net +2 before comment updates.
The fixed byte fold removes data-dependent work; ordinary RAM prefetch uses
the existing span owner only without parity side effects. No new API/state or
App branch. Measured variability and fold-only regression are explicit; no
padding or alternate path is retained. S24 receives implementation, ordinary
data-read regression, native icon receiving, memory PGO refresh and complete
sixteen-artifact release qualification. Scratch is explicitly transferred to
S24 with its bounded cleanup responsibility. No outside issue or user input is
needed. S23 closes; T594 remains open with S24 as its one active packet.

## S24 accepted and closed

Coordinator reviewed the actual source, tests, manifests, documentation and all
sixteen deployed hashes against S24 and the original desktop-performance request.
Shared c55e150b3, MyNES 7a0ba2ca0, MyRaidenII 6993f5108 and NXVM release
5664dfa91 are pushed; HEAD and origin/master agreed with a clean worktree
before this closure record. Owner automatic S acceptance applies.

The [release evidence](../etc/evidence/t594-s24-ram-prefetch-release.md) and receipt
prove the exact selected memory patch, unchanged side-effect guards, exhaustive
byte parity, normal/fault ownership and full dual-width qualification. Each
width passes 716 units, 48 integrations and the targeted regressions. All
sixteen binaries retain current product versions and verified PE/deployment
identity. Changed memory PGO counters were regenerated, not reused blindly.

The same Windows complete-icon checkpoint improves in one native x64 pair:
16.062 to 14.094 seconds wall, 14.875 to 13.594 process CPU. Both lifecycle
receivers pass. No physical RDP, native x86 Windows or statistically stable
whole-desktop claim is made. The desktop objective remains open.

Code review finds no new API, state, duplicate production entry or outward
component dependency. Production/comments are +9/-7 (net +2); test code
+34/-3 (net +31), using existing fixtures. The old parity loop is gone and
the faultable scalar read path remains deliberately distinct. All original
media and CMOS inputs are preserved. Formal cleanup after process exit removes
295 owned scratch files, 39,475,910 bytes; persistent caches remain. Documentation
and diff checks pass. No excluded issue needs owner input or a new TODO.

S24 is closed; T594 remains open. A later optimization needs its own admitted
packet and must continue to distinguish no-PGO fixed work from user release
and the actual Windows icon phase.

## S25 research delivery

The coordinator admitted S25 after clean 894b30a83 under automatic optimization
authorization. The executor traced actual instruction-entry snapshots, task
checkpoints and timing evaluator side effects rather than deleting them on
sample counts alone. All three remain necessary. The complete candidate batch
and [research receipt](../etc/evidence/t594-s25-timing-work-research.md) select
one primary-timing simplification for S26, estimated +12/-25 production lines.

Both host widths pass 4,194,304 direct differential cases per candidate and
the real CPU/Core workload with unchanged retirement counts, ticks and final
results. The combined candidate removes legacy prefix work unconsumed by the
386 ledger and an always-complete primary transfer-plan wrapper. No API, state,
timing model or product-specific path changes are proposed. Prefix-only is
superseded; no second implementation is retained in production.

The executor investigated the unfavorable initial x64 full-workload result:
the scratch model omitted existing function/data-section options. Simply
reordering objects did not control PE section layout. Using the actual options
holds the selected hot symbol addresses equal; final RAM cycles change -4.19%
x64 and -8.00% x86, with ROM outcomes from -1.40% to +3.13%. Earlier regressions
remain archived and are not assigned a stronger causal explanation than the
evidence supports. No Windows latency or full-release gain is claimed.

The documentation gate and whitespace review pass; all owned probe processes
are terminal. Exact scratch candidates/objects transfer to S26 for comparison
and subsequent cleanup. Production, tests, manifests, INIs, external assets
and all sixteen EXEs remain untouched. Research-only qualification does not
refresh products or rerun unchanged runtime suites. The next implementation
must perform normal dual-width/full-artifact and actual desktop receiving.

## S25 accepted and closed

The coordinator reviewed actual delivery 35470958b, all seven changed documents,
the archived candidate patch, raw successful process outcomes, retained adverse
measurements and source/ownership proof against the packet. S25's tracked delta
is documentation/evidence only (+2,096/-1 at P1); production and test delta is
zero. All candidate dispositions are explicit and the exact +12/-25 source
replacement is the proposed S26 receiver, not an implemented speedup.

The original desktop objective remains open. Neither a fixed-work result nor
the historical thread samples are promoted to new Windows evidence. Existing
checkpoint/evaluator responsibilities remain intact. The generated Python bytecode
from importing the existing training helper was removed immediately and further
generation disabled; it is not a repository tool change. Final structural,
whitespace and scope review pass; the pushed research is accepted under standing
owner authorization. S25 closes with its exact scratch transfer, no owner decision
outstanding and no active successor packet yet.

## S26 complete implementation review

The executor installed S25's exact primary-timing candidate: production
+12/-25 net -13, source manifest +1/-1, no test-code/API/state changes. All
sixteen products were built and deployed using the existing cached trees.
An owner-running DeskPro x64 EXE initially blocked deployment; the known process
was stopped under standing permission and only the remaining products resumed.
Both widths passed all 716 unit and 48 integration tests. Final default NXVM
test-build redeployment is accounted for by exact built/deployed byte identity;
all forty non-EXE assets are unchanged.

Two native x64 comparisons reached identical complete-icon digests and passed
pause/resume/exit. The first pair regressed materially; reversing order reduced
the icon-phase CPU difference to +0.80%, cycles +2.54%, without establishing a
desktop speedup. Both pairs, generated-code differences, prior no-PGO proof and
qualification details are retained in the [review](../etc/evidence/t594-s26-timing-preparation-release.md)
and [receipt](../etc/evidence/t594-s26-timing-preparation-release.json).

Actual-change review retains the net simplification under the owner's incremental
policy, rather than deleting valid work or claiming that Windows is fixed.
The shared calculation has one implementation; the remaining string plans,
complete exception/Debug entry snapshots and evaluator side effects have named
live responsibilities. No product special case, new dependency or timing
downgrade exists. T594 still owns desktop attribution and the unresolved large
first-pair fluctuation; physical RDP/native x86 Windows was not newly qualified.

All task processes exited. Formal preview/apply cleanup removed 256 files and
181,953,697 bytes of S25/S26 scratch; copied media/configuration was hash-checked,
original assets and stable caches preserved. Documentation and whitespace gates
pass. Delivery uses target-scoped Shared, MyNES, MyRaidenII and NXVM P commits,
followed by the coordinator's governance closure.

## S26 accepted and closed

The coordinator reviewed pushed Shared 4b2834a28, MyNES df28f774a,
MyRaidenII ce27da6f7 and NXVM b3224e608 against the original request and full
packet. Actual source/test path enumeration contains only the timing model
and its manifest. All sixteen final asset hashes and the source hash match the
receipt; HEAD matches origin, and reviewed scratch is absent. No executable
or configuration remains outside the accounted delivery.

This accepts the bounded structural reduction under the owner's standing
automatic policy, not the unfinished desktop-performance objective. The
coordinator explicitly retains both adverse native measurements and the
release/no-PGO discrepancy for fresh attribution within T594. No manual owner
decision is pending. S26 closes after the governance push; T594 remains open
with no successor implementation admitted by this closure.

## S27 research delivery

The exact S26 desktop receiver reaches complete icons and pause/resume/exit.
Sampling attributes approximately 99.23 percent of icon-phase process CPU to
the execution thread and proves paged translations in that interval. Current
386/AM386SXLV translation walks do not consume the existing 486-only TLB.

The [research design](../etc/evidence/t594-s27-desktop-attribution.md) and
[mechanism receipt](../etc/evidence/t594-s27-tlb-mechanism.json) record primary
manuals, real CPU bus counts, matched dual-width no-PGO repeated reads and
finite stale/CR3/dirty/fault probes. The selected receiver reuses CPU-owned
TLB storage and adds proper task/test-register integration, not a second
page walker. The incomplete experiment is not deployed. Its roughly 78 percent
AM386SXLV repeated-read cycle reduction is not a Windows speedup claim.

Production/test-corpus and all sixteen EXEs remain unchanged. Actual-change
review covers only NXVM research records; previous adverse native results
remain visible. The formal cleanup removed 106 owned scratch files and
60,135,253 bytes after native process exit verification and hash review.
Physical RDP/native x86 Windows and production qualification remain outside
this research delivery. S27 awaits coordinator acceptance; T594 stays open.

## S27 accepted and closed

Coordinator review accepts pushed ed7082e22 against the research-only packet.
The five changed files contain only NXVM records. Source, tests and all sixteen
artifact hashes remain at S26; process inventory and formal cleanup prove the
owned scratch is gone. The source-boundary design covers task commit, test
registers, first-write, permission and existing Debug/preview/reset/SMM ownership.
Finite probes support selecting it, without treating the incomplete experiment
as production qualification. The original desktop objective and native variance
remain open in T594. S27 closes under standing automatic acceptance; the next
implementation needs its own active packet and full receiving.

## S28 implementation delivery

Shared `e9d2108e0`, MyNES `dc808b4e5` and MyRaidenII `96e5e1b21` are pushed.
The NXVM delivery publishes the remaining twelve PC EXEs and the
[qualification evidence](../etc/evidence/t594-s28-386-translation.md).
The existing CPU TLB now serves 386/AM386SXLV with task, permission, preview,
Debug and test-register contracts; descriptor tables use linear addressing.
Production C is +59/-54 (net +5), test C +206/-58 (net +148), with no new
production state or public interface. One board fixture adds its missing GDT
page mapping; no board production or App-specific workaround is introduced.

All sixteen releases are built and deployed. Both widths qualify 716 unit
cases (x64 cumulative after two fixture failures) and 48 integration cases.
No-PGO native icon CPU improves 16.140 to 13.359 seconds; separate final PGO
release receiving improves 14.219 to 11.500 seconds. Original adverse results
and physical RDP/native-x86 limits remain documented. Formal cleanup removed
225 files / 58,400,110 bytes after exit verification; original assets remain.
The owner reports noticeable improvement. S29 is planned manual-mechanism and
opcode-coverage research, not an additional change in this delivery. S28 awaits
coordinator actual-change acceptance; T594 remains open.

## S28 accepted and closed

Coordinator actual-change review accepts NXVM delivery `1b18bc05f` and its
three preceding scoped commits. Recorded source and sixteen artifact hashes
match the pushed tree; changed text is LF, documentation governance passes,
and temporary S28 output is absent after formal cleanup. The board fixture
correction preserves fault assertions; no production change escaped the
CPU translation owner. The complete selected S27 design is received without
claiming undefined test-register combinations or exact AMD replacement timing.

The owner has reported visible improvement and authorized automatic S closure.
S28 closes through this governance push. T594 remains open; planned S29 audits
manual-defined mechanisms and opcode coverage rather than adding per-opcode
implementation tasks or attributing all remaining desktop time to one symptom.


## S29 research delivery

The [manual reuse audit](../etc/evidence/t594-s29-manual-reuse-audit.md)
reconciles 512 dispatch slots with 19 mechanism families and existing regression
owners. It selects one combined bit-scan and instruction-local descriptor reuse
design: two production files, +138/-269 (net -131), no public API or persistent
state. The archived patch is not installed production. Intermediate drafts are
superseded rather than retained as parallel candidates.

Dual-width no-PGO finite bit-scan, protected transfer/task and full existing CPU
cache regressions pass. Short throughput windows and adverse samples remain in
the evidence; no new desktop claim is made. A no-cache TSS16 probe identifies
old duplicate descriptor charges: 40 becomes the manual aggregate 34. The role
split remains explicitly L2; required state transfers and failure tests remain.

Only NXVM records change. All sixteen S28 EXE hashes are unchanged, documentation
and LF checks pass, and formal cleanup removes 493 files / 101,383,542 bytes after
process exit verification. The archived research patch and receipts preserve the
design and original probe mistakes. S29 awaits coordinator review of the pushed
P; T594 and the desktop latency objective remain open.


## S29 accepted; S30 admitted

Coordinator actual-change review accepts pushed `7c44fbd6c`: nine files are
NXVM research/governance records only. The archived design applies to the frozen
source; current sixteen artifacts match S28, and owned scratch is absent.
The audit maps every dispatch slot to a mechanism with an explicit disposition,
records necessary ordering counterexamples and retains unsuccessful probes.
The corrected 486 cold-bus aggregate is distinguished from unchanged nominal
instruction cost and from host throughput. No full ISA or desktop claim is made.

S29 closes under standing automatic acceptance. S30 receives the combined
selected design with a new active packet, minimal existing-test extensions,
full cached dual-width qualification and sixteen-artifact publication. T594
remains open; there is no pending owner approval.

## S30 implementation delivery

The [opcode reuse qualification](../etc/evidence/t594-s30-opcode-reuse.md)
receives the complete S29 B1/D1-D3 design: bounded bit scan with result reuse
in timing, and instruction-local descriptor handoff for direct/gated far
transfers and task transitions. Two CPU production files change +142/-261
(net -119); three existing tests change +51/-4 (net +47). No public interface,
persistent cache, alternate executor, Lib/Emulator or App source changes.

Both host widths pass fixed-work no-PGO comparisons with equal results, the
focused twelve-test group, all 716 unit tests and all 48 integration tests.
The corrected no-cache TSS16 penalty is 34 rather than the old duplicated 40;
this guest-timing correction is distinguished from host throughput. The existing
cache/fault matrix remains unchanged. Final PGO training and all sixteen
releases pass; final hashes and PE widths are recorded. An initial stale-PGO
rejection and existing serial-LTO warnings are retained, not suppressed.

The change review preserves architectural checks and publication ordering.
Two indentation-only corrections were followed by final publication; all
expressions and line numbers remain the same as the tested implementation.
No new Windows desktop latency or physical RDP measurement is claimed. S30
awaits coordinator acceptance of its scoped delivery; T594 remains open.

## S30 accepted and closed

Coordinator actual-change review accepts pushed delivery `5564b528b` and its
three preceding scoped commits, including Shared implementation `3ef403e6c`.
The recorded source/test hashes match that commit and all sixteen final artifact
hashes match the deployed files. Full double-width unit/integration qualification,
the finite/reuse research and no-PGO fixed-work receipts cover the admitted
batch without a new public interface or cross-instruction descriptor cache.

Documentation, manifests, LF and whitespace checks pass. Formal cleanup removed
71 owned files / 8,706,089 bytes after both background drivers exited. User INI,
media and external inputs are unchanged; the delivery push leaves a clean tree.
The owner has authorized automatic acceptance of subsequent optimization S tasks.
S30 therefore closes; T594 and the inherited desktop/guest-latency objectives
remain open. This is not a claim that every supported instruction or all future
optimization opportunities have been exhausted.

## S31 admitted for integrated receiving and attribution

After clean pushed S30 closure at `28a036725`, coordinator admission continues
the owner's authorized optimization iteration. S31 is research-only: reconcile
the whole Windows desktop workload with the opcode reuse result, refresh exact
current-code attribution and fully screen a bounded next design. Published
assets and production sources remain fixed; existing checkpoint/sampling
recipes and stable build graphs are reused with disposable copied inputs.

### S31 research delivered

Both unchanged releases reach complete desktop icons and pass native
pause/resume/exit. Exact-text sampling and matched no-PGO source comparisons
are recorded in the [reassessment](../etc/evidence/t594-s31-desktop-reassessment.md),
including the unfavorable x64 icon subinterval. A sole selected follow-up reuses
the existing live device-page proof for writes: +5/-3 production design, no
state or API, and one million redundant route lookups removed while retaining
all one million device queries. Both widths pass the complete existing
registration test and bounded live-query failure/fallback probes. All sixteen
artifacts and original inputs remain unchanged; stable PGO configuration was
never altered. Formal cleanup removed 159 files / 300,058,886 bytes. Research
does not claim implementation, full release qualification or physical RDP.

### S31 accepted; S32 admitted

Coordinator review accepts pushed `7d9afeac2` under the owner's standing
automatic optimization acceptance. S31's requested receiving, exact attribution,
matched source comparison, bounded design, verification and cleanup are present;
the x64 icon-only negative observation remains explicit. S31 closes. S32 is
admitted to install the existing live-page write proof through the single span
resolver, extend owned regressions and deliver full cached double-width tests
and sixteen rebuilt artifacts. T594's broader latency objective remains open.


### S32 qualified delivery

The selected live-page write reuse is implemented without new interfaces,
state or helpers. Production +5/-3, existing test +39/-4; both manifests are
updated. Both widths pass six focused regressions, 716 unit tests and 48
integration tests. All sixteen final EXEs are verified after publication and
full-build refresh. The [qualification](../etc/evidence/t594-s32-live-write-release.md)
records exact hashes, test cases, retained semantics and cleanup. The next
planned S33 deepens S29's opcode inventory; it is not admitted before S32
acceptance. T594 remains open.


### S32 acceptance and S33 admission

Coordinator review accepts pushed delivery `a9dc58cd6`: all packet outcomes
are evidenced, final artifacts and source match the receipts, owned cleanup
is complete, remote HEAD matches and the tracked worktree is clean. S32 closes
under standing automatic acceptance. S33 is admitted for the deeper opcode/manual
research defined by the proposal; no production change or release is implied.


### S33 research acceptance

Coordinator actual-change review accepts the research through `6989ae1f3` and
its final closure record. Five screened designs are selected for S34; the first
permission-byte draft is superseded, with both the unfavorable and correcting
evidence retained. Production and sixteen release artifacts remain at S32.
The [closure review](../etc/evidence/t594-s33-closure.md) maps all five criteria,
limits the claims, and records owned cleanup. T594 remains open.

### S34 qualified implementation delivery

All five S33 designs are implemented in the existing CPU instruction owner:
scalar PUSH preflight reuse, narrow IDIV arithmetic, identical profile branch
removal, BA decode reuse and the documented 486 permission window. Production
changes +48/-109; four existing tests change +95/-12. No new public interface,
state or helper is introduced. Both manifests are updated.

Both widths pass 134 CPU tests, the combined matched no-PGO workload, and full
qualification of 716 unit and 48 integration tests without skips. All sixteen
final EXEs pass deployed hash, name, embedded-version and PE-width checks.
The [delivery evidence](../etc/evidence/t594-s34-instruction-reuse.md) distinguishes
structural reductions from measured throughput and does not claim new MyOB300
desktop latency results. Owned scratch is cleaned; persistent caches remain.
Coordinator acceptance follows verification of the complete pushed delivery.

### S34 coordinator acceptance

Coordinator actual-change review accepts implementation delivery `8fb6f808d`
and its Shared, MyNES and MyRaidenII commits. Remote master matches that delivery;
source and all sixteen deployed hashes match the retained receipts. Both full
test matrices pass without skips, owned cleanup is verified, and the worktree
is clean before this governance record. S34 closes under standing automatic
acceptance. T594 remains open; structural benefits are established without
claiming an unmeasured Windows desktop speedup or exhaustive ISA certification.

### S35 research delivery

The retained native desktop observer runs published x64/x86 executables with
private copied inputs and reaches the same visually reviewed complete icon
region. A separate current-code x64 sampling run ranks generic execution,
scheduler, DMA and keyboard locations without claiming inclusive costs.
See [the research evidence](../etc/evidence/t594-s35-desktop-reassessment.md).

One bounded DMA request-reuse design is selected for S36 after both widths pass
reference/candidate screens of the existing executor fixture, including AMD.
The unchanged grant outcomes require two rather than three request observations.
Shared production and all sixteen deployed artifact hashes remain unchanged.
Research acceptance still requires final actual-change review, owned cleanup,
commit and verified push. T594 remains open.

### S35 coordinator acceptance

Delivery `b5e6e6e6c` is verified on remote master with a clean worktree.
Actual-change review confirms App-owned observation tooling only, no production
or Shared-test changes, and unchanged sixteen-artifact hashes. Dual-width
desktop receiving and isolated DMA screens pass; sampled x64 results retain
their interpretation limits. Documentation/LF/whitespace gates pass and owned
cleanup removed 337 files / 390245567 bytes. S35 closes under standing automatic
acceptance. S36 is admitted solely for the screened DMA request reuse and its
normal full release qualification; T594's broader performance objective remains.

### S36 implementation delivery

The admitted DMA wait slice now reuses its request observation until service;
the next iteration and post-service boundaries still re-observe. The existing
private helper only classifies CPU HOLD support. Production +6/-6 and the
existing executor fixture +2/-2 add no state or public API. AMD joins the existing
profile matrix; withdrawal needs two observations rather than three with the
same granted clocks and final state.

Both cached complete builds pass. Each width passes all 716 unit and 48
integration tests without failures or skips. All sixteen products are published
and individually matched to their publication hashes, PE widths and embedded
versions. Eleven original INI/CMOS hashes are unchanged. The task's 26 scratch
files (849808 bytes) are removed after native process exit. This establishes a
bounded reduction in repeated work, not a measured whole-desktop speedup.
See [implementation and qualification](../etc/evidence/t594-s36-dma-request-reuse.md).
Coordinator acceptance follows pushed delivery; T594 remains open.

### S36 coordinator acceptance

Delivery `95b9c07d3` matches remote master; the worktree was clean before this
governance update. Review of the actual Shared diff confirms one observation
owner, unchanged post-service queries and no new API/state. The retained four
JUnit reports cover 716 unit and 48 integration cases per width, with unchanged
case-name sets and no failure or skip. Recomputed source, sixteen artifact and
eleven owner-input hashes match the receipt. Scratch absence is verified.
Documentation, LF and whitespace checks pass. S36 is accepted under the owner's
standing automatic acceptance; T594 remains open for further evidence-led work.

### S37 research acceptance

Research delivery `00d44bd5c` is pushed and matches origin/master. Review selects
two exact existing-file designs: scalar Debug-value copies (+8/-1) and reuse of
the private retirement helper's formula input (+7/-7). The proposed opcode
filter is rejected because evaluator rejection also retires REP state.
Both-width helper screens, eight no-PGO fixed-work runs, sixteen existing Debug/
address/context fixture executions and ten combined retirement/timing/V30 tests
passed. Guest instructions, ticks and final workload state remain equal. These
results establish a candidate improvement, not a Windows desktop release gain.

Production, tests, sixteen EXEs and eleven owner inputs remain unchanged. The
119 owned scratch files (39,313,047 bytes) were archived and removed after actual
process exit. Documentation/LF checks pass. The staged whitespace check exposed
one blank context line in the stored unified diff; this acceptance update removes
its trailing space and reruns the final checks. No production code was affected.
See [research and exact designs](../etc/evidence/t594-s37-instruction-handoff-research.md).
S37 is accepted under standing authorization. S38 is the planned implementation
receiver; T594 remains open. The full entry checkpoint and ordinary no-observer
admission remain intact; no test framework, persistent state or public API is added.

### S38 implementation delivery

S37's two exact designs are integrated: constant-size copies for common Debug
record values with unchanged fallback, and private reuse of retirement formula
facts. Production +15/-8, manifest +2/-2; no new state/API or test-source changes.
Both architectures refreshed source-matched PGO counters and passed complete
builds, 716 unit and 48 integration tests each, with zero failures/skips and
unchanged registration sets. All sixteen product identities and eleven owner
inputs are verified. The final MyOB300 x64 copy initially failed on a running
target lock; closing that exact process and copying the already-built EXE resolved
it without rebuilding or rerunning qualification. Initial failure remains in
the receipt. All 29 scratch files (876847 bytes) were archived and removed.
See [delivery evidence](../etc/evidence/t594-s38-handoff-reuse.md).
Coordinator acceptance follows scoped pushes and actual-change review; the
reported mouse gain/latency and program-launch concerns are assigned to S39.

### S38 coordinator acceptance

Delivery `5d6e9d0f1` matches origin/master and the worktree is clean before this
acceptance update. Actual Shared diff review confirms the two screened owners,
unchanged fallback/watchpoint ordering and separate entry timing capture. The
retained receipts cover all 716 unit and 48 integration names per width, without
failures/skips; original publication-copy failure and its successful resolution
remain explicit. Recomputed sixteen artifact, three source and eleven input
hashes match. Scratch absence and documentation/LF/whitespace gates are verified.
S38 closes under standing automatic acceptance. T594 stays open; S39 receives
pointer displacement-versus-latency and Windows program-launch investigation.

### S39 research delivery

The owner's clarification prioritizes generic Windows execution throughput;
mouse sensitivity calibration is not the task's main objective. The S38 release
reaches the complete desktop at 66.987 seconds wall / 65.109 seconds CPU in one
unsampled x64 observation. A separate sampled Window-Enter launch reaches Word's
splash and Document1; CPU execution, memory routes and scheduling remain hot.
Sampling is not a performance comparison, and no physical RDP input or complete
application responsiveness qualification is claimed.

The selected CPU-only design reuses the prepared TLB way with a valid/tag guard
and ordinary-search fallback: +12/-8, no public API or persistent-state growth.
Original and candidate objects pass twelve existing TLB/paging/cache fixture
runs on both widths. Four additional temporary fixture runs cover twelve
crossing-page invalidation cases. Eight unprofiled fixed-work runs agree on
300,000 instructions, checksum 27,000,000 and 1,200,000 guest ticks; short timings
do not prove a speedup. The structural reduction is selected under the owner's
incremental optimization criterion, not presented as a solution to Windows speed.

Only the existing App desktop diagnostic gains an optional launch observation
(+21/-3); production, Shared tests and sixteen release artifacts are unchanged.
See [research and design](../etc/evidence/t594-s39-windows-throughput.md).
S40 is the implementation receiver after S39 acceptance. Research gates,
cleanup and coordinator acceptance are recorded separately before closure.

### S39 acceptance and S40 admission

Delivery `6483f8b2b` matches origin/master and left a clean workspace. Coordinator
review confirms no production or artifact change, the bounded existing-observer
extension, preserved sample limitations, passing research gates and removal of
all owned scratch. S39 closes under standing acceptance. S40 receives the exact
private TLB-way design and its minimal existing-fixture regression, with complete
cached double-width qualification and sixteen publications required before closure.

### S40 delivery

The prepared-TLB-way design is integrated at the existing CPU owner: production
+12/-8, the existing TLB fixture +34/-0, and two one-line manifest updates.
There is no public ABI, persistent-state, timing or App implementation change.
The retained slot is validated before reuse; misses or changed slots use the
existing lookup and replacement path. Crossing-page invalidation is exercised
through real instruction dispatch for 386, AM386SXLV and 486.

Both cached Release builds pass with refreshed source-matched PGO. Each width
passes all 716 unit and 48 integration tests without failures or skips; exact
test names match registration and S38. All sixteen final publications pass
PE/version/hash checks, and eleven owner inputs remain unchanged. See the
[actual-change review and receipts](../etc/evidence/t594-s40-prepared-tlb-way.md).
Structural repeated-work reduction is distinguished from a measured speedup;
this paging optimization is not claimed to fix Windows standard-mode throughput.
Coordinator acceptance follows pushed delivery and scratch cleanup.

### S40 coordinator acceptance

Delivery `6d452c5a9` matches origin/master and leaves a clean workspace. The
coordinator rechecks the actual source/test/manifest changes against the screened
design and recomputes all source, sixteen artifact and eleven owner-input hashes.
Both complete registered suite sets, publication identities, final governance
checks and owned-scratch removal are verified. P1 `142debaad`, P2 `f91c05ff7`,
P3 `f54694653` and P4 were each pushed immediately. S40 closes under standing
automatic acceptance. T594 remains open for generic Windows execution research;
the paging-path reduction is not a claim of standard-mode performance completion.

### S41 non-paged transfer research delivery

Research confirms the ordinary non-paged translation bypass and empty trace-entry
macros already exist. The remaining concrete opportunity is crossing-page locals
inflating ordinary transfer frames and redundant translation preparation when
paging is disabled. The first extraction-only experiment exposed crossing cost;
the refined single-helper design also removes that redundant work. It is +59/-71
production lines on paper, not yet a production change.

Seven existing fixtures pass for reference and both candidates on both widths.
All fixed-work executions match instruction count, state, ticks and writes. Fixed
CPU affinity reduces one measurement confound; ordinary results remain small and
mixed, while protected crossing user CPU time drops about 7%/8% for x64/x86 in
this bounded workload. Neither universal speedup nor Windows latency is claimed.
See [design, receipts and limitations](../etc/evidence/t594-s41-nonpaged-transfer-research.md).

The coordinator's actual-change review finds only NXVM research/proposal/history
records. Four source/manifest hashes, sixteen release artifacts and eleven owner
inputs match S40. Owned scratch is archived and deleted after native process exit:
271 files, 66,887,777 bytes; stable caches remain. S42 is planned to integrate the
selected design and complete production qualification under standing approval.

### S41 coordinator acceptance and S42 admission

Delivery `0e6f16ba2` is pushed and matches origin/master with a clean worktree.
Coordinator review confirms the selected patch and preservation argument, all
targeted results and measurement limitations, all 31 unchanged source/artifact/
owner-input identities and completed owned-scratch cleanup. Documentation, LF
and actual diff checks pass. S41 closes; its superseded experiment is not left
as pending work. S42 is admitted to integrate the exact refined design and
perform production qualification/publication. Research does not refresh EXEs
or claim the Windows throughput objective complete.

### S42 crossing-transfer implementation delivery

The exact S41 refined CPU design is integrated: +57/-69 production lines,
net -12, with no public interface or persistent state change. One existing
translation fixture gains non-paged crossing read/write verification for its
386/AM386SXLV/486 table (+20/-1); two manifest rows change. Both preparation
steps still precede both commits and ordered physical transfers when paging
is active; disabled paging avoids unused preparation. Other production packages
and all App implementations remain unchanged.

Both cached complete builds pass, followed by 716 unit and 48 integration tests
per width, zero failures/skips and exact registered names. All sixteen products
are published with source-matched release PGO and verified PE/version/hash
identities. All eleven owner inputs are unchanged. The coordinator reviews the
actual four source/test/manifest changes and publication evidence. See
[receipts and limits](../etc/evidence/t594-s42-crosspage-transfer.md).

Shared P1 `b36fcfc1b`, MyNES P2 `664286dcc` and MyRaidenII P3 `77f9aaca9` are
pushed immediately. Owned scratch cleanup removes 31 files, 2,428,406 bytes,
after native task exit. NXVM delivery contains the twelve PC EXEs and evidence.
This is correctness/publication qualification, not a measured fix for remaining
Windows launch latency or physical RDP mouse responsiveness.

### S42 coordinator acceptance

NXVM delivery `ad8360cc9` is pushed and matches origin/master with a clean
workspace. The coordinator rechecks all four source/manifest, sixteen artifact
and eleven owner-input identities, the complete 1,528 passing executions and
absence of owned scratch. Actual source/test/manifest and publication review,
documentation and LF checks pass. S42 closes under standing automatic acceptance.
T594 remains open for further generic Windows execution improvements; there is
no active S packet between this acceptance and the next admission.

## S43 research delivery - instruction scratch lifetime

The six-subject audit selects removal of four redundant entry clears, not their
instruction-local producers. Source/test changes remain zero; the exact next
implementation design is net -4 lines. The two-field candidate is superseded.
132 existing-fixture executions and 124 fixed-work executions pass. Restoring
linked addresses in research objects reverses the x86 real-mode synthetic
slowdown; exact cache/predictor attribution and actual product improvement are
not claimed. No padding is proposed for production. S44 receives actual-build
qualification before publication, not permission to ignore the recorded slowdown.
[Research and raw receipt](../etc/evidence/t594-s43-scratch-lifetime.md) retain
all dispositions, measurements and receiving conditions. All sixteen EXEs and
eleven owner inputs are unchanged. Native jobs exited; the real cleanup tool
removed 481 owned files (108,759,906 bytes), preserving stable caches.

### S43 coordinator acceptance

Accepted pushed research acb17241a after actual seven-file diff and receipt
review. All six subjects have explicit dispositions; semantic results, layout
controls, negative observations and receiving limitations are preserved. Source,
test and publication hashes remain unchanged. Documentation/LF/diff gates pass,
owned native jobs exited and scratch was safely removed. S43 is closed; T594
remains open. S44 is the next actual-source qualification receiver under the
owner's standing automatic admission/acceptance authorization.

## S44 delivery - instruction-local scratch ownership

Implemented exactly S43's four-clear design: production +0/-4, existing tests
+8/-0, with four content hashes updated in two manifests. No new API, state,
helper, branch, padding, guest timing policy or mouse multiplier. Instruction-local
producers, restart checkpoints and observation semantics remain intact.
The paired no-PGO desktop receiver reaches the same complete icon checkpoint
and passes pause/resume/exit on both widths. x64 is 63.121 to 63.980 seconds;
x86 is 104.055 to 81.491 seconds. These are individual observations, not a
universal throughput claim. See [actual review and qualification](../etc/evidence/t594-s44-scratch-receiving.md).
Both widths pass all 716 unit and 48 integration cases with no failures/skips;
all sixteen source-matched publications pass PE/version/hash checks. Owner inputs
remain unchanged. The next owner-directed scope is MyPC110 boot-to-pen-calibration
latency, not further scattered MyOB300 micro-optimization. T594 remains open.

### S44 coordinator acceptance

Accepted pushed delivery `f32a310a1` after actual Shared source/test/manifest,
all product publications and task-evidence review. Shared source is `27ec01b84`;
MyNES and MyRaidenII publications are `6be01c6f6` and `4511da932`. The six
source/manifest, sixteen artifact and eleven owner-input identities match the
receipt. All 1,528 required test executions pass with no skips; documentation,
LF, dependency and diff checks pass. Native task processes exited; previewed
cleanup removed 359 owned files (160,075,230 bytes), preserving reusable caches
and unrelated old directories. HEAD matched origin/master and the workspace was
clean before this pure closure record. S44 closes under standing automatic
acceptance; T594 remains open. The owner-directed next task is MyPC110
boot-to-pen-calibration latency, planned as S45.


### S45 executor research delivery

The owner redirected the next batch to MyPC110 boot-to-pen-location latency.
The actual prompt was identified without bypassing firmware or providing pen
input. Research selects lazy asynchronous access-timing isolation in X86 Core;
no production, permanent test, build or artifact files changed. A no-PGO x64
real-process pair reached the identical prompt in 95.350/87.594 seconds and
passed pause/resume/exit with original inputs unchanged. This single pair is
not a universal speedup claim. Eight focused dual-width regressions and a
fixed-work port-poll probe pass; final legacy/full qualification and publication
belong to the implementation receiver. See the [complete research record](../etc/evidence/t594-s45-pc110-design.md).
The exact prototype patch and owned reproduction sources are archived there;
819 task-owned temporary files (89,914,992 bytes) were safely removed after
native process exit. S45 awaits coordinator actual-change review; T594 remains
open and no performance completion or new release is claimed.


### S45 coordinator acceptance

Accepted pushed research P1 d3bbb9f2e after reviewing the actual documentation,
prototype patch and recorded source/verification boundary. The two real runs
have equal non-executable input hashes and endpoint CRC; lifecycle checks pass.
Fixed-work instruction counts, guest ticks, port counts and final CPU/access
hashes match in both widths. All recorded focused steps exit successfully.
Production/test/build/assets are unchanged from f6ee76add; this is research
acceptance, not source or publication acceptance. Documentation, LF and diff
gates pass. The additional gate scratch contained two files (356 bytes), also
previewed and removed after its process exited. HEAD was pushed and worktree
clean before this pure closure. S45 closes under standing automatic acceptance;
S46 receives the exact implementation and remaining qualification. T594 stays open.


### S46 executor delivery

Integrated S45's lazy asynchronous access isolation in the sole CPU event
path, retaining architectural checkpoints, nested entry scopes, HALT queries
and special-cycle accounting. Production +28/-15; existing test code net +38;
three manifest hashes updated. No public API/state, Lib/Emulator or App source
change. Both widths pass 716 unit and 48 integration cases without failures or
skips; all sixteen products are rebuilt/published and verified. Released PC110
reaches the genuine prompt in 75.168 seconds x64 / 98.920 seconds x86 and passes
pause/resume/exit, preserving input hashes. See [delivery evidence](../etc/evidence/t594-s46-event-access.md)
for full records and source-comparison limits. Native jobs exited; 329 scratch
files (24,747,569 bytes) and four obsolete profile-counter files were safely
removed while retaining caches. Coordinator actual-change review follows
scoped pushed delivery. T594's overall performance objective remains open.


### S46 coordinator acceptance

Accepted pushed P4 b69b2df4b after actual source/test/manifest, all publication
and evidence review. Shared P1 is b28c26e36; MyNES/MyRaidenII P2/P3 are
9047a5038 and 650b56275. The single event dispatch and access owner remain;
private admission data is local, not mirrored hardware state. Necessary
nested-entry and special-cycle scopes are retained with their distinct roles.
All 1,528 full-suite executions pass, with no failed/skipped tests or relaxed
timeouts. Sixteen artifact hashes, PE widths/versions, source identities and
owner inputs match the receipt. Both published PC110 endpoint receiving runs
pass lifecycle/input checks; their PGO times are not substituted for the
no-PGO source comparison. Aggregate test registrations match the executed
suites. Documentation/LF/diff gates pass. Processes exited and targeted cleanup
completed. HEAD matched origin/master and the worktree was clean before this
pure closure. S46 closes under standing automatic acceptance. T594 stays open;
S47 will investigate the remaining integrated execution-chain cost, without
claiming PC110's overall startup latency solved.


### S47 executor research delivery

Measured the real PC110 path and the registered Core/Board scheduler chain.
Selected a paired DMA observation/service reduction after the existing secondary
master-clear test disproved a Core-only shortcut. Both-width executor, prefetch
and DMA owner fixtures pass. Four million instruction probes preserve CPU state,
16 million guest ticks and ordered DMA service, removing 3,984,375 idle callbacks.
A single no-PGO x64 actual prompt observation changes from 87.012 to 80.274 seconds;
this is not a repeated statistical or release-PGO claim. S48 receives the paired
implementation, a proven empty FDC head-unload scan guard, existing-test updates
and full publication qualification. [Evidence](../etc/evidence/t594-s47-execution-chain.md)
records scope and limits. No permanent source, manifest or publication changes.
Coordinator review follows pushed research delivery; T594 remains open.


### S47 coordinator acceptance

Accepted pushed research P1 5fd0e1c94 after actual patch/fixture/receipt review.
The initial Core-only inference is explicitly rejected by the preserved secondary
master-clear case; paired observation/service ownership is the accepted design.
All six dual-width temporary owner tests and both exact-work probes pass; CPU
state, guest ticks and actual DMA service agree. The one real combined x64 run
passes checkpoint/lifecycle/input checks, without a stable speedup claim.
Production and sixteen assets remain unchanged. Docs/LF/diff gates pass and
reviewed scratch is removed. HEAD matched origin/master and the worktree was
clean before pure closure. Automatic owner acceptance closes S47; S48 receives
the explicit implementation and full qualification. T594 remains open.


### S48 executor implementation delivery

Integrated paired Core/Board DMA service observation and the empty FDC head
unload scan guard. Production +15/-7 (net +8), existing tests +9/-1 (net +8);
four manifests update six hashes. No new public API, persistent state or clock;
Lib/Emulator/Debug/App source and owner inputs remain unchanged. Both cached
aggregate builds, 716 unit plus 48 integration tests per width and all sixteen
publications pass. Actual released PC110 reaches the pen-location checkpoint
in x64 80.857s / x86 92.019s and passes lifecycle/input checks.
These are single PGO receiving observations, not stable source speedup claims.
[Evidence](../etc/evidence/t594-s48-idle-device-service.md) records preserved
edge cases, source review, publication identity and verification limits.
Coordinator review follows scoped pushed delivery; T594 remains open.

The initial release timing difference received a bounded same-host follow-up:
old/new x64 73.219/72.625s; old/new x86 98.297/92.019s. One old x86 probe
aborted on a changed window handle and was retried once; both receipts remain.
No stable x64 regression or percentage improvement is asserted. All comparisons
used unchanged final source and artifact hashes; no qualification rerun was needed.


### S48 coordinator acceptance

Accepted pushed NXVM P4 d36e36993 after actual source/test/manifest, publication,
receipt and boundary review. Shared P1 is cd0806597; MyNES/MyRaidenII receiver
P2/P3 are 563e7a10d and 842dd719e. The Board observes active-primary service
correctly after secondary clear; Core skips only proven idle service. FDC's
empty-mask guard leaves elapsed time and active head/media operations intact.
No public signature, persistent state or Lib/Emulator/App source changes.

Both cached builds and all 1,528 registered full-suite executions pass without
failed/skipped tests or relaxed budgets. Sixteen publication PE/version/hash
identities, source hashes and eleven owner INI/CMOS inputs match. Aggregate
registration is restored. Actual new dual-width endpoint/lifecycle receiving
passes. The extra same-host comparison retains its original failed old-x86
probe and successful retry, plus the new x64 timing variation; it is not a
stable speedup claim. The broader PC110 latency objective remains unresolved.

Documentation/LF/diff gates pass, owned processes exited and reviewed scratch
was removed while caches remained. HEAD matched origin/master and the worktree
was clean before this pure governance closure. Standing owner automatic
acceptance closes S48. T594 remains open without a new active S packet.


### S49 executor research delivery

Selected one FDC owner-local +5/-1 design: retain absolute elapsed publication,
skip no-effect COMMAND/RESULT work only when asynchronous pending causes are
absent, and move existing no-deadline rejection before minimum selection.
Existing four FDC fixtures pass baseline/candidate on both widths; finite
25,600-case state/callback/deadline comparisons agree. A 200-million-operation
no-PGO screen preserves exact final state and shows local x64 2.755/2.187s,
x86 2.650/2.004s observations. Short noisy results are retained. No whole-boot
speedup claim or new public state/API. [Evidence](../etc/evidence/t594-s49-fdc-idle-research.md)
fixes the exact S50 implementation and existing-test receiver. Production,
test sources, manifests and sixteen EXEs remain unchanged. Owned scratch is
archived and safely removed. Coordinator review follows pushed research P.


### S49 coordinator acceptance

Accepted pushed research 3fce9114c after reviewing the actual two-site prototype,
phase/pending preservation proof, original fixture source inclusion and all
receipts. Both-width four-fixture pairs and 25,600-case finite comparisons pass;
200-million-operation results retain elapsed time, caller output and zero
callbacks. The short noisy screen and absence of an actual-boot comparison are
explicit. No unsupported state cache or external source was introduced.
All tracked production/test/asset hashes remain unchanged, docs/LF/diff gates
pass, owned processes exited and preview-first cleanup completed. HEAD matched
origin/master with a clean worktree before this pure closure. Standing owner
automatic acceptance closes S49; S50 receives exact implementation and full
publication qualification. T594 remains open.


### S50 executor delivery

Integrated the exact S49 dormant FDC advance/deadline patch, preserving elapsed
publication and asynchronous causes; strengthened the existing no-event output
sentinel assertion. Production +5/-1, test +3/-1; two manifest hashes updated.
Both widths pass 716 unit and 48 integration tests, zero failed/skipped; all
sixteen EXEs published and verified. Actual released PC110 reaches the genuine
pen-location prompt in 81.218s x64 and 86.776s x86, with pause/resume/exit and
original input identity passing. These observations do not establish a stable
whole-boot speedup or solve the remaining latency. [Evidence and limits](../etc/evidence/t594-s50-fdc-idle-delivery.md).
Owned scratch archived and preview-first cleaned; caches retained. Coordinator
acceptance follows scoped pushed implementation and receiver commits.


### S50 coordinator acceptance

Accepted Shared ed77e8b65, MyNES 84be0074e, MyRaidenII f85db1223 and NXVM
a73ab1a4e after actual source/test/manifest and publication/evidence review.
The patch is exactly S49's screened owner-local change; elapsed and pending
causes remain intact, no API/state/thread/cache or product exception added.
All 1,528 unit/integration cases pass with zero skips. Sixteen published
identities, eleven original owner inputs, source hashes, restored aggregate
registrations and actual dual-width PC110 endpoint/lifecycle receipts were
rechecked. Native private-desktop receiving is not manual RDP or pen calibration.
No stable whole-boot speedup is claimed; 81--87s startup remains open work.

Owned jobs exited and 315 reviewed scratch files were preview-first removed;
stable caches remain. Documentation/LF/diff gates passed, delivery HEAD matched
origin/master and worktree was clean before this governance-only closure.
Standing owner automatic acceptance closes S50, not T594 or the overall
performance goal. Next S must use the integrated publication as its baseline.

### S51 executor delivery

Reassessed actual PC110 startup to pen location on S50 publication. Sampled
76.015s comprises 56.800s to DOS and 19.215s afterward; 74.781s process CPU
supports execution-dominated cost. Statistical samples identify CPU execution,
Core service and memory/Board observations, not exclusive function costs.
The dual-width assignment/copy compiler probe gives identical generated code,
so no spelling-only production change is justified. Expanded 486 training
preserves nine-case instruction/state/tick outputs but does not improve fixed
work or actual receiving: current 67.671s, candidate 71.454s. Candidate rejected;
no stable profiles or publications changed. No repeated run to select a faster
observation, and no source speedup claim from the PGO experiment.

[Evidence](../etc/evidence/t594-s51-integrated-startup.md) retains failed
exploratory profile-path commands, limits and the next finite Core retirement
handoff research boundary. All 1,513 source/test/asset hashes agree; permanent
production/test diff is zero. Owned jobs exited and 535 scratch files were
preview-first removed, caches retained. Documentation/LF/diff gates and actual
research-diff review precede delivery; coordinator acceptance follows the
pushed research P. T594 and actual startup latency remain open.

### S51 coordinator acceptance

Accepted pushed 925f4137c after reviewing actual research/document changes,
archived workload and native receipts, preservation hashes and cleanup record.
The candidate reproduces guest state/ticks but is not faster in the retained
fixed-work and actual endpoint observations. Rejection is the correct bounded
research result, not a claim that no further optimization exists. No production,
test, stable-profile or asset mutation is present. Dual-width compiler probes
and x64 candidate experiments are distinguished; S50 qualification is not
misreported as newly rerun tests. No manual RDP or calibration claim is made.

Documentation/LF/diff gates pass. All 535 owned scratch files (70,859,749 bytes)
were preview-first removed after process exit; caches remain. Pushed HEAD and
origin/master matched and worktree was clean before this closure. Standing
owner automatic acceptance closes S51; the actual PC110 startup objective and
T594 remain open. The next receiver is the finite Core retirement-handoff
research described in S51 evidence, not another speculative training change.

### S52 executor delivery

Selected an exact +6/-2 local timing-result reuse in Core's retirement loop;
all stop/reset/debug/READY/refresh and event/budget control boundaries remain.
Forty existing fixture executions pass (ten cases, baseline/candidate, both
widths). Nine fixed-work cases preserve exact state/instruction/tick results.
Source-level timing captures fall from 23,236,575 to 13,941,945 in both widths.
Uninstrumented no-PGO observations are x64 6.818/6.780s and x86 9.293/8.638s;
actual no-PGO x64 pen prompt is 78.659/78.256s. No stable whole-boot gain or
solution to remaining startup latency is claimed. Both native runs preserve
original inputs and pass normal pause/resume/exit; no manual RDP claim.

[Evidence and receiver](../etc/evidence/t594-s52-retirement-handoff.md) include
the exact prototype, writer/control ledger, failed exploratory build receipts,
operation-count interpretation and S53 implementation/full-publication duties.
The retained post-execution control edge is necessary and is not bypassed.
Permanent source/test/assets are unchanged (1,513 hashes). Owned tasks exited;
461 reviewed scratch files (56,308,770 bytes) were preview-first removed;
stable caches and profiles remain. Docs/LF/diff gates and actual research-diff
review precede scoped research delivery. Coordinator review follows pushed P.

### S52 coordinator acceptance

Accepted pushed a02ae0d62 after reviewing the exact archived +6/-2 patch,
writer/control ledger, existing test ownership, candidate build inputs and
raw correctness/count/native receipts. The timing local is initialized at a
resumed run and overwritten by each actual refresh; no control edge or live
state owner is removed. All 40 fixture runs and nine-case dual-width output
comparisons pass. Count instrumentation is separate from uninstrumented
throughput; native prompt equality is not an instruction-count or calibration
claim. The modest actual runtime difference is not called a stable speedup.

All 1,513 production/test/asset hashes remain unchanged, no protected input is
committed, and owned scratch was cleaned only after terminal processes. Docs,
LF and diff gates pass; research HEAD matched origin/master with a clean tree.
Standing owner automatic acceptance closes S52 and selects its candidate for
the mandatory S53 source integration and sixteen-product qualification, not
further indefinite screening. T594 and PC110 startup latency remain open.

## S53 - Local retirement timing reuse delivery

Implemented the exact S52 +6/-2 Core Machine candidate and one manifest hash.
No test source, public API, persistent state, CPU timing or product branch change.
The initialized run-local result is recaptured for resumed pending work and
refreshed by each CPU round; all existing control/observation edges remain.

Cached complete qualification passes 716 unit and 48 integration tests in each
width (1,528 total, zero failures/skips). Sixteen current Release EXEs are
rebuilt, deployed and checked for PE width/version/hash; receiver versions and
original INI/CMOS/media stay unchanged. Existing PGO profiles are unchanged.
Released PC110 reaches the pen prompt in x64 65.397s and x86 85.621s, with normal
pause/resume/exit. This is private-desktop receiving, not manual RDP or a stable
whole-boot speedup claim. Remaining startup latency is still open.

[Evidence](../etc/evidence/t594-s53-timing-reuse-delivery.md) includes exact diff,
raw results and scripts. The initial manifest spelling precheck and interrupted
post-publication registration query are retained rather than hidden; no passed
suite was rerun or budget weakened. All registered names match after restoring
the aggregate builds. Owned processes exited; 330 reviewed temporary files
(26,214,919 bytes) were removed, retaining stable caches. Actual production,
manifest, artifact and task-document diffs are reviewed before scoped pushes.

### S53 coordinator acceptance

Accepted pushed b6e97ff34 after independently inspecting source 9211a8800,
its exact match to S52, manifest, receiver commits and full archived qualification.
The initialized local is refreshed after real execution and only reused for the
same pending retirement; stopped/reset/debug/READY/refresh/event/budget checks
remain. No public interface or second timing owner is introduced.

All 1,528 cases passed without skips. All sixteen deployed hashes, original
owner inputs and source hashes match receipts; existing PGO profiles remain.
Native released PC110 reaches the required endpoint in both widths and cleans
up normally, without a manual RDP or calibration claim. Initial precheck/query
interruptions are recorded and did not weaken or replace qualification.
Scratch is removed; delivery HEAD matched origin/master with a clean tree.
Standing owner automatic acceptance closes S53. The next planned S54 focuses
on actual PC110 startup-to-pen latency as requested; T594 is not closed and the
remaining performance problem is not declared solved.

## S54 - PC110 Board DOR readback

Implemented the documented SMC DOR read capability through the existing Board
latch and port route. PC110 opts in; legacy controllers retain write-only
routing, with explicit My5160 initializer migration. Production +9/-2 and
existing tests +12/-0, four manifest replacements; no CPU timing, firmware,
Lib/Emulator change, duplicate state or new test target.

The no-PGO experiment reduces redundant motor waits and approximately 46.38M
execution rounds. Final cached qualification passes 716 unit plus 48 integration
cases per width (1,528 total, no skips). The initial x64 run's one incorrect
new legacy-read assertion was corrected to UNSUPPORTED/output-unchanged,
rebuilt and rerun; the other 715 passes are retained. This did not alter
production or lower a budget.

All sixteen Release EXEs are rebuilt and deployed with exact width/version/hash
checks. Existing PGO profiles and owner INI/CMOS/media remain unchanged.
Released PC110 reaches the same 640x475 CRC 68a22286 pen prompt in x64 41.586s
and x86 55.841s, followed by normal pause/resume/exit. These are single native
private-desktop observations, not manual RDP or completed pen calibration.
[Delivery](../etc/evidence/t594-s54-dor-readback-delivery.md) preserves raw
receipts, source diff, scripts, initial failure and the remaining SMC gap.

After actual process-exit verification, preview-first cleanup removed 783
owned scratch files (94,820,562 bytes). Stable caches/PGO and pre-existing
unrelated task directories remain. Actual implementation/test/manifest and
artifact/task-document changes are reviewed before scoped pushes. Independent
coordinator acceptance follows the complete pushed delivery. The owner asks
for S54 closure then a pause; S55 is planned only, and T594 stays open.

### S54 coordinator acceptance

Accepted pushed 279cc5c33 after independent actual-change review of Shared
ff08c2611, App wiring, existing fixture assertions, manifests, all sixteen
artifacts and evidence. The final source/test diff exactly matches the archived
qualified diff; every source/artifact/owner-input hash and retained PGO profile
matches. Remote master equals the complete delivery and the workspace is clean.

The original request is met by actual PC110 workload attribution, documented
DOR correction, complete cached compile/publication/unit/integration proof and
same native pen endpoint with normal pause/resume/exit. CPU/Lib/Emulator and
legacy DOR behavior remain unchanged. Positive net code adds the missing
hardware read capability and minimal regression assertions, not duplicated
state, a firmware shortcut or a second controller. The initial test-only API
confusion and its exact correction remain recorded as prevention evidence.

All 1,528 final cases pass, sixteen EXEs are deployed, and original inputs and
profiles remain unchanged. Manual RDP/pen calibration is not claimed. The
independent enhanced-command gap is explicitly planned as S55, not concealed
by the faster endpoint or admitted during closure. Owned scratch is removed;
pre-existing unrelated directories are untouched. Documentation topology,
authority/packet semantics, proposal/history links, LF and diff checks pass.
Standing owner automatic acceptance closes S54. Per the latest owner request,
execution now pauses with no active S; T594 remains open.

## S55 and S56 tooling follow-up

The owner redirected S55 to [script migration](../etc/evidence/t594-s55-tooling-migration.md),
accepted at bb0f0b619. Enhanced command handshake work remains unadmitted.
S56 consolidates the native test tools in Shared 5c7891f39 and NXVM 4b3c1bee9.
The coordinator reviewed the pushed diff against bb0f0b619, including scanner
ownership, CTest routes, Console lifetime, manifest, evidence and packet.
Actual remote master matched P2. The [S56 review](../etc/evidence/t594-s56-native-tooling.md)
records both complete suites, focused limitations and unchanged release identity.
The packet, identifier order, proposal, Queue and history agree. No queue
candidate moved. S56 is accepted and closed. T594 remains open.

## S57 PC110 FM execution

Accepted NXVM 5434d0882 after reviewing the actual pushed diff from
847e1a637 against the owner-directed packet, proposal, queue, test results
and [measurements and deployed hashes](../etc/evidence/t594-s57-pc110-fm.md).
The source and Release pair share that commit. Envelope state, key edges,
gain values, clock restart and idle feedback are covered. No common component
changed. Remote master matched P1. Documentation governance passed and
the queue and identifier sequence remain consistent. S57 closes with T594
open and the enhanced command work still unadmitted.

## S58 MyOB300 indexed configuration

Accepted NXVM aa915131d after review of the actual pushed diff from
76305bc6e against the packet, proposal, queue, [measurements and release
identity](../etc/evidence/t594-s58-ob300-registers.md). Remote master
matched P1. Register ownership, gate ordering, sparse holes, reset defaults,
dynamic status and card delegation agree with the evidence. Both MyOB300
Release artifacts share the source commit. No common component changed.
Documentation governance passed. Queue and identifier order are consistent.
S58 closes with T594 open and enhanced command work still unadmitted.

## S59 PC110 enhanced FDC handshake

Accepted Shared 6b92ad572, NXVM a8881a2b4, MyNES 503084ad4 and MyRaidenII
a5a6cd965 after coordinator review of the actual changes from 2280b4f23.
The packet and owner request require startup improvement, retained controller
ownership and full delivery; the [evidence](../etc/evidence/t594-s59-fdc-delivery.md)
maps each to source, manual, measurements, tests and artifact hashes.
All 1,531 dual-width unit/integration cases passed, with no skips; all sixteen
Release executables were built, deployed, verified and pushed. Original inputs
were unchanged. Native private-desktop startup reached the same pen prompt;
manual RDP and a separate TFT full boot were not performed.

The review checked command legality, reset/result/MSR ownership, constructor
callers, legacy defaults, regression coverage, manifests and scope. Remaining
full-controller fidelity stays in the existing TODO. The sole owned scratch
tree was safely cleaned after evidence archival and process exit; stable
caches and unrelated prior task trees remain. Standing owner authorization
permits automatic acceptance. S59 is closed; T594 stays open, with no active S.

## S60 Scheduler screen

Reviewed pushed da4483bd0 against the packet, selector callers and
[differential results](../etc/evidence/t594-s60-scheduler.md). Both widths
matched across 3,538,944 cases each for both alternatives. Retain the
minimum-first variant for S61. No production or release change. Previewed
and removed 21 owned files (237,773 bytes) after the probes exited. Queue
unchanged. S60 accepted and closed under standing owner authorization.

## S61 Relative scheduler deadlines

Accepted Shared 388007686, NXVM d8a7196c5, MyNES f5f894bee and MyRaidenII
73b490ae8 after review against da4483bd0 and the owner performance goal.
The one changed C file matches the [screened selector](../etc/evidence/t594-s60-scheduler.md)
by SHA256. Git numstat excluding manifest, docs and artifacts gives +5/-24,
net -19. No test, ABI or persistent state addition. Both consumers retain
the same scheduler and the V30 retirement exclusion. No independent change
to Board callbacks or the device event order.

The [receipt](../etc/evidence/t594-s61-scheduler.json) records both cached
builds, tests, publisher hashes and PE widths. Both strict matrices passed
497/497. All 1,531 tests passed without skips. All sixteen files matched
the publication hashes and contained their retained identity and version.
No new PC110 pen timing or manual RDP run. This is a structural gain only.
Owned scratch cleanup removed 12 files (383,724 bytes) after process exit,
archival and preview. Queue order unchanged. Standing owner authorization
applies. S61 closed, T594 open.

## S62 486 stack dependency work

Accepted pushed Shared 3c969bde2, NXVM 0eb99cb29, MyNES 70ab3bfd3 and
MyRaidenII e7bc1926c. The coordinator reviewed the actual changes since
b7a6d90be against the continued optimization request, packet, prior opcode
consumer, E.2 rule, paired output and [delivery](../etc/evidence/t594-s62-agi.md).
Production +16/-15, tests +2/-0. Three manifest replacements. All 16
artifact and five source/test hashes checked after publication. Full 1,531
tests passed. No universal speedup claim. Scratch removed. Queue unchanged.
Standing owner acceptance applies. S62 closed and T594 remains open.

## S63 PC110 release attribution

Reviewed 11921f766 against ecfa8e9cd, the packet, three published images
per pinned comparison and the [receipt](../etc/evidence/t594-s63-boot.md).
Eight complete observations, all matching the requested pen checkpoint.
The current pair took longer than S59 in this comparison. A single pinned
middle revision cannot attribute that difference to one source change.
No executable or test changed. Documentation, LF and diff checks passed.
After process exit and archival, preview and removal matched 666 files
and 105,101,611 bytes. Standing acceptance applies. S63 closed, T594 open.

## S64 Pre-PGO attribution and initial byte

Reviewed research commit 3e8850fb2, the [exact change and observations](../etc/evidence/t594-s64-fetch.md)
and the S63 request. All three baselines and the candidate agreed at 66
native checkpoints. Fixed work and 28 focused tests passed. Proceed with
the measured initial byte guard. No repeatable attribution of the release
gap to extra guest execution. Documentation, LF and diff checks passed.
Sealed evidence before cleanup of 435 owned files, 105,903,347 bytes.
Standing acceptance applies. S64 closed, T594 open.

## S65 Initial opcode reuse

Reviewed 04eda887f against S64 and verified the manifest. Retrained and
published sixteen releases in 95039c6d9, 6e29f2843 and f493800b6.
[Qualification](../etc/evidence/t594-s65-opcode.md) covers 1,531 passing
tests and both native pen prompts. No reliable release speedup inferred.
Preview and cleanup matched 191 files and 23,849,627 bytes after both
workers exited and measurements were archived. Standing acceptance applies.
S65 closed, T594 open.

## S66 PC110 worker and decoder layout

Reviewed ccb72d7a2 against the S65 release. The [four native runs and layout
probe](../etc/evidence/t594-s66-worker.md) identify concentrated execution
cost without establishing a scheduling cause. No production change.
Documentation, LF and diff checks passed. Both probes exited before
preview and cleanup of 338 files and 46,727,018 bytes. Standing acceptance
applies. S66 closed, T594 open.

## S67 Decoder locality and PC110 POST

Reviewed [controller tracing](../etc/evidence/t594-s67-post.md) in
bf64fe365. The handshake-only probe increased mechanical retries and
remained isolated. Reviewed Shared 41eadfb5c against the fixed baseline,
the preview boundaries and the CPU reset diff. The [qualification
record](../etc/evidence/t594-s67-layout.md) covers the sixteen releases
in 3b9e138da, 4744cd54d and fc17a5f5b, all 1,531 tests and both native
PC110 observations. Original inputs unchanged. After process exit and
archival, preview and cleanup matched 415 files and 64,324,109 bytes.
Standing acceptance applies. S67 closed, T594 open.

## S68 MyPC110 pre-DOS work

Reviewed [two instrumented boots](../etc/evidence/t594-s68-post.md)
against 27da05f22. Confirmed matching counts, reviewed the cache validity
and bus completion owners, and selected a common CPU change for evaluation.
Unchanged released binaries and original inputs. After archival and process
exit the cleanup matched the preview of 179 files and 33,664,687 bytes.
Standing acceptance applies. S68 closed, T594 open.

## S69 Per-set validity and unbuffered write completion

Reviewed Shared 26fdb040b and [qualification](../etc/evidence/t594-s69-cache.md).
The CPU context shrank by 1,920 bytes. The isolated store workload
used 10.6 percent fewer host cycles. Overall unprofiled boot time was
effectively unchanged. Retain the supplementary capture mismatch as
an unresolved observation. Both deployed PC110 runs passed full-image
checks. Both widths passed all 1,531 registered tests in aggregate.
The [receipt](../etc/evidence/t594-s69-cache.json) records all hashes.
Reviewed scratch cleanup matched 665 files and 104,054,950 bytes.

The owner granted standing approval for complete cross-target deliveries
to push atomically after separate scoped commits. This overrides immediate
individual pushes for that batch. Remote master reached dba9a5d51 with
NXVM 0cf9bd1f8, MyNES 80ae99212 and MyRaidenII dba9a5d51 following
Shared. Verified a clean worktree. S69 closed, T594 open.

## S70 Private desktop capture attribution

Compared x64 input, surface and native screenshots. A pure black
Win32 control reproduced the resize-dependent first row without
an emulator. [CRC replay](../etc/evidence/t594-s70-capture.md) corrects
the S69 DOS phase pairing and reproduces the pen difference. Kept
the failed observation and original gates. Reviewed scratch deletion
matched 210 files and 74,976,198 bytes. No product changes. S70 closed,
T594 open.

## S71 Dispatch and system management attribution

[Two instrumented x64 runs](../etc/evidence/t594-s71-dispatch.md)
matched per-opcode counts through 68,157,440 rounds. The excluded
release observation reproduced S70. Review selected instruction
recording and range invalidation for further work, without changing
execution or release artifacts. Cleared 279 reviewed scratch files
(44,328,820 bytes). S71 closed, T594 open.

## S72 Instruction byte recording

[Four scratch variants](../etc/evidence/t594-s72-record.md) passed
dual-width fixture and mixed workload differentials. Length alone
failed the crossing re-read control. Select the explicit range check
for S75 and verify its mixed x64 timing there. No production or release
changes. Reviewed 80 temporary files and removed 21,767,245 bytes.
S72 closed, T594 open.

## S73 Wide invalidation

[Range comparison](../etc/evidence/t594-s73-range.md) selected the
empty-set guard for S75. Both widths matched all context vectors.
Retain the routing contract. Removed 135 reviewed temporary files
(18,699,266 bytes). No production change. S73 closed, T594 open.

## S74 Primary prefix dispatch

[Paired CPU runs](../etc/evidence/t594-s74-prefix.md) found a wrapped
address counterexample and verified the revised guard on both widths.
Select split for S75 with an x86 omission check. Removed 99 reviewed
files (35,870,782 bytes). No production change. S74 closed, T594 open.

## S75 Integrated CPU reduction

[Joint review](../etc/evidence/t594-s75-joint.md) accepted the three
shared reductions in 15a09ac7d. Full cached dual-width builds,
sixteen deployments, 1,435 unit and 96 integration tests passed.
Both release observations passed. Retain two earlier private capture
failures separately. Reviewed and removed 1,399 temporary files
(257,442,380 bytes). S75 closed, T594 open.

## S76 Polling attribution

[Fixed-interval review](../etc/evidence/t594-s76-polling.md) accepted.
Eight isolated boot probes, 134 checkpoints each, both widths. Select
read-only route-mask reuse for S77. No production change. Reviewed and
removed 725 temporary files (164,684,985 bytes). S76 closed, T594 open.

## S77 Read-only route masks

[Dual-width differential review](../etc/evidence/t594-s77-routing.md)
selected guard for S80. Preserved partial claims and live queries.
Both widths matched 768,000 extended request groups. No release change.
Removed 116 scratch files (16,597,718 bytes). S77 closed, T594 open.

## S78 Raw registration scan

[Dual-width routing study](../etc/evidence/t594-s78-raw.md) selected the
raw mask on top of S77 for S80. Six matching differential traces.
Removed 31 temporary files (1,185,901 bytes). S78 closed, T594 open.

## S79 Machine deadline review

[RTC arithmetic](../etc/evidence/t594-s79-periodic.md) selected for S80.
Dual-width baseline and candidate passed the RTC contracts and calendar
checks with matching differential traces. Removed 23 scratch files
(1,154,439 bytes). S79 closed, T594 open.

## S80 Joint routing and RTC qualification

[Integrated results](../etc/evidence/t594-s80-joint.md) retain S77-S79.
All sixteen releases verified and 1,531 tests passed. The x64 fixed
workload slowdown did not repeat consistently. S80 closed, T594 open.

## S81 Cache probe attribution

[Route measurements](../etc/evidence/t594-s81-routes.md) matched 134
firmware checkpoints across widths. Only 553 whole-line checks against
55,809,349 preliminary device visits. Prioritize the preliminary scan.
All 108 isolated cases passed. Removed 216 scratch files (50,629,266
bytes). S81 closed, T594 open. S80 releases retained.

## S82 Raw overlap proof

[Dual-width evidence](../etc/evidence/t594-s82-raw.md) shows at least
32,322,521 fewer device entry checks in pre-DOS fill probes. All 16
artifacts and 1,531 tests verified. Supplemental x86 observation passed
after an interrupted run. Cleaned 534 files (89,937,315 bytes).
S82 closed, T594 open.

## S83 Polling and retirement attribution

[Dual-width research](../etc/evidence/t594-s83-polling.md) separated port
dispatch, target preview and retirement. All 380 case executions matched
the ten reference rows. Select SX idle bus work first and 386 preview
second. Removed 57 scratch files (17,310,845 bytes). S83 closed, T594
open. Retain S82 releases and the separate S67 controller issue.

## S84 Idle bus selection

[Both widths](../etc/evidence/t594-s84-idle.md) matched 219,520 differential
cases each and all 134 PC110 checkpoints. Select the two guards for S86.
Cleaned 937 files (183,152,206 bytes). S84 closed, T594 open.
S82 artifacts remain unchanged.

## S85 Lexical preview selection

[Preview audit](../etc/evidence/t594-s85-preview.md) selected the reduced
copy for S86. Each width passed 42 fixtures and matched 393,216 inputs.
Cleaned 134 files (73,674,666 bytes). S85 closed, T594 open.
S82 artifacts remain unchanged.

## S86 Joint CPU delivery

[Qualification](../etc/evidence/t594-s86-joint.md) integrates S84 and S85
in 8e9ddf12f. Verified all sixteen releases and 1,531 test results after
rerunning x86 integration for a MyNES native Window timeout. Retained
the initial failure and interrupted supplemental probe. Startup samples
vary on identical binaries. Cleaned 1,426 files (258,086,102 bytes).
S86 closed, T594 open.

## S87 Pending retirement costs

[Probe and disassembly evidence](../etc/evidence/t594-s87-retirement.md)
covers 900 fixed-work cases and 1,024 state comparisons per width.
Select the wait-only clear. Keep the second Machine control boundary.
Removed 83 scratch files (15,587,510 bytes). S86 releases unchanged.
S87 closed, T594 open.

## S88 Firmware scheduler attribution

[Ten launches](../etc/evidence/t594-s88-scheduler.md) matched the 134
pre-DOS checkpoints. Controller comparison matched 32,928 input cases
per arm and width. Carry the compact 8042 timers and idle serial guard
with S87 wait into S89. Removed 670 temporary files (149,364,267 bytes).
S88 closed, T594 open. S86 releases retained.

## S89 Wait and controller delivery

[Dual-width delivery](../etc/evidence/t594-s89-controller.md) integrates
S87 and S88 in ec7a78332. All 1,531 tests passed on the first run.
Verified sixteen EXEs and both PC110 calibration frames. Removed 196
temporary files (30,691,119 bytes). S89 closed, T594 open.

## S90 MyOB300 pointer travel

[Measurements](../etc/evidence/t594-s90-pointer.md) distinguish first
corner arrival from the original trail. Select 8 / 5 for S91. Twelve
complete observations and two incomplete attempts. Cleaned 1,536 files
(549,691,423 bytes). S90 closed, T594 open. S89 products unchanged.

## S91 MyOB300 OEM motion

[Calibrated input](../etc/evidence/t594-s91-motion.md) in c5e829126.
Published the verified pair in d86294c33. Both final Windows desktop
checks passed after two incomplete x64 attempts. Cleaned 801 temporary
files (366,889,535 bytes). S91 closed, T594 open.

## S92 OmniBook mouse research

The owner found S91 too sensitive. [Timing and HP parts review](../etc/evidence/t594-s92-input.md)
separates mechanical travel from host gain. No executable changes.
Cleaned 121 temporary files (39,680,650 bytes). S92 research closed,
T594 open for corrected input mapping.

## S93 MyOB300 finite travel

[Seven private x64 desktop runs](../etc/evidence/t594-s93-travel.md)
separated count delivery from OEM calibration. Rejected the prototype
after the reversal check. S91 remains empirical. No release change.
Removed 1,025 temporary files (314,032,586 bytes). Research closed,
T594 open.

## S94 MyOB300 OEM calibration

[Driver and live calibration check](../etc/evidence/t594-s94-mouse.md)
matched 422 consecutive transitions. Edge clipping explained the
observed reversal. No release change. Removed 140 temporary files
(40,625,201 bytes). S94 research closed, T594 open.

## S95 MyOB300 virtual arm

[OEM projection and tests](../etc/evidence/t594-s95-arm.md) in dc905e6cb.
Both widths passed board and data checks, private Windows movement
and independent release boot checks. Published MyOB300 in 492a526a3.
Removed 1,136 temporary files (288,227,727 bytes). S95 closed under
standing approval. T594 remains open.

## S96 Idle board dispatch and HP mouse evidence

[Review](../etc/evidence/t594-s96-idle.md) in c6c9e713f. Fixed the
desktop capture handoff. Four completed Windows runs shared 380 matching
blocks. Retain S95 motion delivery. Removed 358 temporary files
(188,359,752 bytes). S96 closed under standing approval. T594 remains open.

## S97 Configured disk service demand

[Probe and chip tests](../etc/evidence/t594-s97-hdc.md) in 36dd96884.
The idle path is material by frequency. Carry its private service split
into paired qualification. Removed 236 temporary files (86,134,613 bytes).
S97 closed under standing approval. T594 remains open.

## S98 Disk dispatch comparison

[Paired Windows and isolated costs](../etc/evidence/t594-s98-hdc.md)
in 9729e0ad3. Select the service split. No repeatable x86 boot penalty
in the controlled pair. Cleaned 501 files (229,667,065 bytes).
S98 closed under standing approval. T594 remains open.

## S99 HDC service delivery

[Release qualification](../etc/evidence/t594-s99-hdc.md). Shared b20fee1bb,
PC dd9897121, MyNES 90046c97a, MyRaidenII 4bf307595. All sixteen verified.
Both widths passed 1,435 unit and 96 integration tests combined. Removed
158 temporary files (72,744,322 bytes). S99 closed under standing approval.
T594 remains open.

## S100 First free-space query

[Order reversal](../etc/evidence/t594-s100-dos.md) in 429cefd2c. The
first free-space query reproduces the delay without listing files.
Six boots, original inputs unchanged. Cleaned 61 files (11,089,391 bytes).
S100 closed under standing approval. T594 remains open.

## S101 Cold query attribution

[CPU and disk demand](../etc/evidence/t594-s101-query.md) in 3213e9eb9.
Both hosts measured 3,126,485 cold and 2,145 warm refreshes. Select
sequential fetch analysis. Cleaned 58 files (25,102,145 bytes).
S101 closed under standing approval. T594 remains open.

## S102 Conditional decode

[Private comparison](../etc/evidence/t594-s102-conditions.md) in 42b9ca120.
Both host code sections matched within width. Select the 389-line reduction
for qualification without a speed claim. Cleaned 84 files (70,922,235 bytes).
S102 closed under standing approval. T594 remains open.

## S103 Conditional decoder delivery

[Qualification](../etc/evidence/t594-s103-conditions.md). Shared eac46575f,
PC 8a53d3a0a, MyNES 09ab66fc6, MyRaidenII 7028e3f57. All sixteen code
sections matched prior releases. Passed 1435 unit and 96 integration
including ten recovered Node launches. Cleaned 38 files (1,777,417 bytes).
S103 closed under standing approval. T594 remains open.

## S104 Sequential advance

[CPU study](../etc/evidence/t594-s104-advance.md) in 8da5355d6. Select E
for integrated qualification. Matched both widths on the boundary fixture
and fixed loops. No release speed claim. Cleaned 88 files (37,209,671 bytes).
S104 closed under standing approval. T594 remains open.

## S105 Sequential advance delivery

[Release checks](../etc/evidence/t594-s105-advance.md). Shared 06c0fc4ba,
PC 9bb6f7579, MyNES 299228bb1, MyRaidenII bf669b809. Passed 1435 unit
and 96 integration tests. Cleaned 65 files (8,655,542 bytes).
S105 closed under standing approval. T594 remains open.

## S106 Three DOS setup paths

[Startup study](../etc/evidence/t594-s106-setup.md) on 27bf71ffa.
IBM installer footers seen on both widths. DeskPro reached the body
prompt only. Neither a working Enter transition nor native Window
behavior is certified. Keep the 24-row snapshot and keyboard findings
open. Prioritize shared timer I/O and memory polling in separate
fixed-work experiments. No production or asset changes. Cleaned
118 files (106,888,333 bytes). S106 research closed under standing
approval. T594 remains open.

## S107 PIT observation cost

[Study](../etc/evidence/t594-s107-pit.md) selected B on both widths.
No release change. Cleaned 12 files (458,162 bytes). S107 closed
under standing approval. T594 remains open.

## S108 PIT deadline delivery

[Release evidence](../etc/evidence/t594-s108-pit.md). Shared 2b84dbccd,
PC 61caa94af, MyNES e3722b155, MyRaidenII fa1835204. Both widths
passed all 1435 unit and 96 integration cases. DeskPro Turbo x64
body prompt observed at 60172 ms versus 63484 ms in one pair.
Cleaned 35 files (4,053,402 bytes). S108 closed under standing
approval. T594 remains open.

## S109 Standard setup timing

[Study](../etc/evidence/t594-s109-stable.md) records 20 standard-speed
launches. DeskPro improved on x64 and slowed on x86. My5170 x86 also
slowed. Only My5160 confirmed the next page after Enter. Cleaned 78
scratch files (32,678,324 bytes). S109 closed as research under
standing approval. T594 remains open.

## S110 Standard startup attribution

[Audit](../etc/evidence/t594-s110-phases.md) verified twelve release
hashes and isolated an early DeskPro x86 cost in both orders. Linked
placement changed, causality open. Cleaned three files (1,648,696 bytes).
Research closed under standing approval. T594 remains open.

## S111 PIT placement experiment

[Study](../etc/evidence/t594-s111-placement.md) matched all chip outcomes.
Both x86 placements retained the local latch benefit. No direct boot
attribution or production padding. Cleaned 18 files (489,370 bytes).
Research closed under standing approval. T594 remains open.

## S112 Matched firmware work

[Study](../etc/evidence/t594-s112-firmware.md) matched all 25 checkpoints
across 30 complete standard-speed traces. No confirmed PIT regression
in this prefix. Selected the range and page reductions for S113.
Cleaned 158 scratch files (62,362,676 bytes). Research closed under
standing approval. T594 remains open.

## S113 External wait lookup delivery

[Delivery](../etc/evidence/t594-s113-wait.md) and [hashes](../etc/evidence/t594-s113-wait.json)
cover d3ed402fd, 16 published executables, 1,435 unit and 96 integration
passes with no skips. The coordinator checked the packet, sequence,
source diff, references, matrix and release identities against the
receipts. No change to the product queue, speed policy or public API.
Preserved all non-EXE assets. After both workers exited, previewed and
removed 36 scratch files (884,997 bytes). S113 closed under standing
approval. T594 remains open for the S114 wait-service study.

## S114 External wait service attribution

[Study](../etc/evidence/t594-s114-service.md) and [cycles](../etc/evidence/t594-s114-service.json)
cover 18 standard-speed runs with matching S112 checkpoints. Reviewed
the packet, timing methodology, guest trajectory, callback boundaries,
assets and scope. No production or deployment changes. After workers
exited, previewed and removed 78 files (52,302,087 bytes). Research
closed under standing approval. S115 takes the scheduler reductions.

## S115 Idle arbitration

[Delivery](../etc/evidence/t594-s115-idle.md) and [receipts](../etc/evidence/t594-s115-idle.json)
cover the packet, actual diff, 12 matched non-PGO trajectories and
12 published launches at standard speed. Reviewed observation and
grant ordering, manifests, 16 deployments, 1,435 unit and 96 integration
passes without skips. Preserved other assets. Previewed and removed
138 scratch files (70,364,620 bytes) after workers exited. S115 closed
under standing approval. T594 remains open for Setup readiness.

## S116 - Setup input readiness

[Attribution](../etc/evidence/t594-s116-setup.md) and [trace summaries](../etc/evidence/t594-s116-setup.json)
record the standard-speed x64 comparison and diagnostic-only changes.
Reviewed controller reply gating, output precedence and ring consumption.
Verified media and worker exit, previewed and removed 80 scratch files
(64,236,958 bytes). S116 closed under standing approval. T594 remains
open for production corrections and performance work.

## S117 - AT keyboard identification

[Review](../etc/evidence/t594-s117-replies.md) and [receipts](../etc/evidence/t594-s117-replies.json)
cover 8042 output priority, My5170 timed replies and both test corrections.
Both widths reached defaults with one Enter on each published AT product
under study. Reviewed 16 deployments, 1,435 unit and 96 integration passes
without skips and unchanged non-EXE assets. After worker exit, previewed
and removed 98 temporary files (20,487,653 bytes). S117 closed under
standing approval. T594 remains open for S118 and performance work.

## S118 - Inhibited keyboard input

[Review](../etc/evidence/t594-s118-inhibit.md) and [receipts](../etc/evidence/t594-s118-inhibit.json)
cover the IBM AT keyboard contract, removal of duplicate observation,
dual-width chip and board tests and four single-tap Setup checks.
Reviewed 16 deliveries and preserved non-EXE assets. 1,435 unit and 96
integration passes without skips. Previewed and cleared 107 scratch
files (20,709,432 bytes) following worker exit. S118 closed under standing
approval. T594 remains open for S119.

## S119 - IBM polling paths

[Study](../etc/evidence/t594-s119-poll.md) and [receipts](../etc/evidence/t594-s119-poll.json).
Reviewed six non-PGO variants on both widths, 72 focused passes and
identical guest outcomes. Selected the short branch simplification for
S120, rejected the parity variant. Previewed and cleared 91 files
(33,366,270 bytes) after worker exit. No production or asset changes.
S119 closed under standing approval. T594 remains open.

## S120 - Checked short branches

[Review](../etc/evidence/t594-s120-loop.md) and [receipts](../etc/evidence/t594-s120-loop.json).
Integrated S119 B. Verified non-PGO fixed work, both regenerated profiles,
all 16 released identities, 1,435 unit and 96 integration passes without
skips. All twelve standard-speed Setup runs accepted one Enter. Reviewed
actual changes and retained non-EXE assets. Previewed and removed 114
scratch files (28,256,937 bytes) after worker exit. S120 closed under
standing approval. T594 remains open.

## S121 - DeskPro stage attribution

[Review](../etc/evidence/t594-s121-phases.md) and [receipts](../etc/evidence/t594-s121-phases.json).
Separated memory diagnostics and timer work before and after boot.
Selected the board-only PIT simplification for S122. No product edits.
Verified private copies, process exit and clean preview, then removed
101 files (67,413,899 bytes). S121 closed under standing approval.
T594 remains open.

## S122 - Deliver elapsed PIT clocks

[Review](../etc/evidence/t594-s122-pit.md) and [receipts](../etc/evidence/t594-s122-pit.json).
Approved structural simplification under the standing incremental policy.
Serial DeskPro x86 timings worsened. Crossed concurrent runs and the
layout control did not show the same effect. No stable speedup claimed.
Verified 16 artifacts, 1,435 unit and 96 integration passes without skips,
23 standard-speed launches and unchanged non-EXE assets. After worker
exit previewed and removed 180 files (48,834,985 bytes). S122 closed.
T594 remains open.

## S123 - DeskPro stage attribution

[Review](../etc/evidence/t594-s123-phases.md) and [receipts](../etc/evidence/t594-s123-phases.json).
Matched both widths at boot entry and measured direct control work.
The early branch reduces unnecessary reads but shows no measured gain.
Carry the dispatch alternative and fixed-work check to S124.
Verified private copies, process exit and cleanup of
55 files (52,121,030 bytes). S123 closed under standing approval.
T594 remains open.

## S124 - Control timing ownership

[Review](../etc/evidence/t594-s124-control.md) and
[receipts](../etc/evidence/t594-s124-control.json). Shared 586b8caef
reduces control timing by 25 lines with unchanged formula contracts.
Full cached builds and 1,435 unit plus 96 integration cases passed.
Verified 16 releases and 16 standard-speed starts. DeskPro order
reversal limits performance claims. Verified process exit and removed
166 scratch files (78,646,870 bytes) after reviewed preview.
S124 closed under standing approval. T594 remains open.

## S125 - Retirement attribution

[Review](../etc/evidence/t594-s125-attribution.md) and
[receipts](../etc/evidence/t594-s125-attribution.json). CPU execution
and timing separated from board delivery. Select the EGA same-field
reduction for S126. No production edits or release in this research S.
Verified process exit, preview and removal of 94 files (55,392,641 bytes).
S125 closed under standing approval. T594 remains open.

## S126 - EGA field delivery

[Review](../etc/evidence/t594-s126-ega.md) and
[receipts](../etc/evidence/t594-s126-ega.json). Shared 7fcf188a1
matches S125. All 16 artifacts verified, 1,435 unit and 96 integration
cases passed. Reversed-order DeskPro Setup x64 mean down 14.0%,
x86 up 1.57%. Retain x86 variance in S127. Verified process exit,
preview and removal of 69 files (13,914,322 bytes).
S126 closed under standing approval. T594 remains open.

## S127 - Deadline attribution

[Review](../etc/evidence/t594-s127-deadlines.md) and
[receipts](../etc/evidence/t594-s127-deadlines.json). Identified
EGA deadline arithmetic and isolated x86 variability. No production
change. Checked subprocess exit, previewed and removed 61 files
(47,006,215 bytes). S127 closed under standing approval. T594 remains open.

## S128 - Bounded EGA deadlines

[Review](../etc/evidence/t594-s128-dots.md) and
[receipts](../etc/evidence/t594-s128-dots.json). Shared 1288531bc
matches normalized S127 arithmetic. All 16 artifacts verified, 1,435
unit and 96 integration cases passed. Setup results reversed with
order on both widths. No stable boot gain claimed. Verified process
exit, preview and removal of 81 files (15,354,311 bytes).
S128 closed under standing approval. T594 remains open.

## S129 - Boot variance and CPU timing dispatch

[Review](../etc/evidence/t594-s129-variance.md) and
[receipts](../etc/evidence/t594-s129-variance.json). Identified
concurrent boot variability and selected indexed string and port dispatch. No production
change. Checked subprocess exit, previewed and removed 77 files
(95,152,044 bytes). S129 closed under standing approval. T594 remains open.

## S130 - String and port timing

[Review](../etc/evidence/t594-s130-classification.md) and
[receipts](../etc/evidence/t594-s130-classification.json). Shared
bc0288b9e matches S129. All 16 artifacts verified, 1,435 unit
and 96 integration cases passed. Retained the smaller implementation.
Serial Setup averages increased despite the neutral to slightly lower
within-image preboot cycles. Carry attribution into S131. Verified
process exit, preview and removal of 101 files (59,563,951 bytes).
S130 closed under standing approval. T594 remains open.

## S131 - Standard-speed release attribution

[Attribution](../etc/evidence/t594-s131-release.md) and
[receipts](../etc/evidence/t594-s131-release.json). Sixteen serial
release runs and two instrumented DeskPro boots. Confirmed x64 DeskPro
slowdown and changed linked timing paths. Causality remains open.
No production edits. Verified task exit, previewed and removed 93
files (73,576,767 bytes). S131 closed under standing approval. T594 remains open.

## S132 - Port timing and layout

[Review](../etc/evidence/t594-s132-layout.md) and
[receipts](../etc/evidence/t594-s132-layout.json). Selected the smaller
port path after dual-width layout controls and evaluator comparisons.
Checked task exit, previewed and removed 74 files (48,922,227 bytes).
No production changes. S132 closed under standing approval. T594 remains open.

## S133 - Scalar port timing

[Review](../etc/evidence/t594-s133-port.md) and
[receipts](../etc/evidence/t594-s133-port.json). Shared
90a5984e3 matches S132. All 16 artifacts verified, 1,435 unit
and 96 integration cases passed. Retained the smaller implementation.
Serial Setup differences reversed by order. Verified task exit,
preview and removal of 66 files (15,847,631 bytes).
S133 closed under standing approval. T594 remains open.

## S134 - Shared execution costs

[Review](../etc/evidence/t594-s134-service.md) and
[receipts](../etc/evidence/t594-s134-service.json). Selected PIT channel eligibility and zero RTC call elimination after
fixed-work tests. Compared S130 and S133 standard-speed Setup.
Checked task exit, previewed and removed 173 files (67,121,116 bytes).
No production changes. S134 closed under standing approval. T594 remains open.

## S135 - PIT and RTC service

[Review](../etc/evidence/t594-s135-timers.md) and
[receipts](../etc/evidence/t594-s135-timers.json). Shared
9f06cade9 matches S134. All 16 artifacts verified, 1,435 unit
and 96 integration cases passed. The x86 DeskPro startup
regression repeated in reverse order. Preserve the phase breakdown for
S136. Verified task exit, preview and removal of 91 files (26,367,885 bytes).
S135 closed under standing approval. T594 remains open.

## S136 - DeskPro fixed-work attribution

[Review](../etc/evidence/t594-s136-attribution.md) and
[receipts](../etc/evidence/t594-s136-attribution.json). Matched non-PGO work and
independent placement controls did not reproduce the release regression.
Two extended probe failures explicitly transferred to S137 with the exact
executable and reproduction inputs, excluding media. Verified task exit,
previewed and removed 110 S136 files (55,500,504 bytes).
No production changes. S136 closed under standing approval. T594 remains open.

## S137 - DeskPro observation failure

[Review](../etc/evidence/t594-s137-observer.md) and
[receipts](../etc/evidence/t594-s137-observer.json). Located a test reader store beyond the
old 640 by 350 contract. Transfer the repair to S138. Checked task exit,
previewed and removed 43 files (46,957,232 bytes).
No production changes. S137 closed under standing approval. T594 remains open.

## S138 - Test display capacity

[Review](../etc/evidence/t594-s138-display.md) and
[receipts](../etc/evidence/t594-s138-display.json). Shared af4e1868e fixes
the S137 reader. All 1,435 unit and 96 integration cases passed. Both
DeskPro observer paths agreed on 888 blocks. Retain S135 binaries.
Verified task exit and preview, removed 65 files (45,268,118 bytes).
No production changes. S138 closed under standing approval. T594 remains open.

## S139 - Deadline selection costs

[Review](../etc/evidence/t594-s139-deadlines.md) and
[receipts](../etc/evidence/t594-s139-deadlines.json). Selected EGA geometry at mode updates after checking each read against the original formula. No global deadline cache.
Checked task exit, previewed and removed 51 files (47,607,634 bytes).
No production changes. S139 closed under standing approval. T594 remains open.

## S140 - EGA geometry delivery

[Review](../etc/evidence/t594-s140-geometry.md) and
[receipts](../etc/evidence/t594-s140-geometry.json). Shared
7135dea3d matches S139. All 16 artifacts verified, 1,435 unit
and 96 integration cases passed. DeskPro x64 stable Setup time decreased in
both orders. My5170 x64 differed by placement and test window.
Keep the slower results for S141. Verified task exit, preview and
removal of 192 files (94,440,455 bytes).
S140 closed under standing approval. T594 remains open.

## S141 - Scheduler interaction budget

[Review](../etc/evidence/t594-s141-interactions.md) and
[receipts](../etc/evidence/t594-s141-interactions.json). Rechecked My5170 across interleaved placements. Verified the Board DMA idle reduction on both widths.
Checked task exit, previewed and removed 75 files (58,596,257 bytes).
No production changes. S141 closed under standing approval. T594 remains open.

## S142 - Idle DMA cascade observations

[Review](../etc/evidence/t594-s142-dma.md) and
[receipts](../etc/evidence/t594-s142-dma.json). Shared c8af9a4ff
matches S141. Matched worker cycles decreased on both widths.
Mixed release timings including both DeskPro orders. No general
wall-time claim. All 16 EXEs verified, 1,435 unit and 96 integration
cases passed. Verified task exit, preview and removal of 142 files
(74,956,199 bytes). S142 closed under standing approval. T594 open.

## S143 - Keyboard interaction costs

[Research](../etc/evidence/t594-s143-keyboard.md) and
[measurements](../etc/evidence/t594-s143-keyboard.json) at fff206b2e.
Select direct live keyboard signals for S144. The existing controller
contract and idle checks passed in the private comparisons on both
widths. The compact experiment omitted LED reporting and is excluded.
No shipping change or full release. Verified task exit, preview and
removal of 55 files (1,367,710 bytes). S143 closed. T594 open.

## S144 - Live keyboard signals

[Review](../etc/evidence/t594-s144-keyboard.md) and
[receipts](../etc/evidence/t594-s144-keyboard.json). Shared abf83247b
removes the duplicate endpoint conversion. Same sampled guest work on
both widths. Initial My5170 x64 slowdown did not persist across controls.
Track that variation in S145. No universal startup gain. All 16 EXEs
verified, 1,435 unit and 96 integration cases passed. Verified task exit,
preview and removal of 351 files (147,772,216 bytes).
S144 closed under standing approval. T594 open.

## S145 - Scheduler interaction study

[Research](../etc/evidence/t594-s145-scheduler.md) and
[measurements](../etc/evidence/t594-s145-scheduler.json) at 5a43d41b4.
Select refresh grant timing for S146. My5170 reached Setup with
17.8% fewer scheduler slices through the fixed checkpoint in private
copies. Eight lean runs agreed through the boot sector. No shipping
change or release claim. Verified task exit, preview and removal
of 103 files (15,080,803 bytes). S145 closed. T594 open.

## S146 - Refresh ownership and execution

[Review](../etc/evidence/t594-s146-refresh.md) and
[receipts](../etc/evidence/t594-s146-refresh.json). Shared 704e2a95f,
DeskPro fda30b1ba. Both widths passed 1,435 unit and 96 integration
cases combined. All twelve standard-speed Setup runs reached the
welcome and defaults screens. Published and verified b732ce889,
cac0a8b1c and f5081d9c7. Verified exit and previewed then removed
138 files (27,573,429 bytes). Automatic acceptance under standing
owner approval. S146 closed, T594 open.

## S147 - DeskPro CPU and bus costs

[Study](../etc/evidence/t594-s147-bus.md) and
[measurements](../etc/evidence/t594-s147-bus.json) against 58f918488.
Dual-width standard-speed boot checkpoints agreed. The private page
trial avoided 16,291,005 general read resolutions. x86 thread cycles
remained flat. Select page routing for S148 and retain live arbitration
queries. No production or artifact change. Verified task exit and
cleanup of 129 files (59,986,058 bytes). S147 closed. T594 open.

## S148 - Page-local device read routing

[Analysis](../etc/evidence/t594-s148-pages.md) and
[receipts](../etc/evidence/t594-s148-pages.json). Shared 6b51c670e.
Removed 16,291,005 full resolutions in the DeskPro boot probe at
matched progress. See evidence for x86 variability. Both widths
passed 1,435 unit and 96 integration cases combined. All eighteen
standard-speed Setup observations reached welcome and defaults.
Published 5cd6057a5, ee812ed7b and 47cde4e9b. Verified exit and
previewed then removed 200 files (83,477,592 bytes). Automatic
acceptance under standing owner approval. S148 closed, T594 open.

## S149 - Intel execution timing data flow

[Study](../etc/evidence/t594-s149-costs.md) and
[measurements](../etc/evidence/t594-s149-costs.json) against 8715b8237.
Dual-width standard-speed firmware runs matched. Select the primary
fusion after 552,960 differential records per width. The DeskPro
preview cost deserves separate analysis. No production or artifact
change. Verified job exit and cleanup of 159 files (118,778,347 bytes).
S149 closed. T594 open.

## S150 - Legacy arithmetic timing fusion

[Analysis](../etc/evidence/t594-s150-primary.md) and
[receipts](../etc/evidence/t594-s150-primary.json). Shared 323775141.
Eliminated the redundant legacy evaluator. The final 552,960 timing
records per width match S149's baseline digest. Both widths
passed 1,435 unit and 96 integration cases combined. All twelve
standard-speed Setup observations reached welcome and defaults.
Published 28c47282d, 58a12936b and 18be3e2a4. Verified exit and
previewed then removed 99 files (21,785,549 bytes). Automatic
acceptance under standing owner approval. S150 closed, T594 open.

## S151 - Control transfer preview

[Study](../etc/evidence/t594-s151-preview.md) and
[measurements](../etc/evidence/t594-s151-preview.json) against eef0d7b1e.
Dual-width standard-speed firmware runs matched. Select the flat
retained-byte trial after 688,128 differential cases per width.
Keep true refills and independently check release cost. No production or artifact
change. Verified job exit and cleanup of 242 files (144,146,544 bytes).
S151 closed. T594 open.

## S152 - Retained instruction preview

[Analysis](../etc/evidence/t594-s152-preview.md) and
[receipts](../etc/evidence/t594-s152-preview.json). Shared fa7f8e3db.
Both widths passed 1,435 units combined. Owner revised scope in
4d64b0dbb. All 48 x64 integrations passed. Six standard-speed x64
pairs reached matching endpoints. Published 9d0706014, ed4727121 and
e79b58f84. Verified job exit and removed 127 files (31,787,549 bytes).
Automatic acceptance under standing approval. S152 closed, T594 open.

## S153 - Video interrupt level study

[Fixed work](../etc/evidence/t594-s153-level.md) and
[receipts](../etc/evidence/t594-s153-level.json). Select current level
delivery, reject edge-only reporting. No production change. Private
jobs exited and cleanup removed 8 files, 1,028,464 bytes. S153 closed.

## S154 - Direct vertical interrupt delivery

[Analysis](../etc/evidence/t594-s154-level.md) and
[receipts](../etc/evidence/t594-s154-level.json). Shared 1d0006df0.
Six standard-speed x64 pairs reached their endpoints. OB300 first-row
capture difference preserved. Passed 1,435 units and 48 x64 integrations.
Published ea580eee7, d8c385a75 and 1fa674b89. Verified job exit and
removed 101 files (28,741,118 bytes). Automatic acceptance under
standing approval. S154 closed, T594 open.

## S155 - Combined ModR/M selection

[Analysis](../etc/evidence/t594-s155-modrm.md) and
[receipts](../etc/evidence/t594-s155-modrm.json). Select C for a
production trial after eight profile digests and eight existing tests.
No production or artifact change. S155 closed, T594 open.

## S156 - Decoder release decision

[Report](../etc/evidence/t594-s156-decoder.md) and
[receipts](../etc/evidence/t594-s156-decoder.json). Reject c9bc3afd7
after three DeskPro pairs. Trial passed 1,435 units and 48 x64 integrations.
Restored source in 01f3111af and all prior asset bytes. Both restored
widths passed nine focused cases each. Removed 183 temporary files
(56,721,099 bytes) after process exit. Standing automatic acceptance
of the investigation only. S156 closed, T594 open.

## S157 - Separate register and addressing cost

[Report](../etc/evidence/t594-s157-decoder.md) and
[receipts](../etc/evidence/t594-s157-decoder.json). Eight profile
digests match. Two instrumented and four uninstrumented DeskPro boots
reached Setup and defaults. Select register-only R for qualification.
Restored Ninja selection, removed 75 files (30,671,343 bytes).
Automatic acceptance. S157 closed, T594 open.

## S158 - ModR/M register selection

[Decision](../etc/evidence/t594-s158-registers.md) and
[receipts](../etc/evidence/t594-s158-registers.json). Retain Shared
32ab4ca36. Six standard x64 pairs. DeskPro reverse pair did not
repeat the S156 loss. Retain OB300 elapsed variation and the separate
observation failure. Passed 1,435 units and 48 x64 integrations.
Published 6219bfba4, 3f84da362 and 56fda6009. Removed 138 temporary
files (44,261,674 bytes) after job exit. Standing automatic acceptance
of structural change. S158 closed, T594 open.

## S159 - Guest pacing and host variability

[Decision](../etc/evidence/t594-s159-pacing.md) and
[receipts](../etc/evidence/t594-s159-pacing.json). Pinned scheduling
increased wall time in the observed release pairs. No pacing sleeps
measured. Select B for immediate release qualification after the
controlled display checks and the private OB300 runs. Retain the
incomplete helper run as a limitation. Removed 83 temporary files (29,274,664 bytes) after job exit.
No release change. S159 closed under standing approval, T594 open.

## S160 - Defer video stack work until capture

[Decision](../etc/evidence/t594-s160-display.md) and
[receipts](../etc/evidence/t594-s160-display.json). Retain 64d928b5a.
All six standard x64 pairs reached matching endpoints. Five shorter
times and one tie. Passed 1,435 units. First x64 integration 47/48
with a MyNES runtime event timeout, unchanged repeat 48/48.
Published 92007e38e, ba1006629 and cd071af81. Removed 99 temporary
files (27,548,096 bytes) after job exit. Standing automatic acceptance.
S160 closed, T594 open.

## S161 - Shared profiles

[Review](../etc/evidence/t594-s161-samples.md) and
[counts](../etc/evidence/t594-s161-samples.json). Observed 56,876
worker samples across six standard x64 releases. Isolate retained
preview and clock advance next. Removed 41 temporary files
(13,294,093 bytes) after job exit. No release changes. S161 closed
under standing approval, T594 open.

## S162 - Preview and clocks

[Decision](../etc/evidence/t594-s162-preview-clock.md) and
[trials](../etc/evidence/t594-s162-preview-clock.json). Retain current
preview. Select clock D after two million arithmetic checks and six
paired mixed-domain trials. Removed 66 temporary files (16,724,694
bytes) after job exit. No production change. S162 automatically
accepted and closed, T594 open.

## S163 - Simplify rational clock carry

[Decision](../etc/evidence/t594-s163-clock.md) and
[receipts](../etc/evidence/t594-s163-clock.json). Retain 362777e64.
All six standard x64 pairs reached matching endpoints. Fewer cycles
in four fixed replay layouts, mixed startup times. Passed 1,435 units
and 48 x64 integrations. Published 96ddc6dd7, a5b9c44b7 and 4182ba3b4.
Removed 161 temporary files (102,548,614 bytes) after job exit.
Standing automatic acceptance. S163 closed, T594 open.

## S164 - Windows Hypervisor Platform

[Evidence and proposed execution contract](../etc/evidence/t594-s164-whp.md).
The owner expanded the goal to hardware variants and comparisons with
Base, Soft and WHP ownership. Local x64 guest code passed real and
protected mode, x87, word OUT, halt, unmapped access and cancellation.
Frequent exits dominate the fixed arithmetic probe. No production changes
or App claims. All private processes exited. S164 closed, T594 open.

## S165 - Independent executor and run flow

[Evidence](../etc/evidence/t594-s165-executor.md) and
[receipts](../etc/evidence/t594-s165-executor.json). Retain 2d3df72df.
Software run complexity 116 to 112. Hardware executor passed real x64
integration. A private release ROM probe reached DOS with provisional
timing and internal board dependencies. Hardware products and comparison
remain open. Cached software releases a97ae77e2, a91089884 and bb644440f.
Passed 719 x64 units, 49 x64 integrations and 718 x86 units without skips.
Both strict matrices passed. Removed 79 private files (3,979,833 bytes) after process exit.
Standing automatic acceptance. S165 closed, T594 open.

## S166 - Port ownership

[Decision](../etc/evidence/t594-s166-ports.md) and
[receipts](../etc/evidence/t594-s166-ports.json). Retain be1af23fe.
Port helper complexity fell from 51 to 26 in aggregate. Matched all
32 x64 differential cases. The private WHP probe reached DOS using
the actual port callbacks. The first build exposed a stale outer
include check. Corrected the exact edge and confirmed both negative cases.
Both strict matrices passed. Passed 719 x64 units, 49 x64 integrations
and 718 x86 units without skips. Software releases c5f71b794, 1afa90a56 and
d7c4bb742. Removed 151 private files (15,464,263 bytes) after process exit.
Standing automatic acceptance. S166 closed, T594 open.

## S167 - Processor contracts and retirement

[Review](../etc/evidence/t594-s167-isolation.md) and
[receipts](../etc/evidence/t594-s167-isolation.json). Shared ae326c333,
NXVM 7d7f03c44. Isolated processor data, merged retirement publication
and external wait accounting. Matched 1,218 non-PGO x64 run records.
Both 124-unit isolation probes passed. Passed 719 x64 units, 49 x64
integrations and 718 x86 units with no skips. Software releases ba755d854,
0499309f9 and 31fad8c44. Removed 5,086,732 scratch bytes after exit.
S168 takes the coordinated package move and PGO paths before hardware
integration. Standing automatic acceptance. S167 closed, T594 open.

## S168 - Machine contracts and software package

[Review](../etc/evidence/t594-s168-packages.md) and
[receipts](../etc/evidence/t594-s168-packages.json). Shared d84e24ecc,
NXVM 8f415f69a and MyRaidenII 051b25634. Split Base and Soft, moved
VL82C420 to X86-NXVM. Both standalone pairs passed. Full qualification
passed 724 x64 units, 49 x64 integrations after rebuilding the default
test executable, and 723 x86 units. Software releases b16e34202,
6e8cb8d71 and 09bfda910. Removed 2,647,788 scratch bytes after exit.
S169 owns shared route storage and hardware execution boundaries.
Standing automatic acceptance. S168 closed, T594 open.

## S169 - Shared Machine and native execution boundary

Owner approved per-stage technical acceptance on 2026-12-14 and requested
execution through WHP integration. Final publication acceptance moves to
S173 within T594. The 23 release files and all six paired comparisons
remain mandatory. No other task or verification rule changes.

Coordinator review accepts P1 through P87 at a91692a21. See the
[interface audit](../etc/evidence/t594-s169-contract.md), [corrections](../etc/evidence/t594-s169-writeback.md)
and [receipts](../etc/evidence/t594-s169-writeback.json). From eac6113fc,
git diff --no-renames on src and test counts 261 paths, +11560/-12572,
net -1012 lines. Base owns shared Machine state and routing. Soft retains
modeled retirement. WHP owns the VP. Identical consumer objects link both
ways. Real VP, fault, lifecycle and admission tests passed. All eight P57
tree IDs match. Standalone 855, units 735 x64 and 730 x86, integrations
52 x64, zero skips. Sixteen software hashes verified. No WHP product
qualified. S170 receives AT, S171 five PCs, S172 matched measurements,
S173 V30 and publication. Retain the preview recipe through replacement.
S169 closed. T594 open.

## S170 - Default AT production integration

Owner authorized distinct host ISA and x87 compatibility profiles for
the six PCs, individually tested and disclosed. P1 dfbf2c5c8 and P2
b8cf4575c record admission and the decision. Coordinator review accepts
P3 c78ba7711 shared selection and bus waits, P4 e172d2498 PC integration,
P5 ad4b229e5 NXVM, P6 fa08acc2e MyNES and P7 a1597dbae MyRaidenII
artifacts and P8 53ba1698e [evidence](../etc/evidence/t594-s170-at.md).
Implementation since P2 across src, test, cmake and root CMake counts
41 paths, +492/-95, net +397. The additional composition, failure and
verification code serves both provider links. No frozen changes.
Default AT progressed from isolated probe to qualified DOS prompt,
input, lifecycle and deployment on both profiles. Exact requests still
fail on WHP. Carry the extra BIOS traffic into S172. Verified atomic push
and clean tree. Five PC rows remain S171. All six comparisons and the
V30 and 23-release gates remain open. S170 closed. T594 open.

## S171 - Two PC receivers

P1 0bf1e7d46 opened the former scope. Owner revision recorded by
Td S187 daa79ec3f and 297903355 supersedes the earlier six WHP rows,
V30 port and 23-file target. Only AT, MyOB300 and DSTN MyPC110 use WHP.
Coordinator review accepts Shared P2 1fae33840, NXVM P3 6797ecee4,
release P4 6ab6fa6b3, P5 bab5d3df3 and P6 27315155f, and P7
5f83895df [qualification](../etc/evidence/t594-s171-receivers.md).
Verified atomic push, clean tree, all 19 published blobs and unchanged
P57 trees. The 90 implementation paths add 3068 and remove 1024 lines.
Common management and poll accounting preserve consumer reuse. Soft
retains prescribed timing. Host ISA and x87 differ. Only PC110 opts
into strict reload and bounded polling. Its 3 ms limit does not cover
arbitrary host stalls. Keep the F12 test branch distinct from product
cold boot. S171 closed. T594 remains open for S172 and S173.

## S172 - Three paired comparisons

Coordinator review accepts P1 7d8fafb79, P2 89abff858, P3 fcb06ffb0,
P4 7831923e1, P5 41818ba78, P6 bf1e7fe2b, P7 f86cff8df and P8
6861fb68e. [Review and limits](../etc/evidence/t594-s172-review.md).
The four implementation paths added 130 and removed 16 lines, including
79 new test lines. The common AT BIOS waits for both PIO directions.
No controller or prescribed timing change. Both full unit suites,
integration, strict and deployment gates passed. Verified remote,
clean tree and eight frozen trees. The paired review reconciles
additional DOS requests and OB300 timestamps. Carry AT input delay,
PC110 startup costs, the Soft DIR miss and counter limits to T review.
S172 closed. T594 remains open for S173.

## S173 - Release and stage closure

On 2026-12-15 the owner accepted stage closure with the one-second
MyOB300 Soft target transferred intact to a [separate candidate](../states/QUEUE.md#myob300-soft-first-dir).
The original proposal requires this decision. First DIR measured
1500 ms x64 and 1953 ms x86. Both miss. No timing rule changed.

Coordinator review accepts MyRaidenII P1 fec27ab8c and P2 a2ad03cc8
and NXVM P3 ded181503. Reviewed the packet, implementation, caller
sweep, [lifetime evidence](../../myraidenii/etc/evidence/t594-s173-release.md),
[three comparisons](../etc/evidence/t594-s172-review.md) and
[release receipts](../etc/evidence/t594-s173-audit.md). The Board
retains resources on failed release. Both software V30 builds retain
the startup digest. All three hardware products passed the bounded
failure and lifecycle checks. Persistent failure still requires exit.
Only AT, MyOB300 and DSTN MyPC110 have WHP builds. Host ISA and x87
differ from Soft. PC110 alone opts into strict reload and bounded
polling. Retain the measured AT echo and PC110 startup regressions.

The eight fresh Release graphs across four PC configurations and two
widths yielded exactly the 19 published paths. Rechecked Git and disk
hashes, adjacent INIs and suite receipts. Both full unit suites
(736 and 730), 60 x64 integrations, 857 independent checks and strict
matrices passed. The 16 manifests matched and P57 stayed frozen.
The remote matched P3 and the tree was clean before this governance
change. No executable input changed. The release set remains current.

S173 closed. T594 stage closed. M5 remains open. No successor admitted.
