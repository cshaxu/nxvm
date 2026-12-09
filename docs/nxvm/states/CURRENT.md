# M5 T594 S7 - Exact memory routes and cumulative execution reductions

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue open T594 after accepted S6 closure in 62bd4d8cf. |
| Admission And Approval | Owner resumed this goal and requested continuation after S6. After P4 (8f0dfd357), the owner explicitly directed incremental integration of verified reductions without material regressions instead of retaining them as isolated candidates. One coordinator/executor session. Targets are Shared X86 Core and NXVM MyOB300, with NXVM, MyNES and MyRaidenII release receivers. |
| Objective | Retain exact System Card route coverage and release one combined batch of equivalent reductions in CPU timing observation, memory decode, guest clocks, idle storage/DMA and keyboard controller work. |
| Non-goals | No change to card decode, existing notifying route moves, prefetch behavior, instruction or board timing, pacing, guest assets, or other App source. No additional memory resolver, callback-result cache, executor, scheduler or device state machine. |
| Reference Baseline | Release 6050af371 and closure 62bd4d8cf. The cumulative follow-up compares with P4 release 8f0dfd357. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md) S7 and [route coverage review](../etc/evidence/t594-s7-route-coverage.md). [S6 receiving](../etc/evidence/t594-s6-receiving-results.json) remains the release comparison baseline. |
| Files And ABI Surface | X86 Core memory range interface and MyOB300 card, board and product composition. Estimated production +165/-65 across ten files, one exported Shared range reindex operation and existing App-local wiring adaptations. The follow-up changes Shared X86 Core and X86 NXVM, existing Core/X86 NXVM and MyPC110 tests, and four manifests. The CPU diagnostic descriptor gains one opt-out for supplemental formula details; standalone CPU callers and attached observers retain full observation. The warm ROM batch adds one optional CPU bus capability in Shared X86 Core, with no new persistent state. It reuses the ranked page proof and preserves the original per-lane result when the capability declines. The retirement snapshot batch adds an independent opt-out to the existing diagnostic descriptor. Only the fault-only Machine binding uses it; physical timing, attached observers and standalone callers retain completed snapshots. The port traversal batch changes only the private Core port dispatcher and its existing registration fixture. The native string follow-up changes only the six existing forms of MOVS, STOS and LODS within the CPU implementation. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared execution, architecture, coding and document rules, NXVM architecture, layout, roadmap and source policy. |
| Verification | For each candidate batch, run the modified component and its inward dependency unit suites, reusing passing results from identical inputs. Use a representative downstream product test that exercises the changed contract. Add receivers only for distinct affected paths. Compare matching Release builds with PGO disabled. For the selected release batch, run full cached dual-width unit and integration qualification once and publish sixteen EXEs. Match firmware trace and real DOS boot, DIR, input and pause. Retest callback ownership, clock phase, interrupt and retirement observations, keyboard/DMA deadlines, and peer x86 receivers with the combined binaries. |
| Expected Markers | Prefetched bytes remain valid under the metadata-only path; explicit notifying moves retain their previous behavior. Equal fixed-work results and exact guest ticks. T594 retains boot 60 s x64/90 s x86, DIR 1 s, input 250 ms and pause 1 s. |
| Asset Needs | Stable Ninja and ccache, read-only original inputs and disposable copies. Hidden jobs under build/t594-s7, -j8 build, probe <=300 s, build/test <=3600 s, no progress <=600 s, temporary files <=4 GiB. |
| Reporting Requirements | Record actual deltas, the single resolver and register owner, controlled performance evidence and limits, exact coverage and sixteen artifact identities. |
| Stop Conditions | Callback priority, ownership, prefetch, rollback, or unrelated receiver regression requires diagnosis before release. |
| Exit Criteria | Dual-width regression and verification complete, sixteen coherent deployments, reviewed diff and clean push. Acceptance closes S7 independently of the original T594 latency target. |
| Original Owner Request | Continue optimizing generic x86 execution. Integrate verified simplifications incrementally when there is no material regression. Treat DIR as a receiving check. |
| Similar-Issue Sweep | Verify raw and decoded coverage, route and plain-memory invalidation, stable precedence, contiguous claims, runtime map transitions and installation rollback. |

The initial S7 P4 delivery passed receiving before the owner directed the cumulative follow-up. Both widths passed 717 unit and 48 integration
tests. All sixteen deployments and equal fixed firmware checkpoints were
verified. Paired S7 DOS runs reached DIR-to-prompt in 2.901 s on x64 and
3.893 s on x86. Boot, input and pause met their budgets. The original 1 s
DIR budget remains open. [Receiving results](../etc/evidence/t594-s7-receiving-results.json).

The cumulative follow-up passed 717 unit tests and 48 integration tests
on each architecture. All sixteen final release identities match. Against
P4 in paired DOS runs, first DIR falls from 2.950 to 2.784 s on x64 and
3.829 to 3.771 s on x86. Guest retirement counts match within each pair.
The one-second target remains open. S7 awaits owner review of the
[cumulative follow-up](../etc/evidence/t594-s7-cumulative-reductions.md).

The subsequent no-PGO split comparison selects one MyOB300-only change:
reuse exact legacy System Card route coverage for query and discarded-write
admission. The byte-transfer path and the bounded high aperture remain in
the card. The standalone page-fragment patch is superseded. This changes
one existing App source file (+6/-2); there is no new API or persisted
state. The dual-width board and guest runs passed, followed by 717 unit
tests and 48 integration tests on each width. All sixteen final executable
hashes, versions and PE widths were verified. The first DIR still takes
2.789 s on x64 and 3.914 s on x86 against the one-second goal. See the
[release receipt](../etc/evidence/t594-s7-card-exact-release-results.json)
and [candidate disposition](../etc/evidence/t594-candidate-disposition.md).

The EGA narrow raster advance uses an exact 32-bit dividend when it fits
and retains the wide path for larger advances. It adds no shared state or
API. Matching default NXVM firmware runs before PGO preserved two million
retirements, guest ticks and display state. x86 elapsed time fell from 2.328
to 2.253 s, and x64 was effectively unchanged. All sixteen deployment
identities and both complete unit/integration inventories were verified.
The x64 unit aggregate needed a four-test continuation after its outer
deadline. No individual test failed or was skipped. See the
[EGA release receipt](../etc/evidence/t594-s7-ega-narrow-release-results.json).
The original MyOB300 1 s DIR target is still open.

The next verification selects only the private PIT count ownership cleanup
after matched Release comparisons with PGO disabled. `remaining[]` owns the
running count and the existing read and latch paths encode it as needed.
The scope is `pit825x/pit.c`, its private header, the X86 NXVM manifest and
the sixteen product receivers. No public contract, timing formula, guest
asset, or test inventory changes. The split comparison excludes the larger
Core batch from publication. The [candidate disposition](../etc/evidence/t594-candidate-disposition.md)
records the selected change and both host comparisons. PGO applies to the
subsequent release qualification only.

PIT release qualification passed all 717 unit and 48 integration tests on
each host width. The x64 aggregate reached its outer deadline after 715
passes and the two remaining tests passed on continuation. No individual
test failed or was skipped. Verified all sixteen deployed versions, PE
widths and hashes. See the [PIT release receipt](../etc/evidence/t594-s7-pit-count-owner-release-results.json).

The subsequent frozen candidate is the private CPU access-timing counter
group, with matching reference changes in six existing X86 Core tests.
The group owns initialization and nested entry save/restore, with no public
API or timing formula change. The same candidate passed the no-PGO fixed
checkpoint and representative dual-width DOS receiving. The combined CPU
and Machine experiments stay outside this release. See the [split comparisons](../etc/evidence/t594-candidate-disposition.md).
Qualify the selected source once with the existing sixteen-artifact release
and full dual-width tests. Train the release profiles only after the no-PGO
source decision.

The CPU counter owner passed full release qualification after retraining
the existing GCC profiles in both stable Ninja trees. Both widths passed
717 unit and 48 integration tests. The x64 aggregate stopped at its outer
deadline after 713 passes and the remaining four passed on continuation.
No individual test failed or was skipped. All sixteen deployed versions,
PE widths and hashes were verified. See the [CPU counter release receipt](../etc/evidence/t594-s7-cpu-access-owner-release-results.json).
The exact-binary PGO recheck reached first DIR in 2.650–2.680 s on x64
and 3.957 s on x86. This follows an adverse initial pair, which is
retained in the receipt. Neither width meets the original one-second
target. S7 remains open for acceptance.

The next frozen release candidate computes the same instruction-fetch end once
in X86 Core CPU. The existing decode limits and fault behavior are preserved.
Five targeted tests pass on both host widths. Exact firmware checkpoints and
representative MyOB300 DOS comparisons were completed with PGO disabled.
The [comparison](../etc/evidence/t594-candidate-disposition.md#compute-the-instruction-fetch-end-once)
records the small x86 cycle increase in the single DOS pair and the reduced
fixed-work CPU time on both widths. Qualify sixteen artifacts and both
full test inventories once for this selected source. The first DIR target
remains open.

The saved no-PGO comparisons reused CPU members across a private layout
change. Treat those benchmark measurements as provisional. Use a consistent
CPU archive rebuilt from the current headers for source selection. The
normal Ninja release build tracks the header dependencies and has its own
qualification evidence.

The frozen release passed all 717 unit and 48 integration tests per host
width. The x86 link interruption was recovered in the same Ninja tree.
All sixteen artifact identities, PE widths, versions and hashes were
verified.

The reversed x86 no-PGO pair confirms the fetch-bounds change for release.
Cold boot changes from 53.879 s to 51.580 s, first DIR from 4.065 s to
3.857 s, and worker cycles per retired instruction from 2252.67 to
2249.58. The first pair's 4.36% cycle increase does not repeat. The
other candidates remain outside this release.

The separate PGO receiving check passed the fixed firmware checkpoint and
completed cold boot, DIR, ten inputs and pause on both widths. The selected
build reached DOS in 30.514 s on x64 and 47.148 s on x86. First DIR was
2.621 s and 4.611 s respectively, above the one-second requirement.
The [release receipt](../etc/evidence/t594-s7-fetch-bounds-release-results.json)
records the test inventory, binaries and separate no-PGO and PGO outcomes.

The page-mask batch reuses decoded-page geometry to check whether a selected
device span can split into byte routes. It adds no persistent state. The
corrected no-PGO pair reduces DIR wall time and worker cycles per retirement
on both widths. Both widths pass the matching firmware checkpoint, three
focused route tests, 717 unit tests, and 48 integration tests. The sixteen
artifact identities were verified.

In the separate PGO receiving pair, x64 boot and DIR change from 32.227 and
2.474 s to 29.772 and 2.494 s. x86 changes from 40.453 and 5.158 s to 45.545
and 3.511 s. Candidate input takes at most 46 ms and pause at most 12 ms.
This compares the two release builds, including regenerated CPU profiles.
The matching fixed-work trace, build and test inventories, and verified
artifact hashes are recorded in the [page-mask release receipt](../etc/evidence/t594-s7-page-mask-route-release-results.json).
The one-second DIR goal remains open on both widths.

P30–P33 are deployed. The next batch selects the ordinary-span fast path
based on the existing empty decoded-page proof, without caching query
results or adding state. Its no-PGO firmware checkpoint and focused route
tests match, and the DOS pair reduces worker cycles per retirement on both
widths. See the [candidate evidence](../etc/evidence/t594-candidate-disposition.md#reuse-an-empty-page-proof-for-ordinary-ram-spans).

The same batch also selects the direct 16-bit register-pair decoder. It
preserves default-segment and displacement behavior, removes 15 lines, and
passes the existing operand, decode and fault tests, the exact firmware
trace, and the representative DOS comparison on both widths. The offset
table stays outside the batch. The timing-result ownership edit joins the
direct decoder after its split comparison and a reversed combined pair.
The original combined increase is retained in the evidence. The source
reduction has no repeatable combined performance gain established yet.
See the [decoder and cumulative evidence](../etc/evidence/t594-candidate-disposition.md#compact-the-16-bit-modrm-base-selection).

P34–P37 publish the three selected reductions. Cached Release qualification
passes 717 unit and 48 integration tests on each host width. All sixteen
EXEs have verified PE widths, versions and SHA-256 identities. The default
NXVM EXEs match the exact artifacts rebuilt and deployed by integration.

The PGO receiving comparison matches the two-million-retirement firmware
trace. On x64, boot changes from 28.947 to 29.865 s and first DIR from 2.576
to 2.349 s. The x86 first pair changes boot from 41.906 to 44.294 s and DIR
from 3.238 to 4.027 s. Reversing the same x86 binaries changes boot from
46.636 to 48.727 s and DIR from 3.609 to 3.186 s. Both pairs remain in the
[release receipt](../etc/evidence/t594-s7-ordinary-span-and-modrm-release-results.json).
Candidate input stays within 48 ms and pause within 16 ms. The x86 DIR
increase did not reproduce. The one-second requirement remains open on both
widths.

P38–P41 deliver the narrower PIC countdown, single in-service priority
selection and CPU timing classifiers. Both widths pass 717 unit and 48
integration tests. All sixteen deployed EXE identities match the release
evidence. The no-PGO comparison preserves the fixed guest trace, with DIR
worker cycles per retirement changing by −0.15% on x64 and +0.32% on x86.
The ModR/M register rewrite stays outside this release after its repeatable
x86 regression. See the [candidate dispositions](../etc/evidence/t594-candidate-disposition.md#select-combined-pic-and-timing-reductions-after-p37).

In the separate PGO receiving check, x64 boot and DIR change from 31.883
and 2.649 s to 30.506 and 2.354 s. x86 changes from 47.180 and 3.617 s to
40.496 and 3.213 s. Candidate input takes at most 35 ms and pause at most
15 ms. The original one-second DIR goal remains open. See the [release receipt](../etc/evidence/t594-s7-pic-timing-release-results.json).

P42–P45 consolidate CPU timing selection and primary admission. Both host
widths match the firmware trace and reduce PGO-off worker cycles per DIR
retirement by 8.56% on x64 and 3.01% on x86. The Machine-only arm had an x64
DIR increase and remains outside the release. The [split evidence](../etc/evidence/t594-candidate-disposition.md#separate-cpu-timing-ledgers-from-machine-ownership-edits)
records exact archive scope and representative DOS results.

All sixteen deployed EXEs have verified hashes, versions and PE widths. Each
architecture passed 717 unit cases. x86 passed all 48 integration cases in its
aggregate run. x64 passed 47 of 48 in the aggregate. The MyNES native Window
pixel assertion again failed in isolation. A diagnostic run received 205 frames
while the window center hit another window and returned a black sample. The
unchanged original case then passed in isolation. The [release receipt](../etc/evidence/t594-s7-cpu-ledger-release-results.json)
retains the initial failure and the passing retry.

The separate PGO receiving comparison matches the two-million-retirement
firmware trace. Candidate boot and DIR take 28.938 s and 2.332 s on x64, and
38.596 s and 3.126 s on x86. All ten input echoes take at most 34 ms and pause
takes at most 19 ms. The original one-second DIR requirement remains open.

P46-P49 narrow reset-vector fetch admission, query the board reset policy
only during CPU shutdown, and reuse the admitted immutable-ROM span in its
dispatch callbacks. The [split and cumulative evidence](../etc/evidence/t594-candidate-disposition.md#screen-reset-fetch-and-machine-callback-reductions-on-p45)
records the small x64 cycle cost and the x86 decrease in the no-PGO pair.
The existing HALT and shutdown test also checks the board query count.

Both host widths passed 717 unit cases and 48 integration cases on the
first aggregate run. All sixteen deployed EXEs match the [release receipt](../etc/evidence/t594-s7-reset-fetch-machine-release-results.json).
The two default NXVM artifacts were rebuilt by the corresponding integration
target and checked against the executable actually exercised by that target.

The PGO receiving runs preserve the two-million-retirement firmware trace.
Boot/DIR change from 29.628/2.341 s to 28.753/2.364 s on x64 and from
38.569/3.114 s to 38.235/3.049 s on x86. Candidate key echo stays within
50 ms and pause within 22 ms. The original one-second DIR requirement
remains open.

The next frozen batch moves bus hardware effects out of the trace observer,
removes redundant WAIT and non-486SX read-completion calls, and reuses one
span decision for physical reads and writes. The [matched no-PGO comparison](../etc/evidence/t594-candidate-disposition.md#select-transaction-ownership-and-cpu-memory-boundary-reductions-after-p49)
preserves guest timing and reduces DIR cycles per retirement by 4.39% on
x64 and 5.27% on x86.

P50-P53 passed 717 unit and 48 integration cases per host width.
The sixteen deployed EXEs and both matched comparisons are recorded in the
[release receipt](../etc/evidence/t594-s7-joint-core-release-results.json). The MyNES native-window test on x64 failed its first pixel read and passed in isolation with the unchanged test executable. The receipt retains both outcomes.

The PGO comparison preserves the two-million-retirement firmware trace:

| Host width | Boot | First DIR |
| --- | ---: | ---: |
| x64 | 28.597 to 28.917 s | 2.342 to 2.410 s |
| x86 | 37.735 to 38.732 s | 3.018 to 3.097 s |

The maximum key echo was 34 ms and maximum pause was 24 ms.
The original one-second DIR requirement remains open.

P54-P57 publish the five-file Core reduction and the root GCC unit-link policy.
Both host widths passed 717 unit and 48 integration tests. The sixteen EXE
identities, verified test counts and no-PGO comparison appear in the
[release receipt](../etc/evidence/t594-s7-packed-core-release-results.json).

| Host width | Previous unit build and test | Current unit build and test | Current CTest |
| --- | ---: | ---: | ---: |
| x64 | 1812.33 s | 439.06 s | 323.98 s |
| x86 | 1807.69 s | 314.47 s | 203.98 s |

The PGO comparison matches the two-million-retirement firmware trace.

| Host width | Boot | First DIR |
| --- | ---: | ---: |
| x64 | 29.650 to 27.979 s | 2.361 to 2.276 s |
| x86 | 38.462 to 37.717 s | 3.159 to 3.013 s |

Boot, key echo and pause meet the recorded limits. The one-second DIR
requirement remains open on x64 and x86.

P58-P61 publish the CPU exception and V30 decode ownership changes.
Both host widths passed 717 unit and 48 integration tests. The sixteen EXE
identities, verified test counts and no-PGO comparison appear in the
[release receipt](../etc/evidence/t594-s7-cpu-exception-release-results.json).

| Host width | Previous unit build and test | Current unit build and test | Current CTest |
| --- | ---: | ---: | ---: |
| x64 | 439.06 s | 444.73 s | 359.73 s |
| x86 | 314.47 s | 285.37 s | 206.49 s |

The PGO comparison matches the two-million-retirement firmware trace.

| Host width | Boot | First DIR |
| --- | ---: | ---: |
| x64 | 36.715 to 31.583 s | 2.784 to 2.638 s |
| x86 | 38.726 to 38.115 s | 3.132 to 3.140 s |

Boot, key echo and pause meet the recorded limits. The one-second DIR
requirement remains open on x64 and x86.

P62-P65 publish the compact CPU snapshots and narrowed memory-bus admission.
Both host widths passed 717 unit and 48 integration tests. The sixteen EXE
identities, verified test counts and no-PGO comparison appear in the
[release receipt](../etc/evidence/t594-s7-memory-bus-segment-release-results.json).

| Host width | Previous unit build and test | Current unit build and test | Current CTest |
| --- | ---: | ---: | ---: |
| x64 | 444.73 s | 464.59 s | 347.05 s |
| x86 | 285.37 s | 347.04 s | 231.87 s |

The PGO comparison matches the two-million-retirement firmware trace.

| Host width | Boot | First DIR |
| --- | ---: | ---: |
| x64 | 29.643 to 28.281 s | 2.395 to 2.297 s |
| x86 | 44.462 to 43.048 s | 3.700 to 3.134 s |

Boot, key echo and pause meet the recorded limits. The one-second DIR
requirement remains open on x64 and x86.

P66 adds a build-only integration target so publication and fixture
builds can share one Ninja invocation. The segment-bound and private
transaction-layout trials remain out of production after the paired DOS
comparisons. The P65 product identities are unchanged. The next clock
and CPU comparisons start from the restored P65 source baseline.
See the [candidate disposition](../etc/evidence/t594-candidate-disposition.md).

P67-P70 publish the Core single-tick clock conversion.
Both host widths passed 717 unit and 48 integration tests. The sixteen EXE
identities, verified test counts and no-PGO comparison appear in the
[release receipt](../etc/evidence/t594-s7-p65-clock-release-results.json).

| Host width | Previous unit build and test | Current unit test stage | Current CTest |
| --- | ---: | ---: | ---: |
| x64 | 464.59 s | 360.63 s | 359.13 s |
| x86 | 347.04 s | 229.46 s | 228.26 s |

The matched PGO comparison replaces only the original clock object
in the reference Machine archive. Both runs match the
two-million-retirement firmware trace.

| Host width | Boot | First DIR |
| --- | ---: | ---: |
| x64 | 35.348 to 32.485 s | 3.032 to 2.798 s |
| x86 | 44.230 to 48.461 s | 3.732 to 4.024 s |
| x86 reverse order, same binaries | 44.324 to 41.984 s | 3.723 to 3.372 s |

The initial x86 slowdown did not recur in the reverse run. Boot, key
echo and pause meet the recorded limits. The one-second DIR requirement
remains open on x64 and x86.

P71 takes the native-link policy's target list from the aggregate unit
build graph after the App tests register. Each width gained seventeen
unit targets, including fifteen that link X86 Core. All 34 affected units
passed and a second Ninja invocation had no work. The other 691 executable
link commands per width and all sixteen released EXE hashes were unchanged.
See the [link verification and CPU screen](../etc/evidence/t594-candidate-disposition.md#p71-app-unit-links-and-next-cpu-screen).

P74–P77 release one shared post-execution timing decision in place of
the duplicate CPU fault, wait and stop predicates. The dual-width release
passed 717 unit tests and 48 integration tests per architecture. All
sixteen EXE hashes and their PE width and version match the
[release receipt](../etc/evidence/t594-s7-retirement-gate-release-results.json).

The no-PGO receivers have the same two-million-retirement firmware trace.
The x86 real-DOS pair reached DOS VER in 44.662 to 43.448 s and the
first DIR prompt in 3.800 to 3.275 s. The deployed build's PGO archives
were then checked separately with the existing instrumented guest receiver.

| Host | DOS VER | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 33.396 s | 2.660 s | 42 ms | 16 ms |
| x86 | 43.560 s | 3.521 s | 40 ms | 21 ms |

The original one-second DIR requirement remains open. S7 remains open
for acceptance and continued performance work.

P78–P81 make the existing board deadline callback optional. MyOB300
now omits its empty handler. The dual-width release
passed 717 unit tests and 48 integration tests per architecture. All
sixteen EXE hashes and their PE width and version match the
[release receipt](../etc/evidence/t594-s7-optional-board-release-results.json).

The no-PGO receivers have the same two-million-retirement firmware trace.
The CPU source and its qualified PGO counters are unchanged from P77.
The deployed build was checked separately with the existing instrumented guest receiver.

| Host | DOS VER | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 28.213 s | 2.384 s | 47 ms | 15 ms |
| x86 | 42.763 s | 5.072 s | 39 ms | 10 ms |

The initial x86 run spent 3.281 s of worker CPU within its 5.072 s DIR
interval. The paired x86 recheck measured first DIR at 4.526 s for P77 and
3.924 s for this release. Worker CPU time fell from 4.375 s to 3.781 s in
that pair. Both captures are retained in the release receipt, with no
repeatable wall-time penalty established by these runs.

The original one-second DIR requirement remains open. S7 remains open
for acceptance and continued performance work.

P84–P87 reuse the established plain RAM page admission on cache hits and
clear both cache views at finalization. The dual-width release
passed 717 unit tests and 48 integration tests per architecture. All
sixteen EXE hashes and their PE width and version match the
[release receipt](../etc/evidence/t594-s7-plain-page-release-results.json).

The no-PGO receivers match the two-million-retirement firmware trace. The
x64 no-PGO DIR goes from 4.285 to 3.916 s. The two x86 DOS pairs disagree
in direction, while fixed-work CPU time is unchanged. The deployed build's
PGO archives were checked separately with the existing instrumented guest
receiver.

Product build and deployment took 441.660 s.
Building the tests took 356.748 s across both host widths.
The four aggregate test invocations took 1189.264 s.

| Host | DOS VER | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 27.436 s | 2.187 s | 35 ms | 13 ms |
| x86 | 36.510 s | 2.895 s | 34 ms | 23 ms |

The original one-second DIR requirement remains open. S7 remains open
for acceptance and continued performance work.

P92–P95 return the identity translation directly for a one-page access
with paging disabled. Paged and split-page accesses retain their checks. The dual-width release
passed 717 unit tests and 48 integration tests per architecture. All
sixteen EXE hashes and their PE width and version match the
[release receipt](../etc/evidence/t594-s7-unpaged-identity-release-results.json).

The no-PGO receivers match the two-million-retirement firmware trace.
First DIR falls from 2.964 to 2.589 s on x64 and changes from 3.829 to
3.817 s on x86. The deployed build's PGO archives were then checked
separately with the existing instrumented guest receiver.

| Host | DOS VER | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 29.277 s | 2.294 s | 36 ms | 17 ms |
| x86 | 37.320 s | 2.878 s | 34 ms | 8 ms |

The original one-second DIR requirement remains open. S7 remains open
for acceptance and continued performance work.

The [candidate evidence](../etc/evidence/t594-candidate-disposition.md)
records the separated 486SX prefix work and clock-cutoff comparisons.
Both remain outside the released source. In a same-image x64 test, the
simpler cutoff does not reproduce the linked regression, and it does not
improve full DOS receiving. The FPU and WAIT relative-deadline change
passes focused tests and exact firmware traces, but real DIR worker cost
rises on both widths. It remains outside release while the hot-path
code shape is investigated. Fixed-width immutable-ROM copies match
guest traces and pass focused tests, but do not improve real DIR
receiving on either width. The refreshed dual-width worker profile
concentrates on the route and bus-read chain. The page-slot prototype
exposed extra eviction between the raw plain proof and the decoded
provider mask. Reusing one lookup recovers the fixed firmware throughput,
but raises DOS worker cycles per retirement on both widths. Packing
without shared eviction saves 8 bytes and retains the original count
of lookups and fills. All three variants remain outside release.
Use the measured eviction cost to guide a deeper reduction across
CPU fetch and physical routing, preserving validity and live queries.

The next [routed-read review](../etc/evidence/t594-candidate-disposition.md#measure-the-complete-routed-read-and-remove-repeated-registration-paths)
finds five duplicate private registration entries. One descriptor
path removes 157 net production lines and passes five focused tests
per host width. Keep the bound instruction-reader draft outside the
selected arm. The consolidation remains under qualification while
the linked DOS worker cost is separated from host variance and the
placement of cold configuration code.

The selected registration cleanup puts descriptor admission and
provider allocation in the existing memory configuration owner.
Production changes are +93/-249. The dual-width fixed traces and
focused tests pass. Fixed-work RAM, immutable-ROM and 486SX cache
comparisons show mixed small changes. DOS boot and DIR vary across
the paired receivers, including repeated commands with different
guest retirement counts. Qualify the production change on the
existing release build graph before publishing artifacts.

The pinned no-PGO selector receiver completes DOS, keyboard echo and
pause on both widths. Boot and DIR worker cycles per retirement improve
on each width, while boot wall-time varies. Select the private scheduler
source and X86 Core manifest for the next sixteen-EXE release. Reuse the
existing P95 profiles for the two unchanged profiled translation units.

The private Machine scheduler now selects the next deadline without
constructing the public time observation on each advancing step. The dual-width release
passed 717 unit tests and 48 integration tests per architecture. All
sixteen EXE hashes and their PE width and version match the
[release receipt](../etc/evidence/t594-s7-deadline-selection-release-results.json).

The no-PGO receivers match the two-million-retirement firmware trace
and complete the same DOS interaction on each width. Only the two
unchanged P95 profiled translation units reuse their profiles. The
instrumented guest receiver separately checks the release archives.

| Host | DOS VER | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 28.750 s | 2.306 s | 34 ms | 15 ms |
| x86 | 37.162 s | 2.974 s | 35 ms | 16 ms |

The original latency requirements are tracked in the receipt. S7 remains
open for acceptance and continued performance work.

The device registration consolidation is qualified on the existing cached
build graph. Each host width passed 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-configuration-owner-release-results.json) records
the sixteen built and deployed EXE identities, the profile inputs and the
exact MyOB300 release executables used for the native console receiver.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 27.266 s | 2.266 s | 187 ms | 31 ms |
| x86 | 37.641 s | 3.203 s | 79 ms | 47 ms |

The packaged console receiver checks boot, command response and the
Ctrl+Alt+P acknowledgement. The x64 receiver queues make and break back
to back. The first x86 run started DOS but lost the tenth character under
that method. The x86 table row uses a 30 ms dwell between make and break
on the same shipped EXE with no resend. Retain the immediate-press loss
in the receipt for input-path diagnosis. S7 remains open for owner
acceptance and the remaining execution performance work.

The [physical read-page review](../etc/evidence/t594-candidate-disposition.md#reuse-immutable-rom-in-the-existing-physical-read-page-proof)
establishes that one existing geometry entry can reuse the immutable ROM
route without changing CPU transfers or adding cache storage. All
focused checks and the fixed firmware trace match on both widths. The
no-PGO firmware comparison reduces mean process CPU time by 3.6% on
x64 and 5.8% on x86. Ordinary RAM, cache fills and DOS receiving are
under qualification. The P119 production tree and EXEs are unchanged.

Paired MyOB300 DOS receiving completes on both widths and lowers
normalized DIR worker cost by 21.8% and 12.2%, respectively. The same
draft regresses x86 ordinary RAM and cold-cache controls. The outlined
classifier therefore remains under verification. The published P119
source and artifacts are unchanged.

The outlined classifier preserves the fixed guest trace and all
focused Machine tests, including warm-route invalidation. On x86 its
ordinary RAM and ROM neutral controls improve by 3.5% and 4.9%, and
the cold-cache control is within 1% of the reference. Mean pre-PGO
firmware process CPU time improves by 4.7% on x64 and 8.0% on x86.
The remaining x64 neutral and dual-width DOS checks are in progress.

The x64 neutral and dual-width DOS checks complete. The revised page
route lowers normalized DOS DIR worker cost by 22.4% on x64 and 8.2%
on x86, with first DIR wall times of 2.705 s and 3.407 s in the paired
pre-PGO runs. Select the outlined classifier for full dual-width
qualification and sixteen deployments. The release remains pending.

The physical page route passes full cached Release qualification on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-physical-read-page-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 28.031 s | 2.078 s | 78 ms | 32 ms |
| x86 | 35.969 s | 2.828 s | 204 ms | 0 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

The [follow-up comparisons](../etc/evidence/t594-candidate-disposition.md#isolate-the-live-provider-page-hint-before-pgo)
show that the earlier x64 DOS startup loss reverses with run order in the
same executable. The isolated x86 live-provider loop uses fewer host cycles
and preserves every device query. Qualify the direct-index variant before
choosing a release. The separate CPU prefetch range reduction passes its
boundary checks. The first combined CPU and transaction-layout screen
still needs diagnosis of the x64 cold-cache case. P128 remains the release.

The first direct-index and narrow-prefetch links pass their traces and
receiving checks but show a material cost in the x86 DOS pair. The unchanged
x86 cache baseline also moves by 86.77% between two fixed-work screens.
The [new comparison](../etc/evidence/t594-candidate-disposition.md#retain-the-cached-provider-index-and-simplify-the-plain-page-test)
retains the narrower page-offset calculation and the separate cache-line
alias proof reduction. Both pass targeted dual-width checks individually.
Test their combined execution cost before selecting source for publication.

Reusing the existing private route parameter restores the ordinary-read
stack reservation and improves the fixed-work results. The same links
still show higher DOS DIR cost on both host widths. The
[routing comparison](../etc/evidence/t594-candidate-disposition.md#preserve-the-ordinary-read-frame-when-passing-a-page-hint)
keeps that variant out of publication pending the stronger page-proof
receiver. The published binaries still match P128.

The [full page proof](../etc/evidence/t594-candidate-disposition.md#select-the-full-page-proof-for-release-qualification)
matches the fixed firmware trace and lowers normalized DOS DIR cost on
both host widths. The separate cold-cache controls still increase by 3–4%.
Freeze this specific source and run full cached dual-width qualification,
sixteen deployments and the native receiving checks. Publication remains
pending.

The owner requests the MyOB300 boot-menu Alt correction in the same
delivery. Review the side-session board change against the existing 8042
serial contract. It enables that timing in the MyOB300 board profile.
Keep the Shared comparison sealed and rebuild the two MyOB300 receivers
with the board change before pushing. Check the short Alt gesture at
the ROM boot prompt and retain the existing DOS and input checks.

The live-provider page route, cache-line alias proof and narrow prefetch
changes pass full cached Release qualification on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-live-page-cache-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

The delivered MyOB300 board configuration also enables the existing 8042
keyboard serial cadence. A short Alt tap now reaches Select Boot Option
in the native Console receiver on both final executables. The final board
unit test checks guest delivery of the translated make and break with
elapsed guest clocks. The other fourteen binaries retain their verified
identities.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 40.453 s | 2.797 s | 172 ms | 47 ms |
| x86 | 52.328 s | 5.281 s | 250 ms | 47 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

The [paired published comparison](../etc/evidence/t594-candidate-disposition.md#recompare-the-exact-two-published-versions)
shows an x86 boot cost and an x64 DIR-plus-pause cost to investigate.
The [cold-cache comparison](../etc/evidence/t594-candidate-disposition.md#cold-cache-isolation-and-plain-write-opportunity)
rules out restoring the prior alias guard as a common fix. The firmware
witness identifies ordinary-RAM write misses worth testing through the
existing page proof. No additional source or artifact changes are selected.

The [RAM-only write admission screen](../etc/evidence/t594-candidate-disposition.md#reuse-the-existing-ram-page-proof-for-writes)
matches the fixed firmware trace on both widths. It bypasses routing for
388,018 additional writes, with 155 fewer read proof hits in the counted
firmware receiver. Select it for qualification after the pre-PGO neutral
and DOS comparisons. P135 remains the deployed release.

The RAM-only write page proof passes full cached Release qualification on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-ram-write-page-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 29.703 s | 2.343 s | 157 ms | 157 ms |
| x86 | 37.797 s | 2.828 s | 172 ms | 469 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

The [transaction counter and layout experiments](../etc/evidence/t594-candidate-disposition.md#separate-transaction-diagnostic-work-from-host-layout)
show a 24-byte Machine reduction and passing targeted fixtures. The
counter-free links still incur repeated x86 firmware cost and adverse
paired DOS results. The two layout controls do not recover it. Keep
P141 deployed and carry forward the trace-based fixture changes only
with a counter-free production batch that clears performance receiving.

The DMA controller observation order passes full cached Release qualification on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-dma-snapshot-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 26.797 s | 2.047 s | 141 ms | 31 ms |
| x86 | 33.703 s | 2.610 s | 172 ms | 31 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

The instruction-fetch architecture predicate passes full cached Release qualification on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-fetch-limit-admission-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 29.171 s | 2.156 s | 78 ms | 16 ms |
| x86 | 38.641 s | 2.718 s | 78 ms | 32 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

The proved immutable-ROM read dispatch passes full cached Release qualification on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-proved-rom-direct-reader-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 29.985 s | 2.063 s | 172 ms | 359 ms |
| x86 | 65.906 s | 3.031 s | 219 ms | 391 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

The next comparison groups unobserved 16-bit instruction prefetch only when
the existing warm page entry proves immutable ROM. Cold pages, split routes,
debug observation, waits, locks, SMM and reset fetch retain individual lanes.
The matched no-PGO diagnostic removes 4,608,193 repeated transfers over
2,000,000 guest retirements, preserving 12,429,020 guest ticks and trace
`4b81a34b5fd72b2a`. The median change in six same-executable host-cycle
pairs is -6.07% on x64 and -3.44% on x86. The actual component-boundary
implementation remains under receiving verification.

The whole-page-proved immutable-ROM prefetch passes full cached Release qualification on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-whole-rom-request-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 24.000 s | 1.797 s | 156 ms | 344 ms |
| x86 | 33.172 s | 2.500 s | 188 ms | 63 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

Demand-driven retirement snapshot retention passes full cached Release qualification on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-retirement-snapshot-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 25.641 s | 1.828 s | 157 ms | 359 ms |
| x86 | 34.656 s | 2.813 s | 203 ms | 344 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

Ordinary port reads skip the wired-OR traversal for buckets without contributors. Full cached Release qualification passes on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-port-wired-or-bucket-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 25.719 s | 1.922 s | 157 ms | 359 ms |
| x86 | 36.250 s | 2.656 s | 157 ms | 359 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.

Six native memory-string forms share one source definition with matching host machine code before PGO. Full cached Release qualification passes on
x64 and x86. Each width passes 717 unit tests and 48 integration
tests. The [release receipt](../etc/evidence/t594-s7-memory-string-release-results.json)
records the sixteen deployed PE identities, source revision and the
native DOS check of each shipped MyOB300 executable. The keyboard
receiver waits 30 ms between make and break on both widths.

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 25.421 s | 2.046 s | 172 ms | 344 ms |
| x86 | 37.281 s | 2.578 s | 172 ms | 62 ms |

S7 remains open for owner acceptance and broader execution work.
The original latency budgets remain as recorded above.
