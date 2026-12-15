# MyRaidenII Status

## Current Work

### Receiving update from NXVM M5 T594 S173

The [resource lifetime](../design/ARCHITECTURE.md#configuration-and-resource-lifetime)
now covers failed executor release on shutdown and construction unwind.
The V30 remains software only at 0007. Both widths passed the retained
owner, stream failure, reset, wake and restart checks, the selected-set
startup digest db1f73fa40511ae0 at 2000000 instructions and the isolated
Console check. Gameplay and audio fidelity remain outside this update.
See the [receiving review](../etc/evidence/t594-s173-release.md).

### Receiving update from NXVM M5 T582 S10

The existing 0007 x86/x64 products receive the Shared PIT deadline optimization.
Both selected-set startup and deployed Console checks passed; gameplay and audio
are not qualified. [S10 evidence](../../nxvm/etc/evidence/t582-s10-pit-deadline.md)
records artifact identities and dual-width receiving qualification.

### Receiving update from NXVM M5 T582 S8

The existing 0007 x86/x64 products receive the Shared keyboard deadline
optimization. Both selected-set startup and deployed Console checks passed;
gameplay and audio are not qualified. [S8 evidence](../../nxvm/etc/evidence/t582-s8-keyboard-deadline.md)
records artifacts and the full dual-width receiving gate.

### Receiving update from NXVM M5 T582 S4

The existing 0007 x86/x64 products receive the X86-NXVM DMA idle optimization.
Both selected-set startup and deployed Console checks pass; no gameplay or audio
qualification is claimed. [S4 evidence](../../nxvm/etc/evidence/t582-s4-dma-performance.md)
records artifact identities and the complete dual-width receiving gate.

### Receiving update from NXVM M5 T582 S3

The current 0007 x86/x64 pair receives the Shared X86 Core memory-route and
timing-result reuse optimization. Both selected-set startup probes retire
2,000,000 instructions at 33,287,472 ticks with frame digest
`db1f73fa40511ae0`; both deployed product Console control probes pass.
MyRaidenII source/configuration and its staged-closure status are unchanged.
[NXVM S3 evidence](../../nxvm/etc/evidence/t582-s3-execution-performance.md)
records the artifact hashes and full dual-width receiving qualification.
These results do not establish gameplay, audio or manual RDP acceptance.

### Receiving update from NXVM M5 T582 S2

The Shared receiving gate rebuilds the existing 0007 x86/x64 pair without
changing MyRaidenII source, configuration or its staged-closure status.
Both selected-set startup probes and final product Console control probes
pass; the root Console fixture teardown correction is recorded in the
[NXVM evidence](../../nxvm/etc/evidence/t582-s2-planar-performance.md), together
with deployed hashes and full-repository qualification. This is not gameplay,
audio or manual RDP acceptance.

## M1 Td S1 — Closed: backlog and Shared delivery

| Field | Required record |
| --- | --- |
| Identifier Mode | Governance; M1 Td S1; single-session coordinator and executor. |
| Admission And Approval | Owner directed priority order, 14-EXE Shared delivery, and staged T7 closure on 2026-10-29. |
| Objective | Transfer all unresolved TODO entries to ordered candidates, plan their batches, close T7 by owner direction without claiming qualification, and update Shared artifact requirements. |
| Non-goals | No source, test, binary, configuration or media change; no implementation admission. |
| Reference Baseline | T7 S118 closed; T7 gameplay and performance unqualified. |
| Candidate Proposal | Owner-directed governance and backlog reconciliation. |
| Files And ABI Surface | MyRaidenII state, roadmap, proposals and Shared execution rule; no ABI. |
| Applicable Rules | Execution and Documentation; preserve ownership, evidence and ordered unnumbered candidates. |
| Verification | Documentation governance for all three products, whitespace check and actual diff review. |
| Expected Markers | All 13 unresolved entries have candidate receivers; 14 explicit Shared artifacts; T7 residual qualification retained. |
| Asset Needs | None. |
| Reporting Requirements | Report staged closure, actual changes, validation and any undelivered commits. |
| Stop Conditions | Unresolved ownership or inconsistent qualification transfer. |
| Exit Criteria | Scope and governance checks complete; target-scoped delivery and review. |
| Original Owner Request | Historical review first, functional gaps second, performance last; all 14 EXEs for Shared updates; approve T7 closure. |
| Similar-Issue Sweep | Review old T7 links, queue order, unresolved debt and existing artifact requirements. |

| T7 | Owner-directed staged closure; full gameplay and release qualification transferred to the successor candidates. |

T7 is owner-directed staged-closed, not qualified: all outstanding gameplay, audio, desktop, release and performance requirements transfer to the [queue](QUEUE.md). M1 remains open.


NXVM T580 S85 refreshes the MyRaidenII 0007 x86/x64 receiving EXEs for the
Shared Window resize correction. The [NXVM evidence](../../nxvm/etc/evidence/t580-s85-window-scale.md)
records the dual-width tests and validation boundaries; no MyRaidenII source,
configuration, media or gameplay qualification is changed.

### Receiving artifact update from NXVM T580 S54

The admitted NXVM cross-target packet refreshes the Core-linked 0007 pair
without changing MyRaidenII source or its T7 qualification status. Both widths
pass the existing 13 unit cases. The [receiving record](../etc/evidence/nxvm-t580-s54-core-absent-fpu.md)
retains PE identity, hashes and the untested gameplay/desktop boundaries.

## M1 T7 S118 — Closed: App-root layout normalization

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after accepted S117; one session performs coordinator and executor roles. |
| Admission And Approval | Owner explicitly directed `src/myraidenii` to become `src/app-myraidenii` and the matching `test` root to become `test/app-myraidenii`; automatic in-scope S admission remains approved. |
| Objective | Normalize MyRaidenII's product-owned source and test roots to the repository's `app-` product layout without changing implementation, product identity, assets or runtime behavior. |
| Non-goals | No production semantic change, symbol rename, build-target rename, Shared component change, asset/ROM/media movement, version/artifact refresh or historical-record rewrite. |
| Reference Baseline | Root CMake currently registers `src/myraidenii` and `test/myraidenii`; active source/test headers use the logical include namespace `myraidenii/...`, which is product identity rather than a filesystem-root requirement. |
| Candidate Proposal | Move the two roots as complete trees, update active CMake source/test registration, source-relative unit paths, manifests and present-tense documentation/rules. Preserve logical include and public symbol names unless a build proof requires a different owner spelling. |
| Files And ABI Surface | `src/app-myraidenii/**`, `test/app-myraidenii/**`, root/owner CMake registration, present-tense MyRaidenII documentation and the shared documentation rules that name the root. No C/H public declaration or binary surface changes are intended. |
| Applicable Rules | MyRaidenII architecture/coding/source policy and shared execution/architecture/coding/documentation rules: product ownership, inward dependencies, one source/test owner, historical-record preservation and no unnecessary compatibility roots. |
| Verification | Search for live old-root references excluding archived history/evidence; configure/build affected x64/x86 MyRaidenII targets through the reusable Ninja graphs; run MyRaidenII unit registration/tests and manifest/documentation gates; verify no old source/test root remains. |
| Expected Markers | Root CMake, test CMake and source-relative compilation all resolve only the new app-prefixed roots while logical product identity remains unchanged. |
| Asset Needs | None. No external asset is read, copied, changed or deployed. |
| Reporting Requirements | Report moved paths/count, active references changed, unchanged logical symbols/targets, actual diff, validation results and any intentionally preserved historical references. |
| Stop Conditions | A required live consumer outside the named roots cannot be updated without unrelated product change, a symbol/ABI change is needed, or a preserved historical record would need alteration to make a gate pass. |
| Exit Criteria | The active source/test layout is app-prefixed, all live registrations and manifests resolve, x64/x86 affected validation passes, no obsolete compatibility directory remains and the change is reviewed/pushed. |
| Original Owner Request | Rename `src/myraidenii` to `src/app-myraidenii`, with the test root following the same product-layout convention. |
| Similar-Issue Sweep | Check root CMake, product/test CMake, manifests, tools and present-tense docs for live root assumptions; retain archived task/evidence text as historical fact. |

The App roots, source-relative test compilation paths and live documentation
now use `src/app-myraidenii` and `test/app-myraidenii`.  Logical symbols and
CMake targets deliberately retain their `myraidenii` product identity.  Both
reusable Ninja widths build the affected unit and integration executables; the
13 registered MyRaidenII unit tests pass on each width.  See the
[S118 layout record](../etc/evidence/t7-s118-app-root-layout.md).  No release
artifact refresh or ROM-backed run was required for this filesystem-only task.

Coordinator actual-change review accepts S118 P1 `b339395a5`: it moves the two
complete App-owned trees, updates only their live registration/include paths,
and leaves product symbols, targets, assets and execution behavior intact.
The x64/x86 unit suites each pass 13/13; both selected integration executables
compile; documentation governance and whitespace checks pass.  S118 is
closed.  T7 remains open only as the previously recorded unqualified
execution-path/release work, not as an implication that a playable arcade
release exists.

## M1 T7 S117 — Closed: V30 execution-path decision

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after accepted S116; one session performs coordinator and executor roles. |
| Admission And Approval | Owner directed continued MyRaidenII execution-efficiency work, approved automatic in-scope S admission, and rejected speculative shortcuts. MyRaidenII owns the investigation; a Shared change requires a measured, owner-local candidate. |
| Objective | Decide whether the remaining selected-set V30/Core cost contains one demonstrable duplicate or zero-work path eligible for removal; otherwise record that the remaining real-time gap requires a separately designed execution strategy. |
| Non-goals | No JIT/dynarec, second executor, guest-clock/timing/semantic change, frame/audio shortcut, architecture-specific release exception, public API/layout change, protected-source import, or speculative production edit. |
| Reference Baseline | The matched VBlank-relative Coin/Start route reaches 8,000,000 instructions, 133,667,500 guest ticks and frame digest `0364633fdce1196d`; ordinary x64 Release measured 20,223.1 ms, while the matching x86 route is slower. Release already uses `-O3`; S116 rejected IPO because it regressed x86 materially. |
| Candidate Proposal | Inspect the actual retirement/refresh/timing/transaction path and available bounded attribution mechanisms. The reviewed candidate was a deterministic/no-observer `completed_observation` copy after timing selection. It is rejected: the public CPU observation contract preserves completed facts across asynchronous entry, so the copy cannot be made receiver-dependent. No source edit is eligible. |
| Files And ABI Surface | MyRaidenII evidence and Current only. No source, test, public surface, artifact or diagnostic scratch changed. |
| Applicable Rules | MyRaidenII architecture/coding/source policy and shared execution/architecture/coding/documentation rules: one guest clock and executor, deterministic ordering, protected-media containment, bounded diagnostics, inward dependencies and simplest correct result. |
| Verification | Reviewed the public observation declaration, all source/test callers and the completed-refresh/asynchronous-entry order. Existing matched selected-set facts from S115/S116 remain the baseline; no source changed, so no rebuild or replay is relabelled as this S's verification. |
| Expected Markers | Met by the evidence-backed no-eligible-cleanup result. |
| Asset Needs | Read-only `O:\assets\raidenii\raiden2.zip` only through the verified staging wrapper; no ROM payload, screenshot, raw trace or profiler output is retained. |
| Reporting Requirements | Record inspected owner paths, attribution method and limitations, checkpoint/timing facts, retained or removed source path, cleanup and unexecuted desktop/RDP/audio qualification. Do not call a benchmark gameplay qualification. |
| Stop Conditions | Attribution is unreliable or exceeds budget; candidate requires prohibited design/timing change; no owner-local duplicate is shown; or a candidate fails to produce durable gain. |
| Exit Criteria | Met by a documented no-change disposition. The real-time gap is not called solved and requires a separately approved execution-strategy design. |
| Original Owner Request | Make MyRaidenII practically usable through real efficiency, not fake clocks, presentation shortcuts or a prolonged series of speculative micro-patches. |
| Similar-Issue Sweep | Review refresh, decode, timing, prefetch, transaction, observation, board-attachment and no-observer paths; retain every operation that carries a distinct guest-visible or physical-qualification effect. |

The [S117 execution-path decision](../etc/evidence/t7-s117-execution-path-decision.md)
records why the only concrete candidate remains required by the public CPU
contract.  It retains no source or artifact change and does not claim a
real-time or gameplay result.

Coordinator actual-change review accepts S117 P1 `7e9dc21c3`: the two
documentation paths accurately record the rejected candidate and introduce no
source, test, artifact, media or build change. Documentation governance and
`git diff --check` pass. S117 is closed; T7 remains open for actual gameplay
and release qualification, while any execution-strategy redesign needs its own
owner-approved task.

## M1 T7 S116 — Closed: V30 CPU sampled-cost attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after accepted S115; one session performs coordinator and executor roles. |
| Admission And Approval | Owner directed continued execution-efficiency work after S115's no-change result and has approved automatic in-scope S admission. MyRaidenII owns the diagnostic; any later Shared change needs a separately evidenced owner-local boundary. |
| Objective | Attribute the real selected-set V30/Core host cost to a bounded existing CPU/Core owner before considering another implementation change. |
| Non-goals | No JIT/dynarec, second executor, guest-clock/timing-model/semantic change, frame/audio shortcut, public API/layout change, protected-source import, or speculative production cleanup. |
| Reference Baseline | The matched VBlank-relative Coin/Start route completes 8,000,000 instructions at 133,667,500 guest ticks with terminal frame digest `0364633fdce1196d`; S115's restored x64 reference measured 20,223.1 ms. |
| Candidate Proposal | Use a bounded compiler/runtime sampling diagnostic under `build/.ninja/t7-s116-profile` against the existing staged selected-set probe. Retain only neutral attribution summaries. If attribution cannot distinguish one owner, record that limitation rather than changing source. |
| Files And ABI Surface | Diagnostic-only unless a later evidence revision names one owner. No production source, public header, test, manifest, artifact or protected media change is currently eligible. |
| Applicable Rules | MyRaidenII architecture/coding/source policy and shared execution/architecture/coding/documentation rules; sole guest clock and executor, protected-media containment, bounded diagnostics and no quality tradeoff. |
| Verification | Confirm the diagnostic build and the ordinary release probe reach the same selected-set facts. Bound the run to 30 minutes, 300 MiB scratch and 10 minutes without progress; delete raw profiler data before closure. |
| Expected Markers | A named existing function/component cost with sampling evidence and a source-owner disposition, or an explicit inconclusive disposition with no code modification. |
| Asset Needs | The existing read-only `O:\assets\raidenii\raiden2.zip` through its verified staging wrapper; no ROM payload, screenshot, raw trace or profiler output is retained. |
| Reporting Requirements | Record the profiler mechanism, matching checkpoint, attribution limitations, inspected owner paths, cleanup and unexecuted desktop/RDP/audio qualification. |
| Stop Conditions | The available profiler cannot produce reliable attribution, output would exceed the declared budget, evidence requires a forbidden architecture/timing change, or no owner can be identified. |
| Exit Criteria | Met by a documented inconclusive attribution: profiling produced no usable function sample, IPO was measured on both required widths and rejected as a non-portable build exception, and no source change was retained. |
| Original Owner Request | Make MyRaidenII practically usable by removing real unnecessary work, not by manipulating guest behavior or spending time on unfounded micro-patches. |
| Similar-Issue Sweep | Attribute CPU decoder, instruction execution, bus/memory access, physical timing, Board attachment and remaining diagnostic routes; retain every independently required owner. |

The [S116 compiler review](../etc/evidence/t7-s116-compiler-ipo-review.md)
records matching guest checkpoints, the x64-only IPO gain, and the prohibitive
x86 regression.  The task does not retain a per-architecture build exception
or a speculative CPU edit.

## M1 T7 S115 — Closed: V30/Core hot-path cost inventory

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after accepted S114; one session performs coordinator and executor roles. |
| Admission And Approval | Owner requested continued execution-efficiency work after S114 because MyRaidenII remains unusably slow, and approved automatic in-scope S admission on 2026-10-23. Target is Shared X86 Core; MyRaidenII is the measured receiver. |
| Objective | Identify the next real, repeated V30/Core execution cost in the selected-set route and either remove exactly one duplicate/avoidable owner-local operation or record that no eligible cleanup remains. |
| Non-goals | No JIT/dynarec, new executor, guest-clock or timing-model change, instruction semantic change, frame/audio shortcut, Lib/Emulator/X86 Debug/X86 IBMPC/X86 NXVM change, public API/opaque-layout change, or protected-source import. |
| Reference Baseline | S114's final x64 selected-set route keeps the exact 8,000,000-instruction checkpoint at 133,667,500 guest ticks and completes in 18,359 ms; S114's x86 route reaches the identical guest checkpoint. |
| Candidate Proposal | Inspect the existing successful V30 retirement, attachment and Board publication paths under a bounded profile. Select only a cost with a named sole owner, a concrete proof that it cannot affect a deterministic/no-observer receiver, and an existing regression owner. Do not replace real execution, decode, bus, timing, IRQ, audio or frame work with a measurement-only surrogate. |
| Files And ABI Surface | Diagnostics only under `build/.ninja/t7-s115-profile`; if evidence proves a cleanup, only the owning `src/x86-core` files, existing `test/x86-core` coverage if needed, its manifest, and MyRaidenII evidence/status. No public header/API/layout is eligible. Any Shared production change requires receiver artifact review. |
| Applicable Rules | Shared architecture/coding/execution/documentation rules; MyRaidenII architecture/source policy; one guest clock, one Core executor, deterministic ordering, inward dependencies, bounded ROM diagnostics, and no protected-output retention. |
| Verification | Re-run the same bounded selected-set route on both widths for any production change; run affected X86 Core dual-width tests and complete repository-only unit suites. If Shared changes, rebuild/review receiving artifacts and keep owner-ROM execution evidence distinct from desktop/gameplay qualification. |
| Expected Markers | Unchanged retired-instruction/tick/frame/sound/Board checkpoint, no new public contract or execution path, and either a repeatable host-time reduction beyond noise or an explicit no-eligible-change disposition. |
| Asset Needs | Read-only owner archive `O:\assets\raidenii\raiden2.zip` only through the existing verified staging wrapper. Scratch is limited to `build/.ninja/t7-s115-profile` with the existing 30-minute / 300 MiB / 10-minute-no-progress budget; retain only neutral summaries. |
| Reporting Requirements | Record inspected cost candidates, retained semantic owners, exact source/test diff, before/after measurements, quality review, all receiving verification and unexecuted desktop/RDP/audio checks. Do not describe a benchmark as gameplay qualification. |
| Stop Conditions | Evidence requires a JIT/second executor/public contract, accuracy or quality downgrade, protected asset change, no eligible duplicate/avoidable work, or no durable measurable result. Record and transfer rather than ship a speculative micro-optimization. |
| Exit Criteria | Met by a no-change disposition: the candidate was restored after it failed to show a durable gain, its required physical phases were identified, the focused dual-width X86 Core suite passed, and task scratch was removed. |
| Original Owner Request | Continue improving MyRaidenII execution usability without wasting time on unnecessary test cycles or papering over guest behavior. |
| Similar-Issue Sweep | Examine successful V30 retirement, CPU event/result publication, Core attachment deadlines, disabled trace/observer routes, and Board time dispatch for equivalent owner-local no-work paths; retain every operation with distinct guest-visible, physical-qualification or observer semantics. |

The [S115 review](../etc/evidence/t7-s115-trace-phase-cost-review.md) records
why generic transaction trace dispatch cannot be deleted: two phases carry
Machine bus-locality semantics.  The narrower Release-only trial retained
those phases but did not produce a durable selected-set speed gain, so its
source was restored and no artifacts were refreshed.

## M1 T7 S114 — Closed: V30/Core execution efficiency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S113; one session performs coordinator and executor roles. |
| Admission And Approval | Owner approved escalation from the exhausted App-local route to the proven shared X86 Core owner on 2026-10-23, after the selected-set measurements showed the remaining material deficit. This S has target `Shared`; MyRaidenII is the measured receiving product. |
| Objective | Establish a reproducible V30/Core execution-cost baseline, identify one real duplicate or avoidable per-retirement cost in the shared owner, and remove it without changing guest-visible timing, scheduling, instruction semantics, input, audio or presentation behavior. |
| Non-goals | No dynarec/JIT, new execution path, guest-clock lie, timing-model downgrade, frame skip, audio-rate/model shortcut, Lib/Emulator/X86 Debug/X86 IBMPC/X86 NXVM change, public API expansion, or external-source import. |
| Reference Baseline | S113's selected real-set phase reaches 133,667,500 guest ticks in 23,650.1 ms with Sound and 20,438.7 ms without Sound. The remaining material owner is V30/Core execution plus its required Board time publication, not host Window, input or the App-local rendezvous cadence. |
| Candidate Proposal | First use bounded, untracked profiling/controlled Core runs to compare the same V30 workload with and without the MyRaidenII attachment and to locate an existing repeated zero-work or redundant scheduler/CPU cost. Implement only the smallest source-owner consolidation backed by that comparison; retain the sole Core execution and timeline route. |
| Files And ABI Surface | Initially diagnostics only under `build/t7-s114-profile`; later only proven `src/x86-core` owner files, their mirrored `test/x86-core` coverage, manifests and MyRaidenII evidence/receiving checks. A Shared production change triggers required receiving-App rebuild/release review; no public function/type/opaque-layout change without a revised packet. |
| Applicable Rules | Shared architecture/coding/execution/documentation rules; MyRaidenII architecture/source policy; one guest clock, one Core executor, deterministic deadline ordering, inward dependencies, bounded ROM diagnostics and no protected output retention. |
| Verification | Reproduced the bounded selected-set phase on x64 and x86; both complete 8,000,000 instructions and 133,667,500 guest ticks with the same frame, sound and Board checkpoint. X86 Core focused tests and complete repository-only unit suites pass on both widths (697/697 each). All eight PC receiver artifacts and MyRaidenII's two artifacts were rebuilt, deployed and PE-width checked. |
| Expected Markers | Identical V30 retirement/tick and visible Board checkpoint facts, no changed Core public contract, no additional execution/timeline route, and a measured wall-time improvement exceeding measurement noise. |
| Asset Needs | Read-only owner archive `O:\assets\raidenii\raiden2.zip` through the existing verified staging wrapper. Temporary profiles/logs only below `build/t7-s114-profile`, with a 30-minute / 300 MiB / 10-minute-no-progress budget; retain only neutral timing summaries. |
| Reporting Requirements | Record baseline and post-change measurements, exact owner/cost removed, actual source/test diff, quality review, all receiving verification and unexecuted desktop/RDP/audio checks. Do not describe a benchmark-only result as complete gameplay qualification. |
| Stop Conditions | Evidence identifies no shared duplicate, requires a JIT/second executor/public contract or an accuracy/quality trade-off, changes a protected asset, or does not produce a durable measurable improvement. Record and transfer rather than ship a speculative micro-optimization. |
| Exit Criteria | Met: the one proven Core change has an unchanged public contract, required dual-width and receiver checks pass, artifact handling is target-scoped, and the task scratch is removed. The implementation and governance commits identify the final acceptance records. |
| Original Owner Request | Continue optimization because MyRaidenII is not usable; eliminate actual excess work rather than rely on UI or timing shortcuts. |
| Similar-Issue Sweep | Examine V30 instruction retirement, scheduler time publication, zero-work attachment calls, trace-disabled paths, deadline capture, and every affected CPU profile/board attachment for equivalent duplicate work; retain real device work and distinct timing contracts. |

S114 begins after S113 P2 `9467a5594`.  The Shared Core change removes only
the deterministic/no-observer retirement copy and no-op publication; physical
qualification and explicit observer behavior remain intact.  The [S114
evidence](../etc/evidence/t7-s114-v30-core-efficiency.md) records the exact
baseline, dual-width result and non-claims.

## M1 T7 S113 — Closed: local execution-rendezvous efficiency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after bounded S112 diagnostic; single-session coordinator and executor. |
| Admission And Approval | Owner requested an immediate investigation and practical improvement after observing that the selected game is too slow to use. The scope is limited to the MyRaidenII App; no Shared component may change. |
| Objective | Establish the single measured App-local steady-state bottleneck after the delivered rendezvous reduction, then remove only that proven excess work while preserving guest timing, input routing, rendering output, audio model and lifecycle contract. |
| Non-goals | No Lib/Emulator/X86 Core/X86 Debug/X86 IBMPC/X86 NXVM change; no CPU shortcut, second clock, frame skip, audio-rate change, sound-model rewrite, new thread, queue, or product UX claim. |
| Reference Baseline | The x64 selected-set probe executes 2,000,000 instructions / 33,287,472 guest ticks in 4,969 ms (about 0.42x of the nominal 16 MHz guest axis) while using 4,096-instruction Core runs. The production MyRaidenII Machine instead uses a 256-instruction run quantum and invokes the existing Emulator callback before and after every quantum. |
| Candidate Proposal | The delivered 4,096-instruction bound remains. Use a bounded, untracked product-route measurement to separate Core execution, VBlank frame conversion and audio drain/pacing costs; implement only a proven MyRaidenII-local reduction of duplicate work. |
| Files And ABI Surface | Initially diagnostic only under `build/t7-s113-profile`; later only the single proven MyRaidenII owner, its existing test, Current/evidence and affected build/test records. No public API or Shared source/test change. |
| Applicable Rules | MyRaidenII architecture/coding/UI, shared execution/architecture/coding/documentation rules; sole guest clock, one Machine driver, one input route, VBlank-only frame publication and bounded host control. |
| Verification | Measure Core-only and actual Machine-driver execution over the same bounded selected-set phase before altering source; then build and run affected x64/x86 MyRaidenII units and the selected-set probe. Compare guest execution facts before/after; record the hosted speed boundary separately from desktop/RDP qualification. |
| Expected Markers | Exactly one existing Core run per driver turn with 4,096 instructions; unchanged two callback rendezvous per turn, lifecycle/input semantics, fault propagation and VBlank publication behavior. |
| Asset Needs | Existing read-only owner ROMs only for the bounded selected-set probe; no retained protected payload. |
| Reporting Requirements | Give measured baseline, actual diff, dual-width results, any measured gain, and desktop/RDP/audio limitations. Do not claim real-time gameplay unless it is actually measured. |
| Stop Conditions | Evidence requires a Shared contract change, callback removal, guest-time alteration, audio/rendering shortcut, or the existing 4,096 bound changes lifecycle/input semantics. If measurement identifies no App-local duplicate work, record that Core execution is the limiting owner and transfer rather than guessing a quality tradeoff. |
| Exit Criteria | The local bound and fixture proof are reviewed, focused dual-width validation passes, no prohibited component changes, and the result is committed/pushed for owner validation. |
| Original Owner Request | Investigate why MyRaidenII is too slow to use and improve execution efficiency without destabilizing the emulator. |
| Similar-Issue Sweep | Compare the direct selected-set probe, Machine run cadence, callback locations, audio drain/backpressure, VBlank frame copy and host pacing; retain distinct mechanisms unless evidence shows duplicate work. |

Executor evidence: the Machine's sole host-control quantum now matches the
already exercised 4,096-instruction selected-set bound, while retaining both
existing executor callbacks and every guest-time/audio/frame path.  The
focused x64/x86 Driver unit and complete MyRaidenII unit selection each pass;
the two-width owner-ROM selected-set probe also completes its bounded route.
Both current `0.0.0007` release EXEs were rebuilt and deployed with checked PE
identities.  Subsequent bounded steady-state isolation found that this App-local
change cannot make the product usable: disabling Sound reduces the selected
route from 23.65 s to 20.44 s, leaving the shared V30/Core execution path as
the material owner.  The temporary diagnostic source was restored and its
normal probe rebuilt.  P2 records that transfer; it does not claim desktop,
RDP or audible-output qualification.

## M1 T7 S112 — Closed

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of open M1 T7 after accepted S111; single-session coordinator and executor. |
| Admission And Approval | Owner directs a new S to investigate why the selected RAIDEN II set reaches its boot/title page but not a playable state. |
| Objective | Reproduce the observed title-page stall through the real Product/Machine/Core path; establish the first deterministic blocked guest checkpoint and its owning mechanism before proposing any repair. |
| Non-goals | No ROM/media modification, protection bypass, scripted input, guessed register route, copied emulator implementation, Shared component change, gameplay-completion claim, or artifact publication before an evidence-backed repair. |
| Reference Baseline | Accepted S111 import at `746598aa4` baseline and its current delivered public eight-tree receivers; existing T7 selected-set/COP/Video/Sound evidence and unresolved startup obligations. |
| Candidate Proposal | [M1 T7 qualification](../history/M1-T7-qualification-proposal.md), specifically its real owner-ROM startup, coin/start, controls and stage-entry requirement. |
| Files And ABI Surface | Initially read-only: `src/myraidenii/{product,machine,core}`, matching unit/setup/integration tests, current external owner-ROM configuration and existing T7 evidence. Any later repair receives a revised packet naming its single owner and affected consumers. |
| Applicable Rules | MyRaidenII guide; Architecture, Coding, UX, Source Policy, Execution and Documentation rules; one guest-time owner, protected-media handling, L2/L3 evidence labels, no second execution path and inward dependencies. |
| Verification | Establish a bounded reproducible startup/coin/start/control trace on x64 and x86 without retaining ROM payload; correlate the first stable stop with CPU, board bus/COP, video, sound, input or Product lifecycle evidence; replay existing owner tests and add no source until ownership is established. |
| Expected Markers | A deterministic checkpoint, exact guest state/observable route, failure classification, candidate owner and a proof that title-page display alone is not misreported as gameplay. |
| Asset Needs | Read-only owner-supplied external ROMs and existing `myraidenii.ini`; logs/traces remain bounded under the approved external asset location and retain no protected payload. |
| Reporting Requirements | Report reproduction on each width separately, exact first blocked checkpoint, source/evidence grade, ruled-out owners, any safety boundary and a minimal repair design with file/diff estimate. |
| Stop Conditions | Missing/invalid protected input, nondeterministic first stop, need for unapproved ROM/decryption/source import, proposed bypass, Shared/API change, or any claim beyond the observed checkpoint. |
| Exit Criteria | A reviewed, evidence-backed diagnosis and owner-local repair plan, or an explicit transfer to the earliest valid receiver; no unsupported implementation or release claim. |
| Original Owner Request | Investigate why the game cannot enter playable state and stalls at its boot page. |
| Similar-Issue Sweep | Compare start/coin/player-control handoff, pending COP/Video/Sound operations and lifecycle input admission without absorbing unrelated unresolved mechanisms. |

Executor evidence: the current deployed x64 Product's adjacent INI resolves
all twelve selected-set roles.  Its existing staged Console lifecycle smoke
passed.  The existing Machine-driver Probe was run at its current
8,000,000-instruction, VBlank-relative Coin/Start sequence on both x64 and
x86; both delivered all four edges, observed guest input-register reads and
completed their bounded budget without Board or COP provider failure.  The
two records were identical.  This rules out a reproducible selected-set
Core/Board/COP/Machine deadlock, but does not certify native Window or RDP
focus.  The focused diagnosis, route analysis, timing interpretation and
remaining desktop boundary are recorded in
[S112 evidence](../etc/evidence/t7-s112-gameplay-stall-investigation.md).
The bounded diagnosis did not reproduce a guest deadlock: input reaches the
Board and the later direct-driver evidence reaches player control. It did show
that the game needs roughly 22 guest seconds before the documented coin/start
window and that host throughput needs its own App-local treatment. S113 owns
only that transfer; it does not reinterpret the successful Core/Board/COP
trace as a gameplay repair.

## M1 T7 S111 — Closed

The owner advanced T7 to this new diagnostic after accepting S111's complete
public-corpus import, receiving builds and qualification record.  S111 does
not establish real gameplay; its delivered limits remain in force below.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; coordinator and executor in one session. |
| Admission And Approval | Owner requests the latest committed SoftPC public eight-tree import, all affected product builds, publication, tests, push and post-delivery audit. |
| Objective | Import the four shared source and four matching test trees verbatim and qualify their receiving products. |
| Non-goals | Do not import SoftPC uncommitted work, change sibling repository, protected assets, or claim T7 gameplay completion. |
| Reference Baseline | NXVM 746598aa4; SoftPC 6f2ac634d3b4a51a6a1597b919eb5386e96c3ebc. |
| Candidate Proposal | ../history/M1-T7-qualification-proposal.md; owner-directed shared corpus update. |
| Files And ABI Surface | Shared lib, emulator, x86-debug, x86-ibmpc source/test trees; receiving NXVM, MyNES and MyRaidenII artifacts and only necessary receiving adaptations. |
| Applicable Rules | Exact provenance and inward dependencies, Types ownership, no duplicate route, target-scoped commits, protected media and actual-diff review. |
| Verification | Complete byte comparison and manifests, boundary gates, cached dual-width builds, all unit suites and relevant integrations, affected product artifacts with PE/hash checks and post-delivery audit. |
| Expected Markers | Eight trees exactly match pinned commit; changed paths and consumers audited; all claimed tests actually executed. |
| Asset Needs | Stable Ninja/ccache trees; owner media remains read-only. Task scratch under build/t7-s111, 60 minutes and 200 MiB, no-progress check after 10 minutes. |
| Reporting Requirements | Record actual diff, provenance, test/build/artifact results and remaining desktop/gameplay limitations. |
| Stop Conditions | Protected asset modification, unapproved shared divergence or inability to satisfy receiving contracts. |
| Exit Criteria | Reviewed exact import, verified builds and tests, all affected product artifacts delivered and target-scoped commits pushed; await owner acceptance. |
| Original Owner Request | Import latest committed SoftPC public eight trees verbatim; compile, publish, test, commit, push and audit before acceptance. |
| Similar-Issue Sweep | Console handoff failure cleanup and paused Session input admission, including all affected consumers and their tests. |

Executor evidence: the pinned SoftPC commit's eight source/test trees match
the receiving trees in file set and SHA-256 (297 files); its uncommitted App
and documentation changes were excluded. The imported diff has nine files,
47 additions and 40 deletions: the Console retirement and input-reset failures
share the existing fail-closed path; paused mouse events are no longer admitted,
while source retirement and reset retain their earlier unconditional handling.
Existing tests exercise both failures and paused input; there is no new shared
API, queue, fallback or receiving adaptation.

The cached x64 and x86 full unit selections each passed 697/697. The full
registered integration selections each passed 39/39, including five desktop
tests per architecture. The MyRaidenII external-ROM Console lifecycle probe
passed on both widths. This probe does not qualify real gameplay, audio, child
exit status, RDP input or the separately suspended S79 input-order concern.
The additional PC profile integration selections passed on x64 and x86:
My5160 3/3, My5170 5/5 and DeskPro 5/5; the default profile is included in
the full integration runs. All twelve affected EXEs were rebuilt, deployed
and checked for PE width and SHA-256. Documentation governance and diff
whitespace checks passed. No user INI, ROM or media was changed. T7 remains
open and this S awaits owner acceptance.

The deployed SHA-256 values, in x64 / x86 order, are:

| Product | x64 | x86 |
| --- | --- | --- |
| My5160 | `25e72d825471a28c0daf54978f2834d2887ccab81cd60abe98e3d9ae0d33e156` | `e148a11f3a1942949f9409b57bb3415706d3364170f5925f977cc69f5dc334ae` |
| My5170 | `db88f07c7591cda5ff95434c4acfc498be3db5a961fd639573abf8a57f6fbd0f` | `9e8a079b024f30896d5098097cc89db10a26d84df142df1f34802fde79f3c5d0` |
| MyDeskPro386 | `127aef0ddba8538cf29d5facf73f5ec7ff043b5a011c8956177d092464803d9e` | `1ff4a324a0963d8a0c5701f939263121ad5b5d8a65c3e539f6f42546a159c720` |
| NXVM | `7df0d0d9a2bc0b7349ae3402ec3ba02d7322af099af635d7381ff77190eac2a3` | `ce0ba872295ec440f77332685161fc05b023405c550da952b6ed43739b0624ba` |
| MyNES | `66076e219e33e961552a07a8d10c6fffc39c33a63bfa463b5312c80649aa9564` | `5fb86f5e04e36d1d318dc363bf0d4e8b5336bbf7951aa4e15cad69f2dc1882a6` |
| MyRaidenII | `37d44ef7c3c04322dc6cadf5944c1fb68b8652b21a1be78da4ac2161531fa14d` | `de016a4b58c66f4aae579ff67a2895011ca756a47020024c943ce850d419ec31` |

Delivery uses target-scoped pushed commits: Shared P1 `65eadc38f`, NXVM P2
`b36f1c2a8`, MyNES P3 `07ddc9b47`, and MyRaidenII P4 containing this record
and the two MyRaidenII artifacts. Coordinator review checked the actual diff,
inward dependencies, test/manifest gates and the absence of a second path;
this is a bounded import review, not a claim that all eight trees are defect-free.

## M1 T7 S110 — Closed

Owner accepted the imported SoftPC eight-tree corpus and receiving adaptations.
The coordinator reviewed the delivered commit scopes and receiving adaptations
against the admitted import and checked the recorded gates and artifact
deliveries. The retained production paths use the imported frame and input
contracts; obsolete callers and the removed FM placeholder have no parallel
compatibility path.

Executor validation: imported source and test trees match SoftPC commit
`453edcfaa651746dca35e389f723e34439f0e7dc` by complete file set and SHA-256.
Receiver adapters use the new allocated frame storage and input status contract;
the removed obsolete FM negative probe now checks the existing MIDI-to-PCM
forbidden edge. The formerly Emulator-owned process fixture used by multiple
outer products is now repository test setup. The x64 first full unit run had
one failure caused by that stale probe; after correction, the entire x64 and
x86 unit selections passed 697/697 each. Fifteen selected PC/MyNES integration
tests passed on each width. Both MyRaidenII owner-ROM Console lifecycle probes
passed; those do not qualify child exit status, desktop controls, audio or
gameplay. Twelve PC, MyNES and MyRaidenII executables were rebuilt and their
PE widths checked. Subsequent integration runs covered the default PC and
MyNES registered suites on both widths, plus each other PC profile on both
widths. The Window modal case initially failed in the sandbox because native
ClipCursor returned access denied; isolated reruns on the host passed on both
widths. MyRaidenII's real-ROM Console lifecycle passed both widths after an
x64 prompt timeout under concurrent load. These checks do not establish RDP,
real gameplay, physical audio or complete T7 qualification. SoftPC's paused
FIFO freeze does not settle the existing S79 MyRaidenII release-order problem.

Delivery is split by owner: Shared P1 `65d755cca`, NXVM P2 `602355273`,
MyNES P3 `66403441f`, and MyRaidenII P4 carrying this record and its receiver.
Each P was pushed independently. S110 is accepted and closed; T7 remains open,
with no next S admitted and S79 unresolved.

M1 T7 is active. It receives T6's one Product composition route and qualifies
external-ROM startup, then progressively receives gameplay and release work.
It does not redefine unimplemented Board behavior as a release result. S79 is
suspended with its pause/resume input ordering unresolved; S80 closed a narrow
OKI repair, and S81 closed its bounded YM model batch. A follow-up review
found that queued pre-pause input can be delivered while paused or after resume;
the incomplete local heartbeat candidate was removed because it did not close
that FIFO race. An x64
scripted-wait probe has reproduced the latter ordering with the actual Machine
FIFO; it is not a real-game or desktop qualification.

## M1 T7 S109 — Closed

Coordinator reviewed P1 `881ee8caf`, its actual local driver/test changes,
both unit suites, Product artifacts and the limited Console smokes. The
no-stream bound does not qualify desktop playback, game speed under real load
or the suspended input FIFO contract; T7 remains open.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized autonomous MyRaidenII implementation; Lib, Emulator, X86 Core and X86 IBMPC source and tests are excluded. |
| Objective | Bound guest execution against the existing nominal Core time axis when no host audio stream is available. |
| Non-goals | No second guest clock, shared change, audio device recovery, hardware-precision or gameplay qualification claim. |
| Reference Baseline | Machine drains and discards PCM without a stream and currently has no host-time pacing in that branch; Core declares a macro-proportional 16 MHz axis. |
| Candidate Proposal | Use the existing Core time observation and Lib monotonic clock in the existing Machine worker, with bounded responsive waits and origin rebase on lifecycle transitions; retain existing stream backpressure. |
| Files And ABI Surface | MyRaidenII Machine driver and its existing smoke, Current and product EXEs; no public interface change. Estimated production +55/-0 and tests +65/-3. |
| Applicable Rules | Architecture: one guest timeline and worker; Coding: existing Lib interfaces, flat local ownership; Execution: complete dual-width unit suites and stripped artifacts; Documentation: truthful evidence. |
| Verification | Controlled-clock driver test of pacing, wake/stop, reset/resume, lag and no-stream behavior; x64/x86 focused and repository-only unit suites; both product builds, PE and artifact hashes; documentation gate. |
| Expected Markers | No-stream execution cannot advance ahead of nominal guest time indefinitely; lifecycle remains responsive; existing stream behavior and Core time remain unchanged. |
| Asset Needs | Existing Ninja/ccache trees and local product assets; no external media or temporary output. |
| Reporting Requirements | Distinguish nominal model from physical fidelity and simulated clock tests from desktop gameplay. |
| Stop Conditions | Correct implementation needs an excluded Shared change or unsupported guest-time contract. |
| Exit Criteria | Actual diff reviewed, verification and release recorded, P committed and pushed; T7 remains open. |
| Original Owner Request | Implement MyRaidenII autonomously without changes to the four specified Shared source/test pairs. |
| Similar-Issue Sweep | Inspect paused/resumed epochs, reset, overdue host, clock errors, audio-present branch and stop/wake handling. |

Executor evidence: the only no-stream production run path previously discarded
PCM and advanced Core without a host-time bound. The driver now samples the
existing macro-proportional Core observation and uses Lib monotonic milliseconds
to defer the next instruction quantum when guest time leads. Waits are bounded
to five milliseconds so the existing executor callback remains responsive;
reset and heartbeat transitions invalidate the origin. A host lag above 100 ms
rebases rather than accumulating a permanent catch-up obligation. The existing
stream-present backpressure path is unchanged. Core remains the sole owner of
guest time; the new host origin only limits execution. The 16 MHz axis is a
nominal model, not physical timing evidence.

The existing driver fixture now controls host time and guest ticks and checks
lead, bounded wait, wake without extra execution, pause/resume rebase, lag,
stop/reset and clock failure. Dual-width focused tests passed; the complete
repository-only unit selection passed 698/698 x64 (88.27 s) and 698/698 x86
(88.58 s). A subsequent test-only formatting adjustment was rebuilt and the
focused test rerun on both widths. Documentation governance and diff whitespace
checks passed. Tracked code diff is driver +57/-0 and driver test +53/-3.

Both stripped Product EXEs were rebuilt and PE identities verified: x64 SHA-256
`44ccc00b333778bb88e892ac11b65bb49c2bf01d9951dd8496e39ea87ebe518d`,
x86 `ae69d3e60757a9d173c222cd33cc263575d173223919526ad55fc5117e009b85`.
The owner-ROM Product Console smoke passed for both using the x64 harness;
it does not check child exit code, desktop controls, audible output or complete
gameplay. No real no-device speed measurement was performed. S79 input FIFO
ordering, desktop audio and T7 game qualification remain open. No Shared
source or tests were changed.

## M1 T7 S108 — Closed

Coordinator reviewed P1 `d402d088d`, full dual-width unit results, the
separate Product Console smokes and stripped artifact identities. S106/S107
qualification corrections remain explicit below; T7 and S79 remain open.

| Field | Required record |
| --- | --- |
| Identifier Mode | T7 continuation; single-person executor and coordinator. |
| Admission And Approval | Owner authorizes MyRaidenII-local fixes and background validation; the four named Shared source/test pairs are excluded. |
| Objective | Distinguish irrecoverable Core PCM overflow from recoverable host-stream backpressure and verify the actual Machine driver response. |
| Non-goals | No Shared changes, new audio queue, retry framework or claim of audible output qualification. |
| Reference Baseline | Machine Audio returns LIMIT_EXCEEDED after Core reports dropped frames, the same status as a full host stream. Machine Driver interprets that status solely as temporary backpressure and can continue after waiting. |
| Candidate Proposal | Report Core frame loss through existing INTERNAL_ERROR while retaining LIMIT_EXCEEDED for unaccepted host-stream submissions; extend existing Audio and Driver fixtures to prove both paths. |
| Files And ABI Surface | MyRaidenII Machine audio and existing unit tests, Current, two MyRaidenII EXEs. No API change. Estimate source +1/-1, tests +20..40, record +25. |
| Applicable Rules | Product architecture and coding; shared execution and documentation. |
| Verification | Build and run affected tests on both widths, full repository-only unit suites per width, produce stripped Release EXEs and verify PE and hashes. Correct S106/S107 record to distinguish their actual product-only suites and unstripped binaries from required full-suite/stripped qualification. |
| Asset Needs | Existing Ninja/ccache graphs and product artifacts; no media. |
| Reporting Requirements | Report frame-loss failure, normal backpressure and no-stream behavior separately; desktop audio, FIFO and T7 qualification remain open. |
| Stop Conditions | Correctness requires an excluded Shared change. |
| Exit Criteria | Source/tests and artifact reviewed, mandatory full suites pass, records committed and pushed; T7 stays open. |
| Original Owner Request | Implement MyRaidenII without modifying Lib, Emulator, X86 Core or X86 IBMPC source/tests. |
| Similar-Issue Sweep | Check no-stream and clear paths, accepted prefixes and driver wait error handling. |

Qualification correction: S106 and S107 recorded the Product-only unit suites,
not the complete repository-only unit suites required by Execution. Their
deployed EXEs also retained symbols and debug information, contrary to the
stripped Release artifact rule. Their prior recorded tests and hashes remain
historical facts, but those S closures were not fully qualified at the time.
S108 runs the complete suites on the current cumulative code and replaces
the Product pair with stripped binaries; it does not retroactively claim
that S106 or S107 independently ran the missing suites.

Executor evidence: Core's PCM copy returns and clears the number of frames
already dropped. Machine Audio formerly mapped this to LIMIT_EXCEEDED, which
Driver reserves for retryable host-stream backpressure; a successful writable
wait could therefore hide the loss. The local adapter now returns the existing
INTERNAL_ERROR for actual Core loss when a host stream exists. Host partial
acceptance retains its suffix and LIMIT_EXCEEDED; with no host stream the
existing intentional discard remains successful. Clear still intentionally
drains discarded data. Existing Audio and Driver fixtures inject loss, verify
that the Driver fails without a writable wait, and retain the previous partial
submission and no-stream assertions. No observed desktop audio loss or root
cause for an external audio symptom is asserted.

Stable Ninja build-unit-tests reported no additional work; repository-only
unit suites passed x64 698/698 (90.76 s) and x86 698/698 (98.59 s), run
sequentially. Focused Machine audio/driver tests also passed on both widths.
The two MyRaidenII Release EXEs were rebuilt, copied and stripped; objdump
reports the proper x64/x86 PE formats with no debug or symbol flags. SHA-256:
x64 `5025c25b8c327cfe9b30fe338b9dfd1330c59bc0e1a88bfb4e529ec08d92f892`;
x86 `72a9a6bddc22959554b979ff3fe20e5e751bcf36d405a38e475290964dad387f`.
The existing owner-ROM Product Console smoke reported success for each
deployed EXE via the x64 harness. Its contract checks lifecycle output, not
the child exit code, desktop controls or sound playback. Full gameplay and
S79 remain open; no Shared source/test files changed.

## M1 T7 S107 — Closed

Coordinator reviewed P1 `762a4153c`, both injected failure cases, dual-width
unit results and artifact identities. The shutdown-failure objects intentionally
survive until process exit. This does not close S79 or T7 qualification.

| Field | Required record |
| --- | --- |
| Identifier Mode | T7 continuation; single-person executor and coordinator. |
| Admission And Approval | Owner authorizes MyRaidenII-local repair, excluding the four Shared source/test pairs. |
| Objective | Preserve the Product machine and callback context if shared composition cannot shut down or unbind the worker. |
| Non-goals | No Shared change, extra worker, retry loop, new ownership abstraction or suppression of failure. |
| Reference Baseline | Emulator Product destroy returns immediately when shutdown or UI teardown fails and keeps the Machine bound; its run returns failure. MyRaidenII then unconditionally attempts private machine destruction and frees the callback context. |
| Candidate Proposal | Check the existing binding before local fallback destruction; on retained binding or failed private destruction return failure and leave the referenced objects alive until process exit. Preserve normal cleanup. Extend the existing fixture with failure injection. |
| Files And ABI Surface | MyRaidenII Product composition and existing composition smoke, Current and two MyRaidenII EXEs. No API change. Estimated production +6/-2, test +15/-0, record +25. |
| Applicable Rules | Product architecture, coding and UX; shared execution and documentation. |
| Verification | Existing Product fixture with a simulated retained binding and destroy failure, dual-width MyRaidenII unit/build and artifact verification, governance and diff review. |
| Asset Needs | Existing Ninja trees and Product artifact directory; no media. |
| Reporting Requirements | Explain intentional failure-path retention, test limits and unresolved T7 qualifications. |
| Stop Conditions | Fix requires editing an excluded Shared component. |
| Exit Criteria | Review actual diff and tests, update affected EXEs, commit and push complete P; T7 stays open. |
| Original Owner Request | Implement MyRaidenII autonomously without the four Shared source/test pairs. |
| Similar-Issue Sweep | Check unbound private-destroy failure and the normal and construction-failure cleanup paths. |

Executor evidence: Emulator Product retains its objects when Machine shutdown
or UI destruction fails. If MyRaidenII's existing binding still points to the
Emulator Machine on return, its local fallback now returns failure without
destroying the private Machine or freeing the callback context. After an
unbound private-destroy failure, it likewise returns without freeing the
context. The objects intentionally remain allocated until process exit; this
is failure containment, not a claim that shutdown succeeded. The unchanged
normal path releases them. The existing Product fixture now injects both a
retained binding and a failed private destroy, checks no private object was
destroyed prematurely, and then explicitly releases its fake test objects.
This is a simulated failure test, not a native worker-failure reproduction.

MyRaidenII's 13 unit tests pass on each architecture using the existing Ninja
graphs. Both Product EXEs were rebuilt and deployed; PE widths were checked.
Their SHA-256 values are x64
`365f1c8a6c3a9f6387cde0a3572d2752a42cb2909315f9367a20062d4a102106`
and x86 `ae1ccf6b58642d222eb28ba274e4c05aeaee787b5dbeb62083fb4df347b7f83a`.
The retained-binding case and the unbound destruction error do not imply a
fix for S79. No Shared source/test was modified; desktop, audio listening,
complete gameplay and release qualification remain open.

## M1 T7 S106 — Closed

Coordinator reviewed P1 `4497b138b`, the old-address negative control,
dual-width Product unit results and deployed artifact identities. This closes
the scoped callback correction, not the S79 input fence or T7 qualification.

| Field | Required record |
| --- | --- |
| Identifier Mode | T7 continuation; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorizes autonomous MyRaidenII fixes; Lib, Emulator, X86 Core and X86 IBMPC source and tests are excluded. |
| Objective | Correct the Product hotkey callback's Session-provider context handling and verify actual lifecycle request routing. |
| Non-goals | No Shared edits, extra provider, input-fence claim, new public interface or unrelated product changes. |
| Reference Baseline | Session invokes the callback with command.context, which Product sets to the embedded monitor provider. The current hotkey callback incorrectly interprets that address as its enclosing Product composition. The existing unit stub only checks that the resulting pointer is non-null. |
| Candidate Proposal | Treat the callback context as the monitor provider and pass that exact pointer to the existing lifecycle request helper; strengthen the existing Product fixture to check pointer identity and pause/resume requests. |
| Files And ABI Surface | MyRaidenII Product composition, its existing composition smoke test and task record; no public API change. Estimated production +2/-2, test +8/-1, documentation +20. |
| Applicable Rules | Product architecture, coding and UX; shared execution and documentation rules. |
| Verification | x64/x86 affected Product units and builds, relevant lifecycle regression; rebuild and deploy MyRaidenII dual-width EXEs when production changes, review and push complete P. |
| Asset Needs | Existing build graph and product assets; no ROM content publication. |
| Reporting Requirements | Distinguish callback identity regression from unresolved pause-input FIFO and desktop qualification. |
| Stop Conditions | Correct implementation demonstrably requires an excluded Shared change. |
| Exit Criteria | Fix and tests reviewed, relevant builds and checks pass, affected artifacts delivered, full P committed and pushed; T7 remains open. |
| Original Owner Request | Implement MyRaidenII autonomously without modifying the four named Shared source/test pairs. |
| Similar-Issue Sweep | Inspect the other callbacks for the same context misunderstanding. |

Executor evidence: Session calls the registered hotkey using `command.context`,
which is the embedded monitor provider. The old handler cast that address to
the enclosing composition and passed a different address as a provider;
the real lifecycle helper may read its callback fields. The handler now passes
the actual provider directly. The existing Product smoke asserts exact pointer
identity and both running-to-pause and paused-to-resume requests. Restoring
the old address calculation temporarily caused the x64 assertion to fail;
restoring the fix made it pass. The runtime notification already converts the
provider context via `monitor->context`; the other registered callbacks are the
Emulator provider functions and receive the provider directly.

The existing Ninja trees built the Product and focused test on x64 and x86;
the complete MyRaidenII unit selection passed 13/13 on each architecture.
The resulting dual-width EXEs were deployed to the existing MyRaidenII assets;
PE formats were verified. SHA-256: x64
`a5eb77a029aeed43827b4e6744633f5a43ffa56eb1ab581e25925ca0460d96f8`;
x86 `6cb29ae504fb624a6caece00c950b8e031bcb8c7b0f0b50544cbb4b5d420c67d`.
This fixture uses a lifecycle-helper stub and does not prove the desktop
hotkey, audible audio or the separate S79 input FIFO ordering. No Shared source
or test was changed, and no complete-game qualification is claimed.

## M1 T7 S105 — Closed

Coordinator reviewed P1 `93c9b928f`: the bounded probe was intentionally
stopped after returning to attract and is not a completed gameplay
qualification. Temporary instrumentation was restored; T7 remains open.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S104; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorizes autonomous MyRaidenII implementation, reference L2 models and background probes; Lib, Emulator, X86 Core and X86 IBMPC source and tests are excluded. |
| Objective | Determine whether one credited game using continuous fire and bounded movement reaches a first boss or stage transition. |
| Non-goals | No shared changes, guest-state manipulation, extra credits or starts, protected payload publication, or false gameplay qualification. |
| Reference Baseline | S103 verified credit and game introduction and S104 verified movement with combined fire, but S97 used repeated credits and cannot identify one continuous game. |
| Candidate Proposal | Temporarily instrument the existing selected-set x64 probe to send one coin/start, hold fire and alternate ordinary left/right inputs, and save eight bounded frames for inspection. |
| Files And ABI Surface | Existing MyRaidenII integration probe and staging wrapper temporarily, product task record; no production/public API modification unless separately evidenced. |
| Applicable Rules | Product source policy, architecture, coding and UX; shared execution and documentation; no source copying, protected payload or parallel runtime. |
| Verification | Owner ROM inventory and existing x64 Ninja graph; one background run budgeted for 240 million instructions and 15 minutes, ending early if screen evidence shows return to attract; review available screens and counters without treating early termination as success, restore and rebuild the probe and remove staging. |
| Expected Markers | At most one coin and start, continuous fire/movement schedule, sampled scenes, bounded result and explicit checkpoint limitations. |
| Asset Needs | Existing owner archive and temporary task-owned external images, removed after inspection; no ROM or screenshots committed. |
| Reporting Requirements | Record schedule, visible checkpoint evidence, failures, cleanup, desktop, sound and Session limitations. |
| Stop Conditions | Missing verified media or a necessary correction demonstrably requires prohibited shared changes. |
| Exit Criteria | Actual evidence and diff reviewed, temporary instrumentation restored and rebuilt, files cleaned, records committed and pushed; T7 remains open absent all required qualification. |
| Original Owner Request | Implement MyRaidenII autonomously without modifying the four named Shared source/test pairs. |
| Similar-Issue Sweep | Distinguish one game from attract, boss encounter from defeat, first stage from completion, and PCM generation from audible playback. |

Executor observation: the x64 direct-driver probe was budgeted for 240 million
instructions and sent only one scheduled coin/start followed by held fire and
alternating horizontal movement. At approximately 60 million instructions,
the sampled screen showed an active aircraft, projectiles, an explosion and
1UP score 3,770. At approximately 90 million the screen showed score 7,940,
`CREDIT 0` and `INSERT COIN`; at approximately 120 million it showed the
copyright/startup visual rather than an active player HUD. This indicates the
single-credit attempt had returned to an attract/startup sequence; it does not
establish a stage or boss completion. Continued sampling of the resulting
attract sequence would not prove the objective, so the coordinator stopped the
identified task-owned process after that checkpoint. The wrapper reported its
expected nonzero child termination, not a completed 240-million-instruction
pass; therefore final counters, exact event counts and absence of provider
failure for this run are not claimed.

The diagnostic bypassed Session and did not drain PCM; it does not qualify
desktop input, pause ordering, audible sound or the remainder of a game.
Its automatically staged images were removed by wrapper cleanup, the three
inspected converted frames and empty external task directory were deleted,
temporary source/tool changes were restored exactly, and the original x64
probe rebuilt. No production, test, shared or EXE change is retained. A later
attempt needs a more effective legitimate play strategy or user-driven play;
no guest-state bypass or repeated credits should be used to claim a single
game reached a stage checkpoint.

## M1 T7 S104 — Closed

Coordinator reviewed P1 `00779bcd8`, the matched frame observations, restored
probe and temporary cleanup. The evidence supports rightward response to the
combined direct-driver input, not isolated fire or production Session control.
T7 remains active.

## Archived Packet — M1 T7 S104

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S103; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorizes autonomous MyRaidenII work and background probes; Lib, Emulator, X86 Core and X86 IBMPC source and tests are excluded. |
| Objective | Determine whether movement and fire produce observable player-controlled behavior after the verified coin/start transition. |
| Non-goals | No shared edits, protected payload publication, guest bypass, fabricated stage or release qualification. |
| Reference Baseline | S103 obtained a paired credit and player introduction but did not issue or qualify movement or fire. |
| Candidate Proposal | Temporarily instrument the existing selected-set x64 probe for matched coin/start runs, applying right and fire to only one case and sampling frames at matched vblanks. |
| Files And ABI Surface | Existing MyRaidenII integration probe and staging wrapper temporarily, product task records; no production or public interface change without evidence. |
| Applicable Rules | Product source, architecture, coding and UX; shared execution and documentation; preserve one actual driver input and graphics route. |
| Verification | Use owner ROM inventory, existing x64 Ninja graph and two background 45-million-instruction runs capped at 15 minutes; compare input edges and sampled images, restore and rebuild the probe, remove external staging, review and document. |
| Expected Markers | Matched pre-movement scene, reported press/release and visible position or firing differences; honest distinction between control, Session and complete gameplay. |
| Asset Needs | Existing owner archive and task-owned external temporary frames, removed after review; no protected content committed. |
| Reporting Requirements | Record input schedule, observation, validation, cleanup and unresolved gameplay, audio and desktop coverage. |
| Stop Conditions | Required media unavailable or correct implementation demonstrably requires prohibited shared changes. |
| Exit Criteria | Matched observations and actual diff reviewed, original probe restored and rebuilt, temporary files removed, record committed and pushed; T7 remains open. |
| Original Owner Request | Implement MyRaidenII autonomously without modifying the four named Shared source/test pairs. |
| Similar-Issue Sweep | Differentiate movement, firing, delayed response, Session delivery, stage progress and audio qualification. |

Executor observation: two x64 direct-driver runs completed 45,000,000
instructions and 2,649 vblanks each. Both sent one coin and one start using
the S103 schedule. Only the experimental case pressed right and Z at vblank
1700, releasing both at 2000. At 1650 and 1750 the two frame files were
byte-identical. At 1850, 1950 and 2100 their hashes differed. Visual review
of 1850 and 1950 showed the control airplane near the center, while the
experimental airplane had moved toward the right edge and projectile-like
pixels were visible above it. This supports rightward response to the combined
input and is consistent with firing; because right and Z were varied together,
it is not an independent proof of the Z button. Both cases had zero Board/COP
provider failures and zero rejected OKI selections. Their diagnostic PCM queue
was not drained; its overflow does not qualify or disqualify Product playback.

This bounded run bypasses Session and does not qualify desktop input, pause
ordering, other controls, stage/boss, game-over/restart or audible output.
The temporary integration-probe and wrapper changes were restored exactly, the
original x64 probe rebuilt, and fourteen task-owned frames/images and the two
empty external directories removed. No production, test, shared or EXE change
is retained. The remaining control evidence should isolate fire and exercise
the real Session route instead of treating this direct-driver comparison as a
complete input qualification.

## M1 T7 S103 — Closed

Coordinator reviewed P1 `07b65efd9`, the paired observations, restored probe,
and temporary cleanup. Coin and start have bounded direct-driver evidence;
player control, production Session and complete gameplay remain unqualified.
T7 stays active.

## Archived Packet — M1 T7 S103

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S102; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorizes autonomous MyRaidenII work and background probes; Lib, Emulator, X86 Core and X86 IBMPC source and tests are excluded. |
| Objective | Distinguish an accepted coin and start transition from attract-mode animation using matched visual checkpoints. |
| Non-goals | No shared edits, protected payload publication, guest bypass, fabricated gameplay or release claim. |
| Reference Baseline | S102 sent one coin and start but its sparse later frames cannot distinguish actual play from attract mode. |
| Candidate Proposal | Temporarily use the existing startup probe for matched no-input and single coin/start runs, capturing five frames at the same vblank points around the two input windows. |
| Files And ABI Surface | Existing MyRaidenII integration probe and staging wrapper temporarily, plus product task records; no production or public interface modification. |
| Applicable Rules | Product source, architecture and coding; shared execution and documentation; one execution and graphics path, no imported code or protected payload. |
| Verification | Use verified owner ROM and existing x64 Ninja graph; run each case in the background at 30 million instructions with a 15-minute limit, inspect matching frame points, restore and rebuild the probe and remove task-owned staging. |
| Expected Markers | Identical pre-input screen, distinct or matching credit and start displays, delivered input windows, complete execution and honest visual conclusions. |
| Asset Needs | Existing external selected-set archive and task-owned temporary image directories, removed after review; no screenshots or ROM committed. |
| Reporting Requirements | Report exact schedule, per-case observations, cause if identified, retained changes, cleanup and unresolved desktop/input/gameplay limitations. |
| Stop Conditions | Verified required media unavailable or a required correction demonstrably needs prohibited shared changes. |
| Exit Criteria | Paired observations, limits and actual changes reviewed, temporary edits restored and original target rebuilt, documentation checked, committed and pushed; T7 remains open. |
| Original Owner Request | Implement MyRaidenII autonomously without changing the four named shared source/test pairs. |
| Similar-Issue Sweep | Differentiate coin acceptance, start acceptance, actual control, game-over, Session ordering and sound qualification. |

Executor evidence: both x64 direct-driver cases completed 30,000,000
instructions, with 1,724 vblanks without input and 1,729 with input. At
vblank 1190 their frame files had identical SHA256. The input case pressed and
released coin at vblank 1200/1230 and start at 1260/1290; all four edges were
delivered and each asserted window saw 98 coin-register reads. At vblank 1245
the input case visibly showed `CREDIT 1`, while the control case was still at
the title. At 1305 the input case showed the red airplane's runway introduction;
at 1380 and 1600 it showed the airplane on the runway and then departing, with
the one-player HUD. Frame hashes differed between the two cases after input.
This paired observation supports coin acceptance and a start-triggered game
introduction, not player control or stage completion. Both cases reported zero
Board/COP provider failures and zero rejected OKI selections. Neither case
drained the probe's PCM queue, so its overflow is not a Product audio result.

The probe used the Machine driver directly, not Session or desktop input; S79,
movement/fire, stage/boss, game-over/restart and audible output remain
unqualified. Temporary probe and staging-wrapper edits were restored exactly,
the original x64 probe rebuilt, and all twelve task-owned frame files and
images and both empty external staging roots removed. No production, test,
shared or executable change is retained. The next appropriate comparison is
an input-versus-no-movement matched run after the verified start transition,
with visual plane position and input-delivery checkpoints.

## M1 T7 S102 — Closed

Coordinator reviewed P1 `581b5a3ba`, the recorded observation, restored probe
and task-owned temporary cleanup. The evidence is a bounded direct-driver
observation, not gameplay or release qualification; T7 remains active.

## Archived Packet — M1 T7 S102

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S101; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized autonomous product work and background probes; Lib, Emulator, X86 Core and X86 IBMPC source and tests are excluded. |
| Objective | Identify selected-set screen states following exactly one ordered coin/start input and sustained fire, without repeated credits or a scripted guest bypass. |
| Non-goals | No shared changes, protected payload publication, new production input path, physical-hardware accuracy claim or false full-game qualification. |
| Reference Baseline | S100 established later digest divergence but did not identify screens; S97 observed play with repeated coin/start and cannot establish one continuous game. |
| Candidate Proposal | Temporarily instrument the existing x64 selected-set integration probe to save four bounded frame samples outside Git while sending one coin, one start and fire; inspect frames and restore the probe. |
| Files And ABI Surface | Existing MyRaidenII integration probe and its staging wrapper temporarily, product task record; no production or public API change unless separately evidenced and admitted. |
| Applicable Rules | Product source policy, architecture, coding and UX; shared execution and documentation; no protected data retained or committed. |
| Verification | Use the existing Ninja graph, verified external ROM inventory, 80 million instruction and 15-minute bounded background run; inspect the four temporary frames, restore and rebuild the original probe, and check documentation and diff. |
| Expected Markers | Exactly one coin and one start, delivery counters, sampled screens and terminal status; distinguish observed gameplay from attract mode and stage completion. |
| Asset Needs | Existing owner-provided ROM archive; task-owned temporary external staging and frame files; no ROM or screenshots committed. |
| Reporting Requirements | State the input schedule, screen observations, execution limits, cleanup and unverified desktop/audio/gameplay boundaries. |
| Stop Conditions | Missing verified media or an actual scoped correction requires prohibited shared modification. |
| Exit Criteria | Review the completed observations and real diff, remove temporary material, restore the original probe and push the task record; T7 remains open. |
| Original Owner Request | Implement MyRaidenII autonomously without changing the four named shared source/test pairs. |
| Similar-Issue Sweep | Distinguish initial attract, credit acceptance, actual game, game-over and possible continuation; direct driver input does not qualify Session ordering. |

Executor observation: the x64 direct-driver run completed all 80,000,000
instructions and 4,794 vblanks. The one coin press/release occurred at
vblank 1200/1230, the one start press/release at 1260/1290, and fire was held
after the start release. The probe reported all four edges and 98 coin-register
reads in each asserted window. At the four approximately 20-million-instruction
samples, inspection showed the RAIDEN II title, a battle scene with GAME OVER,
another battle scene, and a battle scene with GAME OVER and CREDIT 0. The frame
digests were `6b0996ad1b94b410`, `76d6f5ea345b1683`, `8c118a87aa6b9ba5`,
and `977317ccd04b328a`. Board and COP provider failures and rejected OKI
selections were zero. The bounded probe did not drain PCM, so its overflow is
not evidence of Product audio loss.

These observations establish delivery and visible state changes, but neither
identify an unambiguous credit-to-play transition nor prove that the GAME OVER
frames are not attract mode. They do not establish player movement, stage/boss,
restart, desktop output or audible playback. Unlike S97 no further coin/start
inputs were injected. The probe bypassed Session, so it does not resolve S79.
Temporary probe and staging-wrapper edits were restored exactly and the x64
probe rebuilt; all eleven temporary frame/image files and the empty task-owned
external directory were removed. No production, test, shared or EXE change is
retained. The next gameplay evidence needs a checkpoint immediately before and
after each coin/start and a matched no-input control, rather than treating a
later scene or score as proof of a player-controlled game.

## M1 T7 S101 — Closed

Coordinator reviewed implementation P1 `14ba29fe1`, including the actual
source, test, documentation and artifact changes. The scoped L2 boundary and
regressions are accepted; no Shared files changed. T7 remains active and its
gameplay and release qualification are not complete.

## Archived Packet — M1 T7 S101

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S100; one person executes and reviews. |
| Admission And Approval | Owner authorized autonomous product work and external emulator L2 references; Lib, Emulator, X86 Core and X86 IBMPC source and tests are excluded. |
| Objective | Correct and test the selected sprite compositor's multi-tile boundary behavior. |
| Non-goals | No shared change, protected media publication, copied external code, or claim of game completion or hardware-exact behavior. |
| Reference Baseline | A nonzero 16-bit sprite tile plus its multi-tile offset can exceed the sprite stream count and fail an entire frame. External renderer behavior wraps each resulting tile to its graphics element count. |
| Candidate Proposal | Apply the L2 boundary at the existing compositor before the strict graphics pixel reader; retain the zero-start descriptor rule and the single rendering path. |
| Files And ABI Surface | MyRaidenII Core video, existing graphics unit and task records; rebuild the two product artifacts; no public interface. |
| Applicable Rules | Product source policy, architecture and coding, shared execution and documentation; independently implement the finite L2 behavior. |
| Verification | Reproduce with an existing synthetic graphics test before fixing; build and run MyRaidenII unit tests for both architectures, verify deployed EXEs and run bounded product integration where available. |
| Expected Markers | The last sprite tile and wrapped tile zero render as distinct expected pixels; invalid low-level direct indices remain rejected. |
| Asset Needs | Synthetic unit data; existing external selected-set assets only for bounded integration and no protected content committed. |
| Reporting Requirements | Record code diff, provenance, tests, artifacts, unverified gameplay and desktop boundaries. |
| Stop Conditions | A correct local fix demonstrably needs a prohibited shared change or unavailable protected media is necessary for a claimed validation. |
| Exit Criteria | Review and record the independently implemented boundary, regressions, artifact identity, cleanup, commit and push; T7 remains open. |
| Original Owner Request | Continue MyRaidenII autonomously without changing the four specified shared source/test packages. |
| Similar-Issue Sweep | Check zero descriptors, flips and the direct pixel-reader bound; inspect other tile consumers rather than blindly wrapping them. |

Executor evidence: MAME commit `5dd18911423f0530072ff30d34fa9748a8c5a220`,
`src/mame/seibu/sei25x_rise1x_spr.cpp` and `src/emu/drawgfx.cpp`, was
inspected read-only on 2026-10-22. The finite L2 fact adopted is that a
nonzero starting sprite index is advanced for each tile and each resulting
index is resolved within the graphics element count; this is not proof of
silicon-exact behavior. No reference source or data was imported. The existing
test now creates tiles 65535 and 0 with different colors. It failed before the
local change and passed afterwards. The existing strict direct pixel reader
still rejects an out-of-range tile; zero-start descriptors and existing flip
tests remain unchanged. Character tiles use 12-bit indices against 4096 tiles;
background banks yield indices within the 32768 available tiles, so those
paths do not need this sprite-specific wrap.

The x86 and x64 product and test trees were rebuilt in the existing Ninja
graphs. Product-owned unit tests passed 13/13 per architecture. Both deployed
EXEs passed the selected-set background Product/Console startup probe, using
the x64 harness against the respective executable; their PE formats were
verified. The x64 SHA256 is
`de4315a5398eee03be1fb3ad53d1a390ea1948d624839afc4dfc42a707e1d286`;
the x86 SHA256 is
`11dc2d5ce540a253aba5d748c7458ee2b42776ed22f310def7b2e51d8c988a8d`.
Temporary staging was removed. Documentation governance and `git diff --check`
passed. Source/test line counts are +16/-2, net +14 (`git diff --numstat`);
no shared files or API changed. The synthetic boundary has not been observed
in real gameplay. These probes do not qualify real desktop controls, audio
listening, stage completion, game-over or restart; T7 remains open.

## M1 T7 S100 — Closed

Coordinator reviewed P1 `6bf762487`, the two completed probe outputs, the
restored diagnostic source and its rebuilt target. The retained change is
documentation only, and the narrower observational limits below remain.
The gameplay and release requirements of T7 are not closed.

## Archived Packet — M1 T7 S100

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S99; one person executes and reviews. |
| Admission And Approval | Owner authorized autonomous MyRaidenII implementation and background probes; Lib, Emulator, X86 Core and X86 IBMPC source and tests remain excluded. |
| Objective | Establish whether ordinary coin and start input causally changes the selected game's later behavior, rather than mistaking attract-mode play for a controlled game. |
| Non-goals | No shared changes, game-state bypass, protected media publication, fabricated stage completion or desktop/audio qualification. |
| Reference Baseline | S97 observed apparent play and game-over screens without a matched no-input control; S75's earlier short pair was indistinguishable. |
| Candidate Proposal | Run one matched no-input and one timed ordinary coin/start selected-set probe using the same bounded instruction budget and four existing frame and sound observations; temporarily change only the owned diagnostic's input schedule. |
| Files And ABI Surface | MyRaidenII integration probe only temporarily, existing wrapper and product task documentation; no public interface or production change unless a demonstrated local defect is separately incorporated. |
| Applicable Rules | Product source policy, architecture, coding and UX; shared execution and documentation; one owner, protected media remains external. |
| Verification | Use the existing x64 Ninja graph and hidden staging wrapper, compare the two completed observations and input delivery counters, restore the probe and rebuild, inspect actual changes, and perform documentation and cleanup checks. |
| Expected Markers | Same frame sampling budget and startup state; explicit four input edges and actual register reads; matching or diverging frame and sound observations reported without overclaiming a stage or gameplay. |
| Asset Needs | Owner archive and existing verified inventory, read-only external staging under the diagnostics root; no ROM data, image or trace committed. |
| Reporting Requirements | Give probe budgets, control times, outcome and limits, cleanup and exact retained changes. |
| Stop Conditions | Missing or inconsistent verified media, timeout without a completed result, or a fix requiring prohibited shared changes. |
| Exit Criteria | The paired comparison and evidence are reviewed, temporary code and media cleaned, original probe rebuilt and the bounded record committed and pushed; full-game T7 remains open. |
| Original Owner Request | Implement MyRaidenII with reasonable L2 sources, no prohibited shared edits and all long runs in background. |
| Similar-Issue Sweep | Distinguish causal input response from attract animation, queue/desktop behavior, game-over, full-stage and audible playback. |

Both x64 background probes completed their 80,000,000-instruction budgets.
The no-input and coin/start cases produced the same first sampled frame
digest (`6b0996ad1b94b410`); their later three digests differed:
`0530ccc53a6d6a1b`, `7e385958872c37d3`, `1842300721b75880` versus
`3172a1c4cefd8875`, `522b739f42b45f25`, `234bb7a2fb2add1b`. The input run
confirmed all four coin/start edges at vblanks 1200/1230/1260/1290, with
98 coin-register reads in each asserted window. Both cases had zero recorded
Board/COP provider failure, zero sound unsupported category and zero rejected
OKI sample selections. Sound traffic also differed. The observation supports
that this ordered input changes guest behavior after an identical early
checkpoint; it does not identify the resulting screens or prove an accepted
credit, user-controlled game, stage completion, audible playback or Session
queue ordering. Same instruction budgets do not mean equal guest ticks or
vblank counts; the latter were 4649 and 4784 respectively. Each probe bypasses
the production Session and its bounded PCM queue overflow reflects the probe
not draining audio, not a demonstrated Product dropout.

Both wrapper staging children and their empty task roots were removed; the
temporary four diagnostic timing constants were restored and the original x64
probe rebuilt. No Shared or production code and no Product executable changed.

## M1 T7 S99 — Closed

Coordinator reviewed P1 `086c4a3b0` and its actual one-file documentation
diff. No candidate production or test edits were retained; the original
targets were rebuilt on both host widths. The bounded reference probe and
single-run timing comparison do not establish real-game or audio qualification.
T7 and its recorded remaining requirements continue unchanged.

## Archived Packet — M1 T7 S99

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S98; one person performs coordinator and executor roles. |
| Admission And Approval | Owner authorized autonomous product work and independently researched L2 models; the named Lib, Emulator, X86 Core and X86 IBMPC source and test packages are excluded. |
| Objective | Investigate YM CSM timer-to-audio clock behavior and evaluate redundant pitch calculation work in the existing sound hot path. |
| Non-goals | No shared changes, second sound path, copied reference code or claim of hardware-exact synthesis or full game qualification. |
| Reference Baseline | The existing model samples a pending CSM source at 48 kHz; consecutive samples can keep the source asserted. A native YM sample clock and the host sample clock are different, so this observation alone does not establish that an extra key transition is correct. |
| Candidate Proposal | Compare the CSM reference behavior and evaluate bounded exponentiation for the existing equal-tempered calculation; retain neither speculative CSM changes nor an optimization without measured benefit. |
| Files And ABI Surface | Product-local sound implementation and existing sound unit, product records and preview EXEs as needed; no shared or public ABI change. |
| Applicable Rules | Product source, architecture and coding; shared execution, architecture and documentation rules; one guest clock, one mixer and independent implementation. |
| Verification | Compare the existing Sound unit before and after on both architectures and inspect actual diffs; require complete product units and preview identity checks only if a production change is retained; report measured timings without claiming host real-time performance. |
| Expected Markers | Explicit native-versus-host clock limitations, an evidence-based optimization decision, no speculative semantic change or second audio path. |
| Asset Needs | Synthetic sound program for the unit; existing owner-supplied external game media only for bounded follow-up if necessary; no protected bytes committed. |
| Reporting Requirements | State exact source and test changes, tests and deployment, the remaining sub-sample and listening limitations, and no full-game claim. |
| Stop Conditions | A correct scoped change demonstrably requires a prohibited shared edit; incorrect initial hypotheses are revised, not treated as blockers. |
| Exit Criteria | Review and record the reference and candidate results, restore all temporary production/test changes and builds, and retain the unresolved CSM fidelity limitation; no artifact refresh is needed when production is unchanged. |
| Original Owner Request | Implement MyRaidenII autonomously using external implementations as L2 references without modifying the four specified shared source/test pairs. |
| Similar-Issue Sweep | Check consecutive triggers, no-trigger release, simultaneous ordinary held keys, timer disable and reset. |

The initial suggestion to force an off/on transition at every consecutive
host sample is not yet justified. The inspected 86Box checkout
`4fef696a4eead1d55a28d6ac0e5bd2864e5454da`, `src/sound/ymfm/ymfm_fm.ipp`
and `ymfm_opm.h`, models CSM as one source ORed with other key sources, clears
that source after a native operator preparation, and uses 32 operators with
prescale two. Consecutive native CSM assertions may therefore keep the combined
key state asserted. This is independently inspected L2 behavior, not an
implementation or table import. A fixed 48 kHz host observation cannot alone
prove a missing native key edge; a distinguishing native-clock case is needed
before changing the model. A temporary standalone reference harness used the
same revision with a 64-clock-per-native-sample timer adapter and synthetic
register writes. Timer A periods of 64, 128 and 192 clocks each yielded a
continuous waveform after their respective initial delays, rather than an
obvious phase reset at every overflow. Inspection explains a qualification:
the reference's operator preparation is conditional on modified channels or
an infrequent refresh, so clearing its live CSM source is not in itself proof
of a falling key edge on the next sample. This L2 result contradicts the
previous blanket claim that every overflow must audibly retrigger; it does not
prove silicon behavior. A second independently inspected JT51 input combines
Timer A overflow with the direct-key source at its native processing cadence;
the difference between those reference models needs reconciliation. The
temporary harness contained no external source or ROM bytes and was removed.

The existing pitch loop's semitone multiplication was temporarily replaced
with exponentiation by squaring, with two additional high/low octave cases in
the existing Sound unit. Both widths compiled and passed that expanded unit.
With exactly the same expanded x64 test and sequential executions, the old
code took 1.32 seconds and the candidate 1.33 seconds. This coarse single-run
comparison does not establish a meaningful improvement or real-game speed;
therefore both candidate edits were removed. The original code and tests were
rebuilt on both architectures. Actual tracked changes are documentation only;
the two existing deployed Product binaries are unchanged. S79 input ordering,
complete gameplay, actual audio listening and the CSM fidelity limit remain
open. The next batch should prioritize real gameplay qualification and actual
product-local issues over another speculative CSM or microbenchmark change.

## M1 T7 S98 — Closed

Coordinator actual-change review accepts P1 `613752f21`: the frame marker is
local to the sole Machine adaptation, advances only after successful copy,
and is invalidated after successful reset. The existing unit distinguishes
unchanged epochs, failure/retry, next VBlank and reset; dual-width units and
the bounded Product checks below pass. This is not a measured host-speed,
desktop, audio or full-game qualification. No specified Shared component was
changed. T7 and the recorded S79 input-ordering gap remain open.

## Archived Packet — M1 T7 S98

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S97; one person performs coordinator and executor review. |
| Admission And Approval | Owner approved autonomous MyRaidenII work; no Lib, Emulator, X86 Core or X86 IBMPC source or test changes are permitted. |
| Objective | Eliminate redundant full-frame composition between guest VBlank events in the MyRaidenII Machine adapter. |
| Non-goals | No Shared changes, guest timing changes, additional rendering path, frontend-specific frame policy, or claim of real-time performance without measurement. |
| Reference Baseline | The Emulator worker calls the existing driver copy-frame callback at execution safe points; MyRaidenII runs in 256-instruction quanta and currently copies and rotates a complete frame on every callback, regardless of the existing Board VBlank counter. |
| Candidate Proposal | Compare the Board's existing VBlank observation with the last successfully composed frame in the single Machine driver; return no new frame within the same VBlank, preserve first-frame and reset publication, and advance the marker only after successful composition. |
| Files And ABI Surface | MyRaidenII Machine driver and its existing unit test, product records and two preview EXEs as required; no public API or Shared changes. |
| Applicable Rules | MyRaidenII architecture and coding, shared execution and documentation; use one existing render path and Board guest clock, preserve failure and reset semantics. |
| Verification | Demonstrate repeated-callback, next VBlank, failed composition/retry, failed observation and reset behavior in the existing unit; x86/x64 build and MyRaidenII units, Product smoke, preview identities and applicable governance checks; measure any speed claim separately. |
| Expected Markers | One initial image and at most one image per observed VBlank; same-epoch requests do no frame conversion; failures do not advance the marker; reset permits a fresh image. |
| Asset Needs | Synthetic unit data; existing external selected-set media only for relevant background integration, with cleanup and no payload committed. |
| Reporting Requirements | Give actual source/test line changes, exact dual-width results, deployment and performance limits, and distinguish this fix from unresolved pause ordering and full gameplay. |
| Stop Conditions | Correct frame publication requires a prohibited Shared change or a different ownership contract. |
| Exit Criteria | Local production and test changes verified, reviewed, packaged and pushed; T7 remains open until full gameplay and release qualification. |
| Original Owner Request | Implement MyRaidenII autonomously without changing the four specified Shared source/test packages. |
| Similar-Issue Sweep | Check initialization, reset, unchanged frame, next VBlank, observation and conversion failures, and lifecycle publication behavior. |

The driver now records the VBlank count only after a successful existing frame
copy and rotation. Repeated callbacks during that count report no new frame;
creation and successful reset invalidate the marker for a first frame. The
existing driver unit fails against the old path and passes with the change,
including failed observation, failed conversion and retry, next VBlank and
reset. This changes no guest time or Shared source/API. Tracked production
diff: +8/-0; existing test: +26/-1 (net code +33); no additional test binary
or rendering path. The marker records publication progress, not a second
guest clock. Actual host frame rate and desktop presentation are not measured.

The x64 and x86 MyRaidenII unit suites each passed 13/13. Both preview EXEs
were rebuilt and stripped; PE identities are x86-64 and i386. Their SHA-256
values are `28d479f7553c478336dda975f79a27a8fc1793fa3c12200e4bd5b7bfb7fecd94`
and `aecee32c1bc9f7d256a9b8460c9be3ce8f832a2245e8700713e3149c328631f2`.
The existing x64 Console helper exercised each Product's start, pause, resume,
stop and exit with staged external media. Its existing contract does not
verify child exit status or prove Window rendering, audible sound, sustained
gameplay or S79 input-fence behavior; those remain open. Temporary media were
removed by the wrapper. This is an in-scope efficiency fix, not T7 completion.

## M1 T7 S97 — Closed

The coordinator reviewed diagnostic P1 `0a43d0745`, the bounded observations,
the restored probe and actual one-file documentation diff. The gameplay and
pause-boundary limits below remain T7 requirements; the run is not release
qualification. Documentation governance and whitespace checks passed. No
Shared component, product source, test or executable changed.

## Archived Packet — M1 T7 S97

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S96; one person performs coordinator and executor review. |
| Admission And Approval | Owner authorized autonomous MyRaidenII implementation and L2 reference models; Lib, Emulator, X86 Core and X86 IBMPC source and tests remain unchanged. |
| Objective | Investigate the remaining real-game and input-lifecycle gaps and implement a locally owned correction when supported by evidence. |
| Non-goals | No Shared edits, protected payload in Git, copied reference implementation, speculative hardware-accuracy claims, or second input path. |
| Reference Baseline | S94 reached gameplay but did not establish a boss checkpoint; S79 demonstrated queued input ordering across pause and resume. |
| Candidate Proposal | Inspect the actual Product, Machine and existing FIFO contracts; run a bounded real-set probe with ordinary fire, movement and coin/start input, capturing temporary frames for stage/boss review after S96; investigate any reproducible product-local failure. |
| Files And ABI Surface | MyRaidenII source, existing tests, documentation and artifacts as necessary; no Shared/public interface expansion. |
| Applicable Rules | Product source policy, architecture and coding; shared execution and documentation; preserve unrelated changes. |
| Verification | Run a time-bounded x64 selected-set gameplay diagnostic and inspect its temporary frames and failure counters; restore temporary probe changes and rebuild it. For any production correction, demonstrate the failing case before and after, perform relevant x86/x64 builds and tests, and qualify affected deployed artifacts. Record precisely what remains unverified. |
| Expected Markers | A reproducible causal result and evidence-backed correction, or a documented specific remaining limitation without falsely claiming completion. |
| Asset Needs | Existing external owner-provided selected-set assets for bounded probes; synthetic input for regression. Use the existing x64 Ninja tree and task-owned temporary directory, with a 240-million-instruction and 15-minute limit. |
| Reporting Requirements | Explain cause, exact scope, validation, cleanup and remaining gameplay, audio and desktop gaps. |
| Stop Conditions | Required behavior cannot be established or correctly implemented without changing prohibited Shared components. |
| Exit Criteria | Actual changes and checks reviewed, relevant artifacts delivered and committed; no claim that T7 is complete without its full qualification. |
| Original Owner Request | Continue independently without modifying the four named Shared source/test pairs. |
| Similar-Issue Sweep | Check pause, resume, queued and delivered input ordering alongside normal game input. |

The x64 real-set diagnostic completed 240,000,000 instructions and 14,483
vblanks. It drove the existing Machine driver directly: fire held after
vblank 1350, left/right alternated every 120 vblanks, and coin/start were
pulsed after vblank 1800. Four temporary frames showed: an apparent attract
or waiting screen; active play with a score of 4,370; GAME OVER with a large
enemy; and GAME OVER with a score of 21,150 and a large enemy in an explosion.
The repeating coin/start inputs mean these are not proven to be one continuous
game; neither a boss defeat nor a stage transition is established.

Board and COP provider failures and rejected OKI sample selections were zero.
Sprite-protection `rejected=6453` counts the existing off-screen visibility
cull, not a provider error; source review confirmed this distinction. The
probe does not drain PCM during the run and reported 12,542,505 dropped
frames, so it does not establish normal Product playback or an audio defect.
It also bypasses the Session FIFO and cannot qualify S79. Temporary code and
frames were removed and the original probe rebuilt. Stage/boss completion,
end/restart, x86 real-set comparison, desktop input and audible audio remain
open; no product code changed.

## M1 T7 S96 — Closed

The coordinator admits a bounded selected-board Video overlap investigation
and, if the independently checked comparison establishes the gap, repair.
The existing compositor draws sprites independently per priority phase. The
inspected MAME Raiden II path draws a single raw sprite image before applying
its priority phases, suggesting that overlapping descriptors of different
priorities must first resolve one frontmost sprite. The exact sprite overwrite
and transparent-pen rules must be verified before changing the renderer.

The reference comparison confirms that the selected Raiden II path resolves
one raw sprite image before its four applicable layer positions; the inspected
MiSTer SEI252 model (`27021027c5c3db226c5e77a27c5390022b8aa1f2`,
`rtl/sei252.sv`) likewise selects the first opaque descriptor by list order
before carrying its priority to the mixer. These are L2 references, not a
claim of hardware-exact rendering. The existing graphics fixture gained a
cross-priority overlap that failed before the local change. The one Video
compositor now resolves sprite order once and carries the selected priority in
the unused high byte of its working RGB destination until layer composition
finishes; it clears that byte before a successful frame is returned. No extra
buffer, persistent state, interface, or renderer was added. Reverse-priority
and transparent-front cases also pass; existing fixture coverage now checks
the sprite priority transition at background, midground, foreground and text
layers. Blend/shadow and the conflicting background-pen observations remain
separate and are not claimed fixed.

After relinking affected targets, MyRaidenII units passed 13/13 on each host
width. The x64 Console helper exercised the deployed x64 and x86 Product and
adjacent INI through start/pause/resume/stop/exit; the helper's independent x86
standard-handle failure is still unresolved and the helper does not itself
verify child exit codes. These checks are not real desktop, audio, stage/boss,
full gameplay, or owner acceptance. The updated stripped preview hashes are
`6af4dac94ce67c98f7ed2883bef14fc660d39279ab9f5899b6f2861a2dfa508d`
(x64) and `e9756c04120d2da7b02b498750650c4e08ddc9e19196f99108c09a9d0f1c6961`
(x86). PE headers confirm x86-64 and i386 respectively. Documentation
governance and whitespace checks passed. The source/test diff is 94 additions
and 29 deletions (net +65), of which 66 added lines extend the existing
graphics test. The Coordinator reviewed the actual P1 code, tests, records
and artifact diff. After P1, the independently rebuilt real-set probe ran
20,000,000 instructions per width, with identical frame digest
`ac25ef796f90ea94`, 1197 vblanks and no Board/COP provider failure or
rejected OKI selection. It reached a bounded probe budget, not a stage or
boss checkpoint; the staged external inputs were cleaned by the wrapper.
S96 is accepted as this bounded fix; T7 and all broader qualification remain
open.

## Archived Packet — M1 T7 S96

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S95; one person performs coordinator and executor review. |
| Admission And Approval | Owner authorized autonomous MyRaidenII implementation and independently derived L2 emulator behavior; Lib, Emulator, X86 Core and X86 IBMPC source/tests remain unchanged. |
| Objective | Verify and, if confirmed, correct the selected-board overlap of differently prioritized sprites in the one Video compositor. |
| Non-goals | No copied external source or tables, blend implementation, new renderer, Shared changes, protected data in Git, or unsupported whole-game claim. |
| Reference Baseline | MAME mame0289 f34f025 Raiden II draws one raw sprite bitmap before priority/layer mixing; current Video scans descriptors separately per priority. |
| Candidate Proposal | Confirm frontmost and transparency semantics against reference; extend the existing synthetic graphics test for cross-priority overlaps and layer occlusion, then make the smallest coherent independently written Video change if the test establishes a discrepancy. |
| Files And ABI Surface | MyRaidenII Core Video and existing graphics unit; Product artifacts and task records as required. No public Shared interface or other App. |
| Applicable Rules | Product source policy and architecture; shared execution, coding and documentation; preserve one renderer, source provenance, and honest L2 classification. |
| Verification | Demonstrate discriminating synthetic cases against the old and corrected compositor; build and run affected units and owned suite for x86 and x64; build/deploy and check both Product previews; run relevant selected-set Product integration; check actual diff and documentation gates. |
| Expected Markers | Frontmost sprite selection and transparent pixels agree with the observed reference independent of sprite priority; tile layers occlude only according to the selected sprite's priority. |
| Asset Needs | Synthetic pixels for unit tests; existing owner-supplied selected-set files for integration only; no ROM or screenshots retained. |
| Reporting Requirements | Record reference version, actual overlap semantics, code/test diff, dual-width results and all unqualified gameplay, sound and desktop behavior. |
| Stop Conditions | A correct repair would require prohibited Shared changes, copied protected data or an unsupported claim of exact hardware behavior. |
| Exit Criteria | Reference comparison and every admitted overlap case are resolved, relevant checks and preview artifacts completed, actual changes reviewed and pushed; T7 remains open. |
| Original Owner Request | Implement MyRaidenII autonomously without modifying the specified four Shared source/test pairs. |
| Similar-Issue Sweep | Check descriptor order, equal and unequal priorities, transparent top pixels, all tile boundaries, disabled layers and both output widths. |

## M1 T7 S95 — Closed

The local Sound receiver now returns high status bits set for both OKI
devices, while preserving the four live voice bits. The bounded L2 reference
is MAME release tag `mame0289` (`f34f025`), `src/devices/sound/okim6295.cpp`,
`okim6295_device::read`; no source or table was imported. This is not a
physical-hardware claim or evidence that the selected game relied on the
previous high-bit value. The existing synthetic sound-CPU test failed before
the repair and passes after it; it covers idle, active and stopped states and
the second device. Both-width 13/13 MyRaidenII unit runs passed; after the
last test-only extension, the sound unit passed again on both widths. Each
candidate Product built and the selected-set Product Console lifecycle smoke
passed once on each width. Documentation governance and whitespace checks
passed. Temporary ROM staging and empty diagnostic logs were removed.

The existing selected-set probe was rebuilt and ran once per width for
20,000,000 instructions with coin/start sequencing. Both returned OK with
matching neutral frame/PCM digests, 1205 vblanks, zero Board/COP failures,
zero rejected OKI selections and nonzero synthesized PCM. The probe discards
PCM and does not exercise desktop input, audio playback or the complete game.
Its owned external staging was removed after both processes exited.

S94's ignored-control counter counts empty voice masks, not busy-voice
failures; the existing write-disposition test covers that distinction.
No Shared files were modified. Real desktop listening, complete gameplay, S79
and final T7 qualification remain open.

The Product had still advertised the T6 revision despite T7 changes. The
Product-owned build target and banner now use `0.0.0007`. Both widths were
rebuilt and passed the 13 owned units and selected-set Product Console smoke.
The build-tree files are PE x86-64 and PE i386 respectively; their SHA-256
values are `01ffaf045651d2389d59d35ff117fcbe7db56a09949d81aac6cb23b30000b15c`
and `a01cac56817899893b6cfb20c1c62b6651e4fdc8938c285ed7b3c912095c9ede`.
They retain build symbols. Stripped developer-preview artifacts have now been
produced with the same source and identity. The T7 final release still requires
gameplay and owner acceptance; the developer-preview label does not claim it.

The preview artifacts are `myraidenii_0_0_0007_x64.exe` (SHA-256
`19badcc2fe9ce9eee14693876e01d88ca88cd93e88b1cbbc6c48723543adeef6`) and
`myraidenii_0_0_0007_x86.exe` (SHA-256
`01f6ce7278cac193224317172541d183445ab9dd6e51d2fdad97d2936d690d3e`).
PE width, stripped status and embedded banner were checked. The owner archive
was verified and its twelve required images placed in the existing external
asset tree without overwriting its PAL files; all extracted hashes match.
The new adjacent INI uses relative paths to that external tree.

The selected-set wrapper smoke passed against each stripped artifact using its
own temporary INI. A direct smoke of the actual artifact/INI pair observed
normal Product exit code 0 on both widths, and x64 helper exit code 0. The x86
helper printed its success marker but then exited with `0xc0000005`; under
GDB it stopped at `0xc0000008` in CRT exit cleanup after the marker. The
Shared Console helper does not inspect the child exit code, so an external
process handle was retained to observe the Product's exit. This is a failure
of the direct x86 test process and is not counted as a passed direct smoke;
its root cause remains unproven. No Shared repair is authorized by this task.
An additional controlled x86 diagnostic removed only the smoke's success
print, rebuilt it, and reproduced `0xc0000005`; the source and executable
were then restored. Thus the marker print alone is not the cause. Changing
the helper's working directory to the artifact directory also reproduced it.
The x86 smoke imports UCRT while the x64 smoke imports MSVCRT; this is a
toolchain difference, not proof of causation. Under 32-bit GDB, the first
observed exception remains `0xc0000008` at a file-handle query during CRT
exit; continuing terminated the process. The staged wrapper smoke previously
passed, so the conditions triggering the difference are not yet established.
The existing x86 `integration.pc-product-ini-identity-smoke`, which uses the
same Console helper and UCRT imports, passed once; this does not prove its
different command sequence is free of the problem. The MyRaidenII direct smoke
still crashed after a same-directory executable rename, and after copying the
same executable and equivalent relative external-ROM INI to a disposable build
directory. Thus neither release filename nor its directory alone explains
the failure. Both temporary copies were removed after the owned processes exited.
Further isolation temporarily reduced the owned smoke to `exit` alone: the
x86 helper still exited with `0xc0000005` after its success marker, without
starting the machine. The original command sequence was restored and rebuilt.
Running the full sequence with stdout and stderr redirected also reproduced
the failure, so it is not explained merely by writing to the caller's
console. These observations narrow the failure to the test process or its
environment; they do not establish the root cause or a product failure.
Using that same exit-only MyRaidenII helper against the deployed NXVM x86
program also produced the same helper exit failure. A control invocation of
the helper executable that returned without using the Console helper exited
normally; an invocation that only called `FreeConsole` also exited normally.
These controls implicate the exercised helper/host interaction rather than a
MyRaidenII-specific game command, but do not identify a single faulty call.
The temporary control branches were removed and the original helper rebuilt.
As an additional cross-width control, the x64 Console test helper ran the
complete start/pause/resume/stop/exit sequence against the deployed x86
Product and its actual adjacent INI, and exited 0. Together with the earlier
independent x86 Product exit-code observation, this verifies that sequence
under this control; it does not repair the x86 helper or establish gameplay,
desktop input, or audio playback qualification.
An additional temporary diagnostic captured the process standard handles
around the shared Console helper: on this host they changed from `4/8/12`
to `292/288/308` as the helper attached and freed the child Console. Restoring
the original three handles after the helper made this x86 direct smoke exit 0
in one run. This isolates a standard-handle restoration problem in the test
process, not in the game's machine execution. The diagnostic used native
Win32 calls and was removed; it is not an accepted production or test repair.
The current Types facade does not expose `SetStdHandle`, and the shared helper
and Types are outside the owner's permitted change surface. The x64-driver
control above remains the truthful direct-product evidence; the native x86
helper failure remains open rather than being suppressed.

Coordinator reviewed the actual S95 source, test, build, INI and artifact
diff against the bounded packet. The retained production change is the single
Sound status owner; counted source/test diff is 27 additions and 13 deletions
(net +14), including Product build/version updates. Both current-width owned
unit suites were rerun and passed 13/13 each. The uncorrected Shared Console
helper issue is transferred to TODO; neither this closure nor the preview
artifacts claim that issue, complete gameplay or T7 qualification is resolved.

## Archived Packet — M1 T7 S95

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S94; one person performs coordinator and executor review. |
| Admission And Approval | Owner authorizes autonomous MyRaidenII implementation and L2 reference behavior; the four specified Shared source and test packages remain untouched. |
| Objective | Reconcile the two OKI status-read paths with the independently inspected MAME reference and verify their actual sound-CPU-visible values. |
| Non-goals | No Shared changes, copied implementation, audio fidelity or hardware-exact claims, or inference that ignored control counters imply a fault. |
| Reference Baseline | Local OKI status returns only low voice bits; MAME mame0289 src/devices/sound/okim6295.cpp returns high bits set as well. S94 observed ignored empty-mask controls but no rejected selections. |
| Candidate Proposal | Model the common status behavior in the existing Sound owner and extend existing synthetic sound CPU tests for both devices and voice states; correct the Product's stale T6 version to active T7 before its artifact verification. |
| Files And ABI Surface | MyRaidenII Core sound, existing owned unit and Product integration smoke for exit diagnosis, Product version and build declaration, current task record and product preview artifacts/configuration; no public API or Shared files. |
| Applicable Rules | Product source policy and architecture; shared execution, coding and documentation; preserve one Sound owner, independent implementation and external-source provenance. |
| Verification | Demonstrate existing status mismatch with a focused test, rebuild both candidate architectures and run owned units, relevant real-set integration and governance gates; inspect actual diff. |
| Expected Markers | Both devices report high status bits and accurate low voice bits before, during and after playback; no claim of host audio or full-game qualification. |
| Asset Needs | Synthetic unit data; existing owner ROM archive for applicable integration only, temporary material cleaned. |
| Reporting Requirements | Report exact changed ownership, dual-width tests, L2 evidence, unresolved S79 and missing desktop/audio qualification. |
| Stop Conditions | A correct result needs prohibited Shared edits, protected payload retention or third-party source copying. |
| Exit Criteria | Relevant status behavior tested, source reviewed, required product artifacts and checks handled under governance, changes submitted and pushed; T7 remains open. |
| Original Owner Request | Autonomously implement MyRaidenII without modifying Lib, Emulator, X86 Core or X86 IBMPC source/tests. |
| Similar-Issue Sweep | Check both OKI devices, empty and busy voices, stop transitions and ignored-control interpretation. |

## M1 T7 S94 — Closed

An x64 real-set probe held fire after vblank 1350, alternated horizontal
movement, pulsed bombs, and issued ordinary coin/start pulses every 600
vblanks after 1800. At 5000 the screen showed active play and score 3660; at
6500 it showed score 11470. At 8000 it showed GAME OVER with nine credits;
at 9500 it again showed a player in battle with score 3170 and a large
multi-part enemy. The latter is not established as a boss, nor does a fresh
score prove a same-stage continue or stage completion. The probe bypassed the
Session queue and is not desktop qualification.

The bounded run completed 160,000,000 instructions and 9701 vblanks, with
zero Board/COP provider failures and zero rejected OKI selections. OKI-2
reported 308 ignored controls, requiring separate interpretation rather than
assuming either a fault or fidelity; generated PCM was not played. The
temporary extended budget, input instrumentation, staging and frame captures
were removed; the original x64 probe was rebuilt. No Shared code changed.
Coordinator reviewed P1 `aacb88af7`. T7, the boss/stage checkpoint, audible
audio and S79 remain open.

## Archived Packet — M1 T7 S94

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S93; one person executes and reviews. |
| Admission And Approval | Owner authorized autonomous MyRaidenII implementation; T7 explicitly requires stage and boss checkpoints. |
| Objective | Use ordinary coin, start and continue inputs to examine later selected-set gameplay and identify any actual stage/boss failure. |
| Non-goals | No Shared edits, game logic bypass, protected content retention or invented success. |
| Reference Baseline | S92 reached two-player game over before a confirmed boss; S83 separately observed a fresh game after another coin/start. |
| Candidate Proposal | Temporarily adapt the existing local real-set probe to issue normal controls and inspect bounded later frames; follow observed MyRaidenII defects if found. |
| Files And ABI Surface | Temporary changes to MyRaidenII diagnostic and wrapper, task record; product-local fixes only if evidenced. |
| Applicable Rules | MyRaidenII source policy, architecture and UX; shared execution, coding and documentation. |
| Verification | A fixed-budget background selected-set run, intermediate frame review and failure counters; rebuild restored probe and verify temporary cleanup. |
| Expected Markers | Distinguish sustained play, continue, game over, attract, boss and stage transition. |
| Asset Needs | Existing external selected-set archive, transient staged ROMs and frames. |
| Reporting Requirements | No inference of desktop, audio, full-game or CPU fidelity from an observation. |
| Stop Conditions | A necessary fix requires prohibited Shared modifications or protected payload retention. |
| Exit Criteria | Record actual observations and actionable next work; remove temporary changes and protected material; review and push. |
| Original Owner Request | Implement MyRaidenII autonomously without modifying specified Shared source/tests. |
| Similar-Issue Sweep | Check continued play against actual game-over, start and credit state and provider-failure counters. |

## M1 T7 S93 — Closed

Product now rejects a non-Window display before allocating the composition or
loading any image, with a message naming the supported INI choice. The existing
configure-control guard remains a defensive boundary for its callback. The
Product unit checks that the rejected call adds no image load or destruction.
Both candidate architectures rebuilt and all 13 MyRaidenII units passed on
each; both selected-set Window Product Console lifecycle smokes passed. Actual
x64/x86 processes with `display=console` and nonexistent image paths returned 1
and printed the unsupported-display message, demonstrating the display check
precedes ROM access. Temporary process fixtures were removed. These are build
candidates, not released artifacts or a claim of complete gameplay, desktop
presentation or audible sound. No Shared source or test was changed; T7 remains
active and its S79 input-ordering qualification remains unresolved. Coordinator
reviewed implementation P1 `ecf723f97` and its verification.

## Archived Packet — M1 T7 S93

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S92; one person executes and reviews. |
| Admission And Approval | Owner authorized autonomous product-local implementation without the specified Shared changes. |
| Objective | Clearly reject unsupported Console gameplay before loading external images or creating a machine. |
| Non-goals | No Console graphics renderer, fallback display, Shared changes or new configuration syntax. |
| Reference Baseline | Product parses display=console but configure_control rejects it only after ROM construction; the shared runner returns failure without a reason. |
| Candidate Proposal | Check the configured display at the Product entry, report the supported Window choice, and retain existing configuration and composition boundaries. |
| Files And ABI Surface | MyRaidenII Product composition, existing Product unit and task record; no public API or Shared change. |
| Applicable Rules | Product UX, architecture and coding; shared execution and documentation rules. |
| Verification | Both-width Product build, affected unit and all MyRaidenII units; real-process invalid-display and valid-window startup where feasible. |
| Expected Markers | Console fails with a useful message before any image/machine creation; Window behavior remains intact. |
| Asset Needs | Synthetic config for failure; external selected-set archive only for existing success smoke. |
| Reporting Requirements | Separate failure-path qualification from gameplay, desktop and audible audio. |
| Stop Conditions | Correct behavior requires a Shared modification. |
| Exit Criteria | Local change, regression and actual diff reviewed and pushed; T7 remains open. |
| Original Owner Request | Implement MyRaidenII without changing specified Shared components. |
| Similar-Issue Sweep | Check unsupported display, invalid configuration and existing startup failures for distinct diagnostics. |

## M1 T7 S92 — Closed

The selected-set x64 background probe drove two coin-2 pulses at vblanks
300--330 and 500--530, then start-2 at 750--780, and held both players' fire
from 1350 while alternating horizontal movement and pulsing bombs. At 1800
both aircraft were visible with scores 140 and 280; at 3400 both scores had
grown to 3830 and 5540. At 5000 player 1 had ended and player 2 was still
visible; at 5800 both sides displayed GAME OVER. This is a bounded scripted
two-player play and game-over observation, not proof of independently tested
movement/bombs, a boss or stage transition, interactive desktop play, or
complete gameplay. The probe delivered directly to the Machine driver, not
through the Session FIFO.

The run completed 100,000,000 instructions and 6084 vblanks with zero
Board/COP provider failures and zero rejected OKI selections. PCM was generated,
but the diagnostic drops buffered PCM and does not establish host playback.
Temporary instrumentation and captured frames were removed after exit; the
original x64 probe was rebuilt. S79, audible sound and T7 release qualification
remain open. Coordinator reviewed P1 `c0f36176c`; no Shared source or test
was changed.

## Archived Packet — M1 T7 S92

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S91; one person executes and reviews. |
| Admission And Approval | Owner authorized autonomous local implementation; T7 requires stage and boss gameplay checkpoints. |
| Objective | Exercise sustained two-player fire and periodic bomb use through the real game and identify whether a stage or boss checkpoint is reached. |
| Non-goals | No Shared changes, retained protected frames, gameplay bypass or unsupported completeness claims. |
| Reference Baseline | S91 showed both aircraft after 2P start; S83 did not establish stage or boss progression. |
| Candidate Proposal | Temporarily extend the existing bounded real-set probe, use the existing Machine input driver, and inspect timed frames and device failures; remove instrumentation and captures after the owned process exits. |
| Files And ABI Surface | Temporary MyRaidenII integration probe edits and task evidence; no production or public API changes anticipated. |
| Applicable Rules | MyRaidenII source policy and architecture, shared execution and documentation rules. |
| Verification | One bounded x64 real-set run, with actual controls and intermediate frames; rebuild the restored probe and verify cleanup. |
| Expected Markers | Distinguish player-controlled action, game-over and attract from real boss or stage events. |
| Asset Needs | Owner-supplied selected-set archive and temporary staging. |
| Reporting Requirements | Explain observations and limitations without treating screenshots or generated PCM as full desktop qualification. |
| Stop Conditions | Shared edits or protected asset commits would be necessary. |
| Exit Criteria | Record actionable actual-game results, remove temporary material, review and push. |
| Original Owner Request | Implement MyRaidenII locally without changing the four specified Shared component packages. |
| Similar-Issue Sweep | Check game-control delivery, game state, input and provider failures and bounded sound counters. |

## M1 T7 S91 — Closed

An x64 selected-set background probe used the actual Machine driver: coin 2
was pressed at vblanks 300--330 and 500--530, followed by start 2 at
750--780. At vblank 1500 the observed game frame showed two differently
colored player aircraft and separate score/life displays. The 30,000,000
instruction run reached vblank 1814 with zero Board/COP provider failures;
the guest read coin and system ports during the press windows. This supports
second-player game entry, not independent movement/fire, desktop input, full
gameplay, sound playback or pause-fence qualification. The probe bypassed the
Session FIFO and drove the existing Machine driver directly. Its temporary
instrumentation and image captures were removed; the original x64 probe was
rebuilt. Coordinator reviewed P1 `f9ea50511` against this limited scope.
No protected image or Shared change is retained. T7 remains active.

## Archived Packet — M1 T7 S91

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S90; single-person executor and coordinator. |
| Admission And Approval | Automatic product-local work within the owner-approved T7 and existing Shared prohibition. |
| Objective | Test whether the selected real game accepts the newly connected second-player coin/start controls. |
| Non-goals | No Shared changes, protected payload commits, or claim of complete gameplay or desktop qualification. |
| Reference Baseline | S90 proved Machine mappings synthetically but did not establish real-game acceptance. |
| Candidate Proposal | Temporarily instrument the existing owned real-set probe for second-player input and a bounded frame observation; remove instrumentation and protected captures after the probe. |
| Files And ABI Surface | Existing MyRaidenII integration probe for temporary instrumentation and this task record only; no production or public interface change anticipated. |
| Applicable Rules | MyRaidenII source policy and architecture; shared execution and documentation rules. |
| Verification | Background selected-set run with a bounded instruction budget, actual input polling and frame observation; compare against the known first-player checkpoint. |
| Expected Markers | Distinguish a second-player game frame from merely delivering or polling input. |
| Asset Needs | Existing external selected-set archive and temporary staging. |
| Reporting Requirements | Report precisely what was observed, not desktop play or full-game success. |
| Stop Conditions | Any required change to prohibited Shared components or retained protected media. |
| Exit Criteria | Record observed results and actionable next step, clean owned temporary data, review and push. |
| Original Owner Request | Implement MyRaidenII without changing the four specified Shared source/test packages. |
| Similar-Issue Sweep | Distinguish coin/start routing, player input, polling and lifecycle ordering. |

## M1 T7 S90 — Closed

The existing Machine input map now includes Player 2 movement, buttons, start
and coin; the same map owns the pause-time release sequence. The Product help
describes both players. The driver unit checks each make and break and every
release enqueue failure position; the FIFO and Product composition units were
updated to match. Both architectures built the Product and affected tests;
all 13 MyRaidenII units passed on each. The real selected-set Product Console
startup/lifecycle smoke also passed on each. These checks do not establish
real-game second-player play or desktop input qualification. S79 remains open.
Coordinator reviewed implementation P1 `550390e06` and its verification
against the packet. No Shared package was changed and T7 remains active.

## Archived Packet — M1 T7 S90

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S89; one person performs coordinator and executor roles. |
| Admission And Approval | Owner authorized autonomous MyRaidenII implementation; the frozen T7 G05/G06 gameplay scope includes both players. |
| Objective | Expose the Board's existing Player 2 controls through the existing host input route and help. |
| Non-goals | No Shared/other App change, second queue, configurable binding framework, new Board state or claim of full two-player gameplay. |
| Reference Baseline | Board owns both players, starts and coins, while Machine currently maps only Player 1; the existing release helper traverses the same mapping. |
| Candidate Proposal | Extend the sole local host mapping with WASD movement, J/K buttons, 2 start and 6 coin; update structured help and existing driver/FIFO tests. |
| Files And ABI Surface | MyRaidenII Machine driver, Product help, existing local units, UI and task evidence; no public or Shared interface changes. |
| Applicable Rules | Product UX, source architecture/coding and shared execution, architecture, coding and documentation rules. |
| Verification | Existing driver and actual FIFO units plus all MyRaidenII units on both widths; both Product candidates and selected-set Console lifecycle smoke; bounded real-set Player 2 probe if feasible. |
| Expected Markers | Each P2 make/break reaches its exact Board control, existing P1 is unchanged, release handles all mappings and queue failure remains visible. |
| Asset Needs | Synthetic unit fixtures; selected-set smoke uses external archive and wrapper-owned staging. |
| Reporting Requirements | Separate host mapping/Board ingress from actual second-player gameplay and desktop qualification, include code diff. |
| Stop Conditions | Correct behavior requires a prohibited Shared change or protected data import. |
| Exit Criteria | Mapping and help reviewed, required double-width tests pass and complete P pushed; remaining gameplay and S79 boundaries remain open. |
| Original Owner Request | Implement MyRaidenII autonomously using existing Shared interfaces without modifying the specified Shared packages. |
| Similar-Issue Sweep | Check key collisions, make/break, all release entries and failure positions, P1 behavior and help consistency. |

## M1 T7 S89 — Closed

Coordinator reviewed implementation P1 `e10f05af3`, its real-process failure
evidence and double-width regressions against the packet. T7 remains open;
this delivery does not establish complete gameplay or desktop/audio behavior.

## Archived Packet — M1 T7 S89

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S88; one person performs coordinator and executor roles. |
| Admission And Approval | Owner authorized autonomous MyRaidenII implementation and local fixes while prohibiting Shared changes. |
| Objective | Make actual Product startup failures diagnosable instead of exiting silently when INI loading or machine resource construction fails. |
| Non-goals | No Shared or other App changes, new lifecycle path, fallback configuration, ROM disclosure or release qualification claim. |
| Reference Baseline | Product config loader collapses unavailable and invalid INI into false; main and machine construction return without an explanation. Product UI requires clear errors. |
| Candidate Proposal | Return existing lib_status from the product-owned INI loader, report its failure class in main, and report the existing construction failure status from the sole Product entry. |
| Files And ABI Surface | MyRaidenII Product config, entry, composition and existing Product units/integration if necessary; local interface only, no Shared API change. |
| Applicable Rules | Product UX, architecture and coding; shared execution, architecture, coding and documentation rules. |
| Verification | Focused Product failure cases and all MyRaidenII units on x86/x64, rebuild both Product candidates and real-set Console integration, documentation and diff checks. |
| Expected Markers | Missing or malformed INI and failed image/machine construction produce actionable, distinct diagnostics; successful startup behavior stays unchanged. |
| Asset Needs | Synthetic missing/invalid inputs; existing external ROM archive only for success-path Product smoke. |
| Reporting Requirements | Report actual changes, error categories, dual-width evidence and unverified full-game/desktop/audio boundaries. |
| Stop Conditions | A correct diagnostic demonstrably requires a prohibited Shared change or exposes protected contents. |
| Exit Criteria | Failure and success paths verified, actual diff reviewed and pushed; T7 remains open. |
| Original Owner Request | Implement MyRaidenII autonomously without changes to the specified Shared packages. |
| Similar-Issue Sweep | Check argument, executable-directory, file-read, parse and machine-construction failures without leaking media data or hiding errors. |

S89 changes the product-local config loader to return existing `lib_status`;
main reports configuration read errors separately from invalid arguments or
INI content. Product composition reports construction failure and allocation
failure instead of silently returning. These messages do not disclose ROM
bytes, and existing startup and ownership paths remain single. The status for
machine construction is not a per-image error diagnosis; the text directs the
user to check paths and identities and includes the original status.

Both Release candidates rebuilt and MyRaidenII units passed 13/13 per width.
Actual x64/x86 processes without an adjacent INI returned 2 with a read-error
message; a malformed INI returned 2 with the invalid-configuration message;
an otherwise complete synthetic INI referencing absent images returned 1 with
the machine/ROM failure message. Temporary INI and candidate copies were
removed. Both selected-set Product Console lifecycle smokes passed. Product
config units also inject read failure and malformed content. No desktop,
audible-output or full-game qualification is claimed. Counted source/test
diff: +47/-20, net +27 lines across five paths; no Shared file changed.

## M1 T7 S88 — Closed

Coordinator review accepted implementation P1 `f96f13e34` against the bounded
packet and actual source/test diff. The approximation and unverified desktop,
sound and full-game boundaries remain explicit; T7 remains open.

## Archived Packet — M1 T7 S88

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S87; one person performs coordinator and executor roles. |
| Admission And Approval | Owner authorized automatic local subtasks and L2 reference behavior without the prohibited Shared changes. |
| Objective | Add the selected game's missing YM2151 DT1 operator pitch control to the existing local synthesis path. |
| Non-goals | No reference code or table import, new audio path, Shared change, hardware-exact fidelity or desktop-audio claim. |
| Reference Baseline | S87 records actual nonzero DT1 writes and the external reference's sign, key dependence and pre-multiplier ordering. |
| Candidate Proposal | Implement a small bounded smooth L1 magnitude approximation using the existing operator frequency and register state, with L2 ordering and sign; expand the existing Sound unit rather than create another test framework. |
| Files And ABI Surface | MyRaidenII Core Sound, existing Sound unit, product task evidence and affected product artifacts; no public interface changes. |
| Applicable Rules | Product source, architecture and coding policy; shared execution, architecture, coding and documentation rules. |
| Verification | Focused Sound and all MyRaidenII units on both architectures; build and qualify both Product candidates, selected-set bounded regression, document and whitespace checks. |
| Expected Markers | Both zero modes agree, nonzero positive and negative detune change pitch in opposite directions, stronger magnitude moves farther, and normal reset and pre-existing pitch tests remain valid. |
| Asset Needs | Existing external ROM archive and wrapper-owned temporary staging; no protected output retained. |
| Reporting Requirements | Record actual diff and evidence, separate L2 ordering from L1 magnitude and desktop/audio qualification. |
| Stop Conditions | A correct local model requires prohibited Shared changes or unapproved reference source/table import. |
| Exit Criteria | Local implementation, synthetic and real-set checks reviewed and pushed; no claim of overall YM or game completion. |
| Original Owner Request | Implement MyRaidenII autonomously using allowed L2 references, without modifying the specified Shared packages. |
| Similar-Issue Sweep | Verify DT1 polarity, zero modes, keycode dependence, DT2, multiplier, note range and overflow handling. |

S88 implementation: the existing operator applies signed DT1 before the
multiplier, using a smooth quadratic keycode-dependent magnitude. Ordering,
polarity and key dependence are L2 observations from the reference identified
in S87; the coefficients and resulting magnitude are an L1 approximation,
not a measured table or silicon-accurate model. Zero magnitude is unchanged;
the low-frequency result is clamped to zero. No new state or interface exists.
The existing Sound unit exercises all eight values, both zero encodings, and
opposite ordering for weak and strong positive/negative detuning; it does not
independently prove the magnitude or every keycode and multiplier combination.
The pre-existing pitch unit continues to cover DT2 and octave behavior.

Both Release candidates and affected unit targets rebuilt in the stable Ninja
trees; MyRaidenII units passed 13/13 on each width. Background selected-set
probes completed 20 million instructions each with no Board/COP provider
failure and matching frame and PCM digests across widths. Their PCM digest
changed from the S87 baseline, which confirms a model effect but not audible
fidelity. The selected-set Product Console lifecycle smoke also passed once
on each width. The x64 and x86 runs are not desktop, full-game or sound-listening
qualification. The counted source/test diff is +52/-1, net +51 lines in two
files; the sole Sound/PCM path remains. No prohibited Shared files changed.

## M1 T7 S87 — Closed

The x64 selected-set probe executed 20 million instructions with Coin at
vblanks 300--330 and Start at 360--390. DT1 values 0 through 7 were written
14, 5, 1, 6, 6, 1, 0 and 3 times respectively. These are register writes,
not proof of an audible effect; later gameplay is not covered. Board and COP
provider failures were zero. Temporary instrumentation was removed, the probe
rebuilt and wrapper staging cleaned.

The independently inspected 86Box checkout `4fef696a4eead1d55a28d6ac0e5bd2864e5454da`,
`src/sound/ymfm/ymfm_opm.cpp` and `ymfm_fm.ipp`, models DT1 as a signed,
key-dependent phase displacement applied before the operator multiplier; its
reference table is not imported. This is L2 evidence of ordering and sign,
not a license to copy its implementation or a complete numeric oracle. A
following local Sound batch should implement and test an explicitly bounded
model with its approximation grade and retain the existing synthesis owner.

## Archived Packet — M1 T7 S87

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S86; one person performs coordinator and executor roles. |
| Admission And Approval | Owner authorized automatic subtasks, L2 external behavioral research and product-local implementation while prohibiting Shared changes. |
| Objective | Determine whether selected-set sound actually uses the missing YM2151 DT1 control and identify its bounded behavioral model. |
| Non-goals | No Shared change, external code or table import, protected data retention, synthetic sound-fidelity claim or new audio path. |
| Reference Baseline | Existing local YM operator ignores DT1; TODO records the resulting L1 fidelity gap. |
| Candidate Proposal | Inspect the pinned external OPM behavior and temporarily count guest writes by DT1 value through the existing sound path during the selected-set control sequence. |
| Files And ABI Surface | Temporary local Sound instrumentation and Current evidence; no persistent production or API changes in this diagnostic batch. |
| Applicable Rules | MyRaidenII source policy and architecture/coding; shared execution, architecture, coding and documentation rules. |
| Verification | Bounded background x64 real-set probe; remove instrumentation and rebuild; run documentation and whitespace gates. |
| Expected Markers | Count of writes by DT1 value and explicit distinction between a write and audible effect. |
| Asset Needs | Existing external owner archive and wrapper-owned staging, removed when the child exits. |
| Reporting Requirements | Specify run duration, adopted reference facts, source grade and limits; do not call this sound or full-game qualification. |
| Stop Conditions | An implementation would require prohibited Shared changes or unapproved external source import. |
| Exit Criteria | Diagnostic result, reference and cleanup reviewed and pushed, with a concrete next receiver if applicable. |
| Original Owner Request | Complete MyRaidenII autonomously with approved external L2 behavioral references and no changes to the specified Shared packages. |
| Similar-Issue Sweep | Distinguish key fraction, DT2, multiplier and DT1 ordering and whether guest writes use the nonzero magnitude. |

## M1 T7 S86 — Closed

One background x64 selected-set diagnostic executed 100,000,000 instructions
with the S83 control schedule and restart. The existing COP dispatch counted
zero executions of each residual command 1905, 9100 and 9900. This establishes
only that this bounded sequence did not execute them; it does not establish
their correctness or complete-game unreachability. Board and COP provider
failures were zero. Temporary instrumentation was removed and the original
probe rebuilt; no Shared or persistent production code was modified. Gameplay,
desktop qualification and S79 input ordering remain open in T7.

## Archived Packet — M1 T7 S86

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S85; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S admission and external emulator behavior as L2 without Shared changes. |
| Objective | Determine whether the actual selected game exercises the three residual L1 COP compatibility commands during bounded active play and restart. |
| Non-goals | No Shared or other App modification, copied reference source, retained ROM content, gameplay bypass, or invented command semantics. |
| Reference Baseline | S65 completes 1905, 9100 and 9900 without result effects; MiSTer and MAME references do not implement these forms. |
| Candidate Proposal | Temporarily count only the three admitted COP trigger values on the existing real-set probe while repeating S83's controlled play and restart script; remove instrumentation afterwards. |
| Files And ABI Surface | Temporary MyRaidenII COP and integration probe instrumentation, task evidence and state; no persistent production or public API changes presumed. |
| Applicable Rules | MyRaidenII source policy, architecture and coding; shared execution, architecture, coding and documentation rules. |
| Verification | Bounded background x64 selected-set run, restore and rebuild modified targets, documentation and whitespace checks; additional dual-width verification if production changes. |
| Expected Markers | Per-command occurrence counts tied to an identified 100-million-instruction control script, or an explicitly reported diagnostic failure. |
| Asset Needs | Existing external owner ROM archive, wrapper-owned temporary staging removed after its child exits. |
| Reporting Requirements | Zero observations apply only to this bounded sequence and cannot establish complete-game unreachability or command correctness. |
| Stop Conditions | A correct production repair requires prohibited Shared changes or unapproved source import. |
| Exit Criteria | Actual counts, bounded implications and cleanup reviewed and pushed; remaining gameplay and release requirements remain open. |
| Original Owner Request | Implement MyRaidenII autonomously using other emulator behavior as L2 without modifying Shared packages. |
| Similar-Issue Sweep | Differentiate command upload from execution and check all three command values at the existing dispatch point. |

## M1 T7 S85 — Closed

Coordinator review accepts the two-width owner-ROM Product Console lifecycle
run and the existing helper's bounded marker behavior described below. No
production or Shared files changed; T7's gameplay and input-ordering exit
criteria remain open.

## Archived Packet — M1 T7 S85

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S84; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S admission and product-local qualification without Shared modifications. |
| Objective | Qualify actual selected-set Product lifecycle start, pause, resume, stop and exit using the existing Console integration route. |
| Non-goals | No Shared or other App changes, new test framework, protected payload retention or desktop/audio qualification claim. |
| Reference Baseline | The formal existing smoke covers start and exit; an earlier temporary longer-deadline probe covered lifecycle but did not qualify the formal test. |
| Candidate Proposal | Extend the existing Product Console command/marker sequence, keeping its existing timeout and staging owner. |
| Files And ABI Surface | MyRaidenII Product Console integration test and MyRaidenII task evidence; no production API or Shared edits. |
| Applicable Rules | MyRaidenII architecture, coding, source policy and shared execution, coding and documentation rules. |
| Verification | Rebuild the existing integration test and Product on x64/x86; execute the owner-ROM wrapper once per width, plus documentation and whitespace checks. |
| Expected Markers | Machine started, paused, resumed and stopped messages followed by process termination. |
| Asset Needs | Existing external owner ROM archive, temporary wrapper-owned staging removed on completion. |
| Reporting Requirements | Distinguish the actual Console lifecycle check from input ordering, child exit code, desktop and audio. |
| Stop Conditions | A correct fix demonstrably requires prohibited Shared edits or an unapproved source import. |
| Exit Criteria | Both-width results and actual diff are reviewed and pushed; any failure is investigated without lowering the existing timeout. |
| Original Owner Request | Implement MyRaidenII autonomously under existing governance without changing the specified Shared packages. |
| Similar-Issue Sweep | Confirm output markers correspond to each transition and that no stale Console text can satisfy a later command. |

The existing owner-ROM Product Console test now uses one sequential start,
pause, resume, stop and exit command list. It passed once on each width with
the existing five-second deadlines. The shared Console helper clears its
private output before each command and requires the matching completion text;
it waits for process termination after exit but does not inspect the child exit
code. This does not prove S79 input ordering, Window presentation, physical
audio or desktop gameplay. Wrapper staging was removed after each run.

## M1 T7 S84 — Closed

Coordinator review accepts the product-local CSM model and tests, including
dual-width CSM reset replay and a negative mutation confirming the Sound test
rejects a missing timer trigger. T7 remains open; this is not hardware-exact
sound or full gameplay qualification.

## Archived Packet — M1 T7 S84

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S83; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S admission, product-local implementation and independently researched emulator behavior as L2. |
| Objective | Implement and verify the missing YM2151 Timer A CSM key-trigger behavior in the existing local Sound owner. |
| Non-goals | No Shared or other App modification, copied third-party source, new audio clock, alternate synthesizer, or claim of hardware-exact synthesis. |
| Reference Baseline | S81 documents unimplemented CSM and reports no CSM write during one bounded real-set run. |
| Candidate Proposal | Independently model the reference's Timer A-triggered temporary key source while preserving direct key-on, using the existing timer and PCM execution path. |
| Files And ABI Surface | MyRaidenII Sound implementation, existing Sound unit, product evidence and state; no public interface change. |
| Applicable Rules | MyRaidenII source policy, architecture and coding; shared execution, architecture, coding and documentation rules. |
| Verification | Existing Sound unit with CSM enabled/disabled and direct-key overlap regression, x64/x86 product builds and MyRaidenII units; selected-set probe if production changes. |
| Expected Markers | Timer A triggers all channels only in CSM mode; direct key state persists independently; reset and timer-disabled paths remain stable. |
| Asset Needs | Synthetic unit program; selected-set probe uses existing external owner archive and removes staging. |
| Reporting Requirements | Separate observed L2 behavior from PCM-rate L1 approximation, real-set execution and desktop audio. |
| Stop Conditions | A correct repair requires a prohibited Shared change or copying unapproved third-party code. |
| Exit Criteria | Source and tests reviewed, dual-width affected tests and builds pass, evidence and any product artifacts follow governance, then changes pushed; T7 remains open. |
| Original Owner Request | Implement MyRaidenII autonomously, using external emulator behavior as L2 without modifying Shared source or tests. |
| Similar-Issue Sweep | Check timer enable, repeated expirations, direct key overlap, key release and reset interactions. |

S84 adds the local CSM key source and tests all eight channels, disabled modes,
direct-key overlap and Timer A stop/release. Both-width MyRaidenII unit suites
and 20-million-instruction selected-set probes passed; the bounded model and
its PCM-rate coalescing limitation are in [S84 evidence](../etc/evidence/t7-s84-ym-csm.md).
Production candidates build on both widths; no release artifact or full game,
desktop, physical audio or S79 input-ordering qualification is claimed.

## M1 T7 S83 — Closed

Coordinator accepts the bounded selected-set play/restart observations, the
local OKI fix and both-width focused units. The independent production Console
smoke also passed once on each width. These are not a full gameplay or audio
qualification; S79 ordering and T7's remaining checkpoints stay open.

## Archived Packet — M1 T7 S83

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S82; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S planning and bounded independently observed L2 behavior. |
| Objective | Exercise sustained actual selected-set player progression with firing, movement and bounded bomb use; investigate any observed product-owned fault. |
| Non-goals | No modification of Lib, Emulator, X86 Core, X86 IBMPC or their tests; no protected payload retention, fabricated checkpoints or alternate input route. |
| Reference Baseline | S82 established a bomb-like explosion and later GAME OVER, not a player-controlled stage or boss transition. |
| Candidate Proposal | Reuse the real Machine/Board diagnostic with bounded scripted controls and guest-phase captures, then investigate only observed defects. |
| Files And ABI Surface | MyRaidenII-owned diagnostic, Machine/Board and existing tests if evidenced; no Shared ABI change. |
| Applicable Rules | Product source policy, architecture and coding, shared execution and documentation rules. |
| Verification | Background selected-set observation; both-width affected builds and units for any production change. |
| Asset Needs | Existing external owner archive; temporary staging and captures removed after owned processes exit. |
| Reporting Requirements | Distinguish actual active play, attract mode, frame and sound generation, desktop and end-to-end qualification. |
| Stop Conditions | A correct repair demonstrably requires prohibited Shared changes or an unapproved source import. |
| Exit Criteria | Scope observation and any local fix reviewed and pushed; incomplete gameplay, audio and S79 input ordering remain T7 requirements. |
| Temporary Work | Stable Ninja trees and bounded external staging, with temporary captures cleaned. |
| Similar-Issue Sweep | Check control release, fire, bomb, resumed gameplay and distinction between game-over and attract frames. |

An x64 background diagnostic ran the selected set for 100 million instructions
with Coin at vblanks 300--330, Start at 750--780, fire held from 1350,
alternating horizontal movement every 120 vblanks, and a 12-vblank bomb pulse
every 600 vblanks. The vblank-1600, 2000 and 2500 frames showed the player
aircraft and scores 140, 420 and 560, respectively. Later frames showed a
changing playfield and higher scores, but also GAME OVER text; they do not
establish which later frames were still player-controlled or a stage/boss
transition. The probe completed with zero Board/COP provider failures and
generated nonzero PCM; this does not prove host audio playback. It observed
one OKI-2 rejected selection, whose cause and impact are not yet established;
inspect that path before treating this run as sound qualification. The probe
is not desktop play. The temporary screenshot and control instrumentation are
removed, and no protected image is retained.

Follow-up source inspection identified a separate OKI command-contract defect:
volume codes 9--15 were rejected instead of producing a silent active voice.
MAME release `mame0289` (`f34f025`, [OKI device source](https://github.com/mamedev/mame/blob/mame0289/src/devices/sound/okim6295.cpp)) models
these codes as silent while retaining normal voice occupancy; this is L2
behavioral evidence, not imported source or a hardware-exact claim. An empty
voice mask likewise consumes the command without consulting sample bounds.
The MyRaidenII receiver now implements both behaviors. The existing Sound
unit covers audible code 8, every silent code, voice status and stop, mixed output, and
an empty mask with deliberately invalid sample bounds. Both-width Sound units
and all 13 MyRaidenII units passed after rebuilding affected candidates. The
same-schedule x64 selected-set post-fix run completed 100 million instructions;
all four sampled frame digests matched the pre-fix run. Its output capture was
truncated before the individual OKI counters could be recorded, so the prior
single rejection is not attributed to a specific command or game effect.

A subsequent x64 100-million-instruction background run extended the same
script with a second Coin at vblanks 5050--5080 and Start at 5150--5180.
Captured frames showed GAME OVER with zero credit at 5000, one credit at
5120, and a fresh player aircraft, lives and score of 1000 at 5300. This
establishes a bounded second-game restart, not stage completion or desktop
interaction. The run finished with zero Board/COP provider failures, zero
rejected OKI selections on either device and nonzero generated PCM; it does
not establish audible host playback or identify the earlier rejection's cause.
Temporary diagnostic instrumentation and captured frames are removed.

The matching x86 run completed the same 100-million-instruction script and
showed the restarted player aircraft at vblank 5300. All four frame digests,
the final PCM digest and the reported device counters matched the x64 run;
neither run reported Board/COP provider failure or rejected OKI selections.
This compares bounded guest execution, not physical sound or desktop play.

On a subsequent background retest, the unchanged selected-set Product
Console smoke passed once on each host width, including its original five-second
prompt and command deadlines. It observed `Machine started.` and process
termination after `exit`; it does not check the child exit code, pause/resume,
window rendering, input or audible playback. The earlier audio-creation delay
therefore is not universal; these passes do not establish its root cause or
prove that the timeout cannot recur. Each wrapper removed its temporary staged
ROM files after the owned child exited.

## M1 T7 S82 — Closed, bounded game-control observation

Coordinator review accepts P2 `f6a66af44`: the bomb and no-bomb screenshots
provide a bounded cross-width comparison, and the longer run establishes a
game-over/attract transition only. The restored diagnostic built on both host
widths, temporary assets were removed, and the documentation gate passed.
No product or Shared code was changed and T7 is not closed.

The following packet and evidence are retained as the closed S82 record.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S81; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S planning, MyRaidenII-local fixes and independently observed external-emulator behavior as L2. |
| Objective | Establish a causally attributable selected-set bomb/input and gameplay progression checkpoint, then repair an evidenced MyRaidenII-owned defect if found. |
| Non-goals | No modification of Lib, Emulator, X86 Core, X86 IBMPC or their tests; no foreground execution, protected payload retention, second input route or invented gameplay claim. |
| Reference Baseline | S77 established scripted Right and fire response; the X-button run changed a frame digest but did not establish an identifiable bomb effect. |
| Candidate Proposal | Reuse the existing selected-set Machine/Board probe, compare matched-phase control and baseline runs, and investigate the actual input and rendered behavior before changing code. |
| Files And ABI Surface | MyRaidenII-owned integration probe, Machine/Board code and existing tests only if justified by evidence; no Shared ABI changes. |
| Applicable Rules | Product source policy, architecture and coding, shared execution and documentation rules. |
| Verification | Background paired real-set probes with bounded budgets; both-width affected builds and units for code changes; report desktop and audio separately. |
| Expected Markers | A reproducible game-semantic response attributable to the X-button input, or a precisely localized unverified boundary with the next investigative action. |
| Asset Needs | Existing external owner ROM set; temporary captures and staging are removed after owned processes exit. |
| Reporting Requirements | Distinguish input delivery, actual game response, desktop play and complete-stage qualification. |
| Stop Conditions | A correct repair demonstrably requires prohibited Shared modification or unapproved source import. |
| Exit Criteria | Scope evidence and any local fix are reviewed and pushed; unresolved gameplay, audio and S79 pause ordering remain explicit T7 requirements. |
| Original Owner Request | Implement playable MyRaidenII autonomously, using external emulator behavior as L2 and without modifying the four specified Shared source/test packages. |
| Temporary Work | Reuse the existing Ninja trees and bounded external staging; stop owned processes and remove temporary captures. |
| Similar-Issue Sweep | Check press/release delivery and timing against the existing confirmed fire and movement controls without multiplying independent test paths. |

S82 background selected-set diagnostics used Coin at vblanks 300--330,
Start at 750--780 and continuous fire beginning at 1350. In the x64 run,
X was pressed at 1350 and released at 1380; the portrait frame at 1450
showed a large explosion. A no-X x86 control using the same schedule did not
show that explosion at the corresponding checkpoint. This is a cross-width
comparison, not a same-width or cycle-exact equivalence proof; S78 separately
recorded a same-width visible response at vblank 1370. The x64 run completed
100 million instructions without a Board or COP provider failure. Its frame
at 1800 displayed GAME OVER and score 140; later captures showed attract-mode
scenes, not continued player-controlled stage completion. The x86 control
completed 30 million instructions without a provider failure. Both were
scripted Machine/Board observations, not desktop input or audio validation.
Temporary probe instrumentation and captured images are not part of the
product or its tests. This does not resolve S79's input ordering or qualify
full gameplay.

## M1 T7 S81 — Closed, bounded YM model

Coordinator review accepts the actual four changed MyRaidenII production and
test files: the square-wave placeholder was replaced by a four-operator FM
model with stereo and tested register behavior; Machine clears stale Board PCM
through the existing audio path. Both-width 698-test unit runs and bounded
selected-set probes passed, and the temporarily extended hidden-console
lifecycle diagnostic observed the four completion messages. These results do
not establish real YM fidelity, audible desktop output or complete gameplay.
DT1, CSM, phase/envelope/LFO/noise accuracy and real listening remain in the
Sound fidelity TODO; S79 input ordering and the unchanged five-second formal
helper remain unresolved. No prohibited Shared component was changed in S81.

The following packet and evidence are retained as the closed S81 record.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S80; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S planning, local fixes and independently implemented L2 reference behavior. |
| Objective | Replace the diagnostic-only YM waveform with a meaningful independently implemented YM2151-compatible sound model, using the existing sound owner and PCM route. |
| Non-goals | No change to Lib, Emulator, X86 Core, X86 IBMPC or their tests; no copied external implementation, second clock, mixer path or protected content. |
| Reference Baseline | S80 selected-set probes show active YM writes and nonzero PCM, but the existing oscillator is explicitly a placeholder and does not establish music fidelity. |
| Candidate Proposal | Examine the Yamaha manual and bounded external reference behavior, specify the operator/register semantics and implement incrementally in the existing Core Sound owner. |
| Files And ABI Surface | MyRaidenII Core Sound, Machine audio bridge, their existing product-owned tests and evidence; no public Shared ABI change. |
| Applicable Rules | Product source policy, architecture and coding; shared execution and documentation rules. |
| Verification | Synthetic register/operator/envelope and PCM vectors, x64/x86 affected builds and units, selected-set checks and full units as warranted. |
| Asset Needs | External owner set only for bounded runtime observation; no committed ROM or raw generated media. |
| Reporting Requirements | Distinguish supported FM model and its evidence grade from exact chip, real music and desktop audio qualification. |
| Stop Conditions | A correct solution requires a prohibited Shared modification or unapproved code import. |
| Exit Criteria | A tested model replaces the placeholder and limitations are explicit; affected tests and governance pass, complete P is reviewed and pushed. |
| Temporary Work | Existing Ninja trees and bounded external diagnostics staging, cleaned after owned process exit. |
| Expected Markers | Sound behavior reacts correctly to key-on/off, pitch, operator configuration, routing and level; no synthetic square-wave substitution claimed as YM2151. |
| Original Owner Request | Implement playable MyRaidenII autonomously without modifying the specified Shared source/test packages. |
| Similar-Issue Sweep | Check timing, clipping, reset, stereo and both OKI contributions against the single existing PCM path. |

S81 research has begun against the existing Yamaha YM2151 1991 data sheet and
the local 86Box checkout at `4fef696a4eead1d55a28d6ac0e5bd2864e5454da`
(`src/sound/ymfm/ymfm_opm.h`, `ymfm_opm.cpp` and `ymfm_fm.ipp`). The independently implemented
model must handle eight channels with four independently keyed operators,
channel-selected connection algorithms, levels and left/right routing;
pitch, envelopes and modulation require their own explicit accuracy boundaries.
The current one-keyed-flag-per-channel square waveform and duplicated mono
output cannot satisfy those requirements. No reference implementation or
table has been copied. This is design evidence, not a synthesis result.

S81 P1 `0107800b3` applies independent YM stereo routing and uses
four individually keyed sine operators with all eight channel connection
choices. Pitch and envelope calculations are explicit L1 approximations, not
the OPM's quantized implementation. DT2 uses the reference's nominal 0, 600,
781 and 950 cent offsets as L2 register semantics, approximated as continuous
frequency ratios rather than the reference's quantized phase calculation.
Sustain targets use the reference's 3 dB steps, including the special level
15 mapping to 31 steps; the rate and linear-amplitude envelope remain L1.
DT1 remains unimplemented. The current candidate applies key-scale selection
to the nominal operator envelope rates, preserving a zero attack/decay/sustain
rate; the resulting continuous envelope timing remains L1. The LFO model keeps
AM and PM depths independently, routes channel sensitivity and operator AM
enable through the existing mixer, and approximates four continuous waveforms
on the existing PCM clock. Its phase and depth calculations are not the OPM's
quantized circuit. A local L1 noise candidate
uses the reference's channel-7/operator-4 enable and nominal rate selection,
but a different deterministic Galois sequence rather than claiming the OPM's
exact internal noise behavior. A synthetic Z80 program tests left/right/muted routing and
distinguishes a lone modulator from a carrier; the affected Sound unit passes
on both widths. Further synthetic Z80 checks cover pitch, level, key-off and
the carrier selection of all eight connection algorithms, active modulation
in algorithms 0--6, all three DT2 pitch shifts and sustained-level ordering on
both widths; the noise test also checks channel ownership, and the in-progress
LFO tests check AM/PM gating and waveform selection; key-scale tests check
relative attack rates and zero-rate behavior. With noise
enabled in the candidate, both selected-set probes completed their 20 million
instruction budgets; this is not an audio fidelity or desktop qualification.
The noise candidate's full 698-test repository-only unit selection passed on
each width after a lower-concurrency rerun; the earlier two timeout results
remain recorded in the evidence. The later LFO candidate has passed the 13
MyRaidenII units and the 20 million-instruction selected-set probe on both
widths before the key-scale change. The revised candidate has passed all 13
MyRaidenII units and the 20 million-instruction selected-set probe on each
width, with matching PCM digest `ea90f8cea7f30039`. The repository unit
selection passed 698/698 on x64 and 698/698 on x86 for this revision.
The subsequent local timer correction gates each new status flag on its enable
at expiration and retains latched flags until reset, matching the recorded L2
reference. Both-width MyRaidenII units pass 13/13 and the local executables
build. Sequential selected-set probes after the timer correction reach 20
million instructions on each width with matching frame and PCM digests;
desktop audio remains unverified.
An absolute pitch check subsequently found the local YM base was one semitone
below the pinned L2 reference. The local equal-tempered base is corrected and
the existing sound test now verifies its absolute period as well as the octave
relationship. Restoring the old base makes that test fail; MyRaidenII units
pass 13/13 on both widths. Sequential selected-set runs after the pitch change
reach 20 million instructions on both widths with matching frame and PCM
digests; desktop playback and fidelity remain unverified.
The current attack candidate applies the L2 reference's immediate maximum
level on key-on at effective attack rates 62 and 63; lower-rate curves remain
L1. Both-width MyRaidenII units pass 13/13. After explicitly relinking the
selected-set probe against this revision, both widths completed 20 million
instructions with matching frame and PCM digests. Desktop playback remains
outstanding; the bounded probe is not a fidelity or playable-game test.
S81 also addresses a PCM-path ownership gap: Machine clear previously cleared
its staging and host stream but left Board PCM queued, allowing stale samples
to be submitted after a pause. The Machine bridge now discards the Board queue
after the host clear succeeds, using the existing Board copy path. A focused
fixture verifies both retained Board data on host-clear failure and successful
discard before the next drain. This does not establish desktop playback.
An attempted background Product lifecycle check used a temporary Console-display
variant of the selected-set wrapper and a hidden child. The x64 child remained
alive, but the existing Console helper did not observe its initial monitor
prompt within its deadline; no lifecycle command was sent. The experimental
wrapper and test edits were reverted, and staging was removed by the wrapper.
An additional uninstrumented observation saw the prompt by 15 seconds, while
the original five-second helper still timed out; temporary stage prints also
changed the observed timing. A later hidden-process timing probe located the
delay in synchronous host audio stream creation: in one instrumented run,
Board creation finished at 516 ms and stream creation at 10,625 ms after
process creation. The shared audio worker's exact native wait remains
unidentified; the observation is not a Product lifecycle or audio pass.
Subsequently, a temporary copy of the existing hidden-console helper with a
30-second wait observed the real Product's start, pause, resume and stop
completion messages, then its process exit, on both widths. This is bounded
diagnostic evidence, not a pass of the unchanged five-second formal helper;
the helper does not validate the child exit code or audible playback. Its
temporary source and binary were removed.
The existing bounded-PCM unit now also replays a mixed YM/OKI setup after
reset and compares its initial PCM with the pre-reset output, after checking
the queue was cleared. Both-width MyRaidenII unit selections pass 13/13. A
temporary negative build omitting YM reset caused the Sound suite to fail; the
production reset was restored and the x64 suite rebuilt before the final run.
After relinking the current builds, the repository-wide unit selection also
passed 698/698 on each width (x64 110.65 s; x86 97.76 s), sequentially with
six workers. These are unit results, not integration or desktop qualification.
The reference also describes Timer A CSM triggering, absent in this model.
An instrumented x64 20-million-instruction coin/start diagnostic observed no
CSM-enable write; this does not rule out use later in gameplay. The limitation
is retained in TODO and instrumentation was removed.
Modulation depth, envelope
timing, performance and host audio still require qualification. The
candidate is not yet an accepted YM2151 implementation.
The [work-in-progress evidence](../etc/evidence/t7-s81-ym-local-model.md)
records adopted facts and the bounded selected-set observation.

## M1 T7 S80 — Closed

Coordinator actual-change review accepts P1 `5d5ff3bf8`: one MyRaidenII
receiver condition prevents restarting busy OKI voices, and the existing unit
covers mixed busy/free selection and subsequent stop/restart. Both widths
passed focused and full unit checks as qualified in the evidence, and the
selected-set probes completed on both widths. No Shared changes or protected
payload were committed. The diagnostic YM waveform and suspended S79 race
remain T7 requirements; S80 does not claim playable audio or release readiness.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after suspended S79; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S planning, MyRaidenII-local fixes and external emulator behavioral reference as L2. |
| Objective | Determine why selected-set game audio is missing or inaccurate and implement the highest-impact correct MyRaidenII-owned repair supported by evidence. |
| Non-goals | No modification of Lib, Emulator, X86 Core, X86 IBMPC or their tests; no ROM embedding or unapproved third-party source copying. |
| Reference Baseline | S75 observed no nonzero PCM in a bounded early run and identified an L1 diagnostic YM waveform; S76 changed sound-bank and OKI command handling. |
| Candidate Proposal | Trace selected-set sound commands and PCM through the existing real board path, independently inspect available sound references as permitted, and repair demonstrated local defects. |
| Files And ABI Surface | MyRaidenII source and its existing sound tests, integration and task evidence as needed. |
| Applicable Rules | Product source policy, architecture and coding; shared execution and documentation rules. |
| Verification | Focused x64/x86 sound/build regressions, bounded real-set evidence, full units if production changes warrant; distinguish rendered PCM from actual audible desktop output. |
| Asset Needs | Existing external owner ROM set; temporary selected-set output is bounded and removed. |
| Reporting Requirements | Separate command delivery, PCM output, fidelity, desktop audio and game completion claims. |
| Stop Conditions | A necessary repair requires prohibited Shared changes or unapproved third-party source import. |
| Exit Criteria | Demonstrate and repair an identified local sound gap with regressions, or identify the remaining specific limitation without overstating qualification; review and push the complete P. |
| Temporary Work | Existing Ninja trees and external diagnostics staging; no protected content retained. |
| Expected Markers | Real sound commands and nonzero output or an evidence-backed local failure boundary. |
| Original Owner Request | Implement MyRaidenII autonomously without modifying the four specified Shared source/test packages. |
| Similar-Issue Sweep | Inspect both YM and OKI channels and their command, timing and output paths. |

S80's [sound evidence](../etc/evidence/t7-s80-sound-voice-admission.md)
records the local OKI busy-voice fix, its fail-before/pass-after synthetic
regression and real-set PCM observations on both widths. The existing YM
waveform is still diagnostic, not qualified music. Full unit runs passed on
both widths; MyRaidenII units were rerun after relinking all affected tests.
Desktop audio and pause-fence qualification remain open in T7.

## M1 T7 S79 — Suspended, unresolved

Coordinator suspends the narrow pause-fence investigation while pursuing the
independent sound and gameplay requirements. Existing FIFO reconciliation is
not a proven fix. Reopen this work before T7 qualification; no permission to
modify Shared is inferred from this suspension.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S78; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S admission and MyRaidenII-local repairs without changes to Lib, Emulator, X86 Core or X86 IBMPC. |
| Objective | Investigate the reproduced pre-pause input FIFO ordering and, if feasible within the existing contracts, ensure stale controls cannot affect resumed guest execution. |
| Non-goals | No Shared or other App changes, second input queue, new host worker, protected payload or unproven workaround. |
| Reference Baseline | S74 introduced queued releases; a later scripted real-queue probe observed a pre-pause event delivered after the resume boundary. |
| Candidate Proposal | Inspect existing executor, heartbeat, Session notification, queue and driver ownership; qualify a single local ordering or drain mechanism with the existing real-FIFO test before production changes. |
| Files And ABI Surface | MyRaidenII Machine/Product and existing product-owned tests if evidence requires; no Shared modifications or new public API presumed. |
| Applicable Rules | MyRaidenII source policy, architecture and coding; shared execution and documentation rules. |
| Verification | Actual real-FIFO pause/resume regression, affected x64/x86 builds and tests, plus full unit regressions if production changes warrant them. |
| Asset Needs | No ROM needed for synthetic ordering tests; selected-set verification only where justified. |
| Reporting Requirements | Distinguish actual worker ordering, input release, full desktop behavior and game qualification. |
| Stop Conditions | A correct solution demonstrably requires a prohibited Shared change; report the exact contract limitation. |
| Exit Criteria | Identify and resolve the in-scope ordering fault, or record a proven Shared contract limitation without an incorrect local workaround; applicable tests and governance pass, reviewed changes are pushed. |
| Temporary Work | Use existing Ninja trees and bounded background probes; remove temporary local output. |
| Expected Markers | Controlled pre-pause events, pause acknowledgement, resume and guest-visible state are checked at actual queue and execution boundaries. |
| Original Owner Request | Implement MyRaidenII autonomously without modifying the four specified Shared source/test packages. |
| Similar-Issue Sweep | Check repeated pause/resume, stop/reset, queued key press and release, and release-enqueue failure. |

S79 source review confirms the limitation of the existing S74 proof. The
maintained real-FIFO test asserts eventual delivery order, but its synthetic
driver does not execute guest work between each delivered event, so it cannot
prove that an old make is never guest-visible after resume. Machine accepts
input after a RUNNING state check and the worker drains one event per executor
callback; a Session-side running notification queues the product's releases
later. The public Machine contract exposes no input-drain acknowledgement or
pause generation in delivered events. `set_heartbeat` also brackets internal
state-read continuation, so clearing on every heartbeat transition does not
by itself identify a user pause. The only MyRaidenII producers are Session and
its existing release helper; neither supplies an ordered worker-side fence.

Discarding a prefix or using a synthetic key/reset as an undocumented marker
could lose legitimate input or change an existing event meaning; neither is
accepted. Draining until a wake bit clears also does not establish which
concurrently arriving new events may be cleared. This is a contract-boundary
finding, not proof of an observed desktop game failure, nor proof that every
conceivable product policy is impossible. Under the owner's explicit prohibition
on Shared modifications, do not claim an exact pause-boundary fix. Preserve
the existing eventual FIFO reconciliation and keep this as an unresolved T7
qualification item while continuing other MyRaidenII work.

The related stop/reset and failure paths were also checked: cold-run setup
clears the Machine FIFO and Board reset releases the active-low controls;
neither supplies a fence for an ordinary pause/resume. If a reconciliation
release cannot be enqueued, Product requests a stop and reports the failure;
it does not claim the entire release sequence succeeded. The focused Machine
driver, real-FIFO and Product composition units pass 3/3 on each host width.
These existing tests do not prove repeated-pause or first-instruction safety.

## M1 T7 S78 — Closed

Coordinator review accepts P1 `17c01cc96`: matched temporary frames support
a visible second-button response and the longer run shows bounded gameplay
progress. This diagnostic-only batch changes no production or Shared source;
the restored x64 probe builds, MyRaidenII documentation governance and
whitespace checks pass. Full stage, game-over/restart, desktop and actual host
audio qualification remain open in T7.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S77; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S admission and L2 reference models. |
| Objective | Establish a clear game-visible checkpoint for the second button and continue bounded gameplay progression qualification. |
| Non-goals | No prohibited Shared or other App changes, protected payload retention or alternate input path. |
| Reference Baseline | S77 visibly confirmed Right movement and Z fire/score; an X run changed output but its final image did not clearly prove the intended effect. |
| Candidate Proposal | Inspect transient frames at matched phases and, as needed, compare reference behavior as L2; repair only evidenced MyRaidenII defects. |
| Files And ABI Surface | MyRaidenII source, existing tests and task records if warranted; no Shared changes or new public API anticipated. |
| Applicable Rules | MyRaidenII source policy, architecture and coding; shared execution and documentation rules. |
| Verification | Relevant dual-width builds and focused tests for changes; bounded selected-set checks; full units when production changes warrant them. |
| Asset Needs | Existing owner-supplied external selected-set archive; remove temporary captures and extracted media. |
| Reporting Requirements | Distinguish button delivery, visible effect, stage progression, desktop presentation and complete-game qualification. |
| Stop Conditions | A necessary fix requires prohibited Shared changes or an unapproved source/license import. |
| Exit Criteria | The scoped second-button/progression finding is evidenced and resolved or accurately bounded, applicable tests and governance pass, and reviewed changes are pushed. T7 remains open until full gameplay and release qualification. |
| Temporary Work | Existing external diagnostics staging; bounded background probes and cleanup after their processes exit. |
| Expected Markers | A time-aligned visible effect or another explicit guest-semantic checkpoint, not merely a changed hash. |
| Original Owner Request | Continue MyRaidenII without modifying Lib, Emulator, X86 Core or X86 IBMPC production and test packages. |
| Similar-Issue Sweep | Consider press and release handling, transient effects, and continued gameplay independently. |

An x64 temporary probe pressed X at vblank 1350 and captured the frame at
1370. The run completed; the captured image showed a small object ahead of the
aircraft, but without a no-X frame at the same phase its identity and relation
to the button were not established. A separate x64 run with the same schedule
and no X captured vblank 1370: the object was absent. The matched comparison
therefore establishes a visible second-button response at that checkpoint,
but not the full bomb sequence or later-stage behavior. The transient captures
and probe edits were removed.

An x64 selected-set run with the same Coin/Start schedule then held fire from
vblank 1350 for a 60-million-instruction budget. It completed normally; its
final frame visibly showed a later terrain scene, score 800 and `INSERT COIN`.
This is bounded progression evidence only: it does not identify a game-over
transition or boss, prove stage completion, or establish interactive output.
The temporary screen capture and probe edits were removed.
The restored x64 probe builds successfully; the MyRaidenII documentation
governance check and `git diff --check` pass. This is a diagnostic-only S:
there is no production, unit-test, public API, Shared or artifact change.

## M1 T7 S77 — Closed

Coordinator review accepts P1 `5341b01df`: paired scripted runs visibly
demonstrate player movement and firing with score change. Existing driver
units cover all mapped direction and button inputs; the X run below changes
output but does not itself prove a bomb effect, which S78 retains. This is not
an interactive desktop or full-game qualification.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S76; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S admission and L2 reference models. |
| Objective | Determine whether the selected game enters controllable play, and resolve evidenced MyRaidenII-owned gaps in its control and progression path. |
| Non-goals | No prohibited Shared or other App changes, protected payload retention, invented gameplay success, or alternate input path. |
| Reference Baseline | S76 proved credit acceptance, input-sensitive Start progression and a direction-dependent frame digest with a later input edge; the latter did not visually establish movement. |
| Candidate Proposal | Use bounded paired probes at matched guest phases and inspect existing Board, Machine and rendering paths; compare reference behavior as L2 and amend only proven MyRaidenII defects. |
| Files And ABI Surface | MyRaidenII source, existing tests and task records if evidence warrants; no Shared changes or new public API anticipated. |
| Applicable Rules | MyRaidenII source policy, architecture and coding; shared execution and documentation rules. |
| Verification | Dual-width focused tests and builds for any changes; paired selected-set checks; full units if production changes warrant them. |
| Asset Needs | Existing owner-supplied external selected-set archive; temporary captures and extracted media are removed. |
| Reporting Requirements | Distinguish delivery, actual player movement, desktop presentation and complete-game qualification. |
| Stop Conditions | A necessary fix requires prohibited Shared changes or an unapproved source/license import. |
| Exit Criteria | The scoped control/progression finding is evidenced and resolved or accurately bounded, applicable tests and governance pass, and reviewed changes are pushed. T7 remains open until full gameplay and release qualification. |
| Temporary Work | Existing external diagnostics staging; bounded background probes and cleanup after their processes exit. |
| Expected Markers | Matched-phase evidence of player response, not merely different frame hashes. |
| Original Owner Request | Continue MyRaidenII without modifying Lib, Emulator, X86 Core or X86 IBMPC production and test packages. |
| Similar-Issue Sweep | Check directions and buttons through the actual Machine-to-Board route and distinguish display movement from attract behavior. |

S77 paired temporary selected-set probes used the same Coin and later-Start
schedule and 30-million-instruction budget; the second held Right beginning at
vblank 1350. Visual inspection of their final portrait frames showed the
player aircraft centered without Right and at the right edge with Right. The
baseline final digest matched across widths in S76, and the x86 controlled
run reproduced the direction-sensitive digest. Both probe processes completed;
temporary image files and scheduling edits were removed. This establishes a
visible Right response for this bounded scripted scenario, not button behavior,
actual desktop control, complete stage progression or release qualification.
Under the same schedule and budget, a temporary x64 run held Z (fire) from
vblank 1350. Its final frame showed projectiles and player score 140, whereas
the prior no-fire frame showed score 0. This verifies a visible shooting and
score response in that scripted scenario, not bomb behavior, later stages or
interactive desktop/audio qualification. Temporary capture and probe edits
were removed.

A further same-schedule x64 run held X (the second button) from vblank 1350.
Its final digest and sound-command counts differed from the no-button run,
but its final image did not provide an unambiguous bomb-effect checkpoint.
Button delivery is covered by the existing driver unit; the real-game bomb
effect remains unverified. Temporary capture and probe edits were removed.

## M1 T7 S76 — Closed

Coordinator review accepted P1 `1716345d0`: the scope is limited to
MyRaidenII, the selected-set credit and Start sequence now produces observable
progress, the recorded x64/x86 unit results and focused rechecks pass, and no
complete gameplay or desktop qualification is claimed. The additional player
control observation continues in S77.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S75; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic admission and L2 reference models. |
| Objective | Identify why the selected game has not shown observable credit or start acceptance, using the existing Board and sound/input paths. |
| Non-goals | No Shared or other App changes, protected payload retention, invented gameplay success, or second input path. |
| Reference Baseline | S75 observed actual input reads but no attributable progression in paired bounded runs. |
| Candidate Proposal | Compare existing input, sound CPU, interrupt and transport behavior with independently sourced board semantics; use bounded background probes and correct only evidenced MyRaidenII-owned gaps. |
| Files And ABI Surface | MyRaidenII production and existing tests as evidence requires, plus task records; no Shared changes or new public API anticipated. Initial bounded probe experiment changes one existing test constant temporarily; any production fix and its diff estimate require an evidence-led packet revision. |
| Applicable Rules | MyRaidenII source policy, architecture and coding; shared execution and documentation rules. |
| Verification | Relevant dual-width builds and tests; bounded selected-set comparison and complete repository units when production changes warrant them. |
| Asset Needs | Existing owner-supplied external selected-set archive. |
| Reporting Requirements | Distinguish input delivery, credit acceptance and actual play; report audio and desktop verification separately. |
| Stop Conditions | A necessary fix requires prohibited Shared changes or an unapproved source/license import. |
| Exit Criteria | Evidence identifies and resolves the scoped acceptance gap, relevant tests and governance pass, and changes are reviewed and pushed. T7 remains open until full gameplay and release qualification. |
| Temporary Work | Existing external diagnostics staging; bounded probes and cleanup after their child processes exit. |
| Expected Markers | Separate edge delivery, guest reads, sound response and visible progress; a budget stop alone is not success. |
| Original Owner Request | Implement MyRaidenII, using available emulator evidence as L2 without changing the prohibited Shared source and tests. |
| Similar-Issue Sweep | Examine both Coin inputs, Start inputs, sound transport and interrupt handoff, and compare the real reference impulse duration with the local test stimulus. |

After the Board impulse and Sound fixes described below, an x64 selected-set
probe asserted Coin1 at vblanks 300--330 and did not assert Start. At 11 million
instructions its temporary, portrait-oriented final frame visibly showed
`CREDIT 1`. This confirms credit acceptance for that bounded run; it does not
establish gameplay controls, desktop presentation or audible host output. The
temporary capture and probe source change were removed after inspection.
An additional direction-input experiment exposed that the existing probe helper
accepted only 16-bit keys, truncating neutral extended key identities; the
helper now accepts the existing `base_key` type. One run pressing Right after
the original Start schedule produced the same final frame as its no-direction
counterpart, which is not proof that gameplay controls work. Two further x64
20-million-instruction runs used Start at vblanks 750--780, with and without
Right held from vblank 900. Both reached the same final frame digest; the
frame showed a game scene and an INSERT COIN message. This does not establish
whether gameplay began or why direction had no observable effect. In a repeat
of the Right-held run, the guest read the player input register 305 times
while that direction was held; those reads alone do not prove the game used
the input for player movement. Temporary captures and scheduling edits were
removed.
At the same 20-million-instruction budget, a Coin-only run remained on the
credit/title frame while the later-Start run progressed to the game scene;
this supports Start acceptance for that sequence. It does not close the
separate direction-control question or prove an interactive release.
Two x86 30-million-instruction runs used the same later Start schedule, with
Right held from vblank 1350 in only one run. Their samples before the key edge
matched; their final frame digests differed. The no-direction x86 final frame
also matched the x64 no-direction run. This supports an input-sensitive guest
output after the later edge, not a visual proof of player movement or desktop
gameplay. The probe's temporary scheduling and input edits were removed.

Verification of the production changes: the repository unit selection passed
698/698 on each architecture. The updated Sound regression was rebuilt and
passed separately on both widths after its last assertion was added; both
MyRaidenII product candidates and the restored probe also built on both widths.
The NXVM documentation governance target and `git diff --check` passed. These
results do not include an interactive desktop/audio or full-game qualification.

S76's first background x64 probe temporarily shortened Coin1 to vblanks
300--304, matching the four-frame reference impulse while leaving Start1 at
360--390. The sound CPU read Coin during that window, but the final frame
digest still matched S75's no-input result; no nonzero PCM was generated.
The temporary probe change was removed. This rules out neither a delayed or
transient credit display nor another sound/input defect; acceptance remains
unproven. The next investigation is the actual sound-to-main response path.

Temporary Board-local aggregate instrumentation compared 20-million-instruction
x64 no-input and 300--330 Coin / 360--390 Start runs. Each performed 4,017
sound-response writes. The response changed zero times without input and four
times with input; 98 response writes occurred while Coin was held. The main
CPU read the response 2,007 and 2,008 times respectively. No response values or
protected data were recorded. This establishes input-sensitive response writes
and main-side reads, not that a changed response was read or a credit accepted.
The instrumentation was removed. A later temporary aggregate was initially
interpreted as two nonzero response writes and reads during Coin1; the more
direct input-level instrumentation below contradicts its write interpretation.
That earlier conclusion is withdrawn pending an explanation of the measurement.

To check the earlier four-sample blind spot, paired x64 runs used 100 evenly
spaced instruction-budget frame samples with and without the existing Coin1 /
Start1 sequence. All 100 corresponding frame digests matched. This is denser
sampling, not a per-frame proof and not an exact vblank-aligned comparison;
the temporary sample-count edit was removed. Continue examining the guest's
processing of the received response and distinguish attract from active play.

Another paired x64 run compared an observational digest of the ordinary main
RAM range 0x800--0xb7ff after 20 million instructions. Input and no-input
digests differed, despite identical final frame digests. This is an internal
state difference consistent with input having an effect, but it does not
identify a credit, separate Coin from Start, or exclude a timing-dependent
RAM difference. Only digests were emitted; the probe and copied RAM were
discarded. A named semantic checkpoint remains necessary.

An x64 no-input run stopped at 6 million instructions (343 observed vblanks).
Its temporary frame, inspected after the existing portrait transform, showed an
aircraft and copyright text: the local Coin1 threshold at vblank 300 is thus
near that opening presentation, not established to match the reference's
gameplay phase at the same frame number. The temporary image and probe edit were
removed. The separate later 1200--1290 input experiment also failed to change
sampled frames, so this observation alone does not establish a timing fix.

To separate credit visibility from an immediately following Start, paired x64
22-million-instruction runs used no input versus Coin1 only at vblanks
1150--1154, with Start scheduled beyond the run. Both finished normally and
had the same final frame digest. The Coin-only final frame was visibly the
title/logo and copyright, without an identified credit indicator. This one
checkpoint does not exclude a transient indicator. The temporary frame and
probe edits were removed; no ROM or screen payload was retained.

An additional paired semantic check used MAME 0.289 as an L2 black box with
the owner set and Coin1 asserted at frames 300--329, without Start. At frame
600 the reference visibly showed CREDIT 1 and a player-start prompt. A local
Coin-only run with the same nominal edge thresholds reached 616 vblanks at
11 million instructions and still showed an aircraft/copyright presentation,
without an identified credit indicator. The local sound CPU read the held
input 98 times. Equal frame numbers do not establish equal guest phase, so this
is a concrete reference checkpoint and discrepancy, not yet a root cause.
The temporary reference Lua, generated configuration, pixel files and local
probe edits were removed.

The reference layer palette layout exposes a separate, directly evidenced
local rendering gap: middle and foreground tiles use 0x420/0x410 as palette
bases, but their 16-color groups start at 0x600/0x500. S76 also corrects these
two constants in MyRaidenII Video and updates its existing synthetic layer
tests. Estimate: production +2/-2, tests about +8/-4; no Shared changes or
new interface. Verify both widths and repeat the selected-set observation;
this visual correction is not assumed to explain credit acceptance.
The existing graphics smoke passes on x86 and x64 with the corrected layer
indices; selected-set acceptance and full regression remain pending.

The selected-set Sound ROM bank also has a verified L2 mapping gap: the
reference region maps file offset 0x8000 as bank 0 and file offset 0 as bank 1,
with only selector bit 0 used. The local flat-file map instead starts at
0x2000 and uses the whole selector. S76 corrects the existing Sound map and
its existing executable-CPU bank test; estimated production +3/-3 and test
+12/-6, with no Shared changes. This is independently incorrect even if
selected-set execution does not exercise it; credit acceptance remains to be
measured rather than presumed. Reference: MAME raiden2.cpp ROM layout and
shared/seibusound.cpp bank setup/selection, consulted as L2 facts only.
Both widths pass the existing Sound and Graphics smokes after these corrections.
At 22 million instructions the x64 selected-set Coin/Start probe has the same
four frame digests and the same zero-PCM/OKI-stop aggregate as the immediately
preceding run, so neither correction is presented as the acceptance root cause.
After relinking the unit targets, all 698 repository unit tests pass on each
width; the x86 selected-set probe matches the x64 frame and sound aggregates.
The active acceptance investigation continues; these results do not qualify
playable gameplay, real audio output, integration or desktop interaction.

An additional local Sound CPU defect was isolated with the existing smoke:
pending interrupts were delayed by two instructions after EI instead of one.
The implementation now inhibits acceptance for the instruction immediately
following EI, including when interrupts were already enabled. The new
synthetic regression failed before the correction and passes on both widths.
The x64 seven-million-instruction selected-set probe still reports zero
non-silent PCM; this correction alone does not establish coin acceptance or
resolve the observed game failure. No shared source or test was changed.

The four-frame Coin stimulus exposed a separate local OKI command-decoding
fault: an idle control with no voice mask returned INVALID_STATE and faulted
the machine. MAME 0.289's OKI device treats non-pending, high-bit-clear writes
as a stop mask in bits 3--6; a zero mask is harmless. Correct the existing
local decoder and its existing sound smoke (estimated production +7/-7, test
+5/-4). A four-frame selected-set probe then reached its budget with Coin and
Start delivered, nonzero PCM and changed frame output. This is not yet a
credit or gameplay qualification. The public input path still holds Coin for
the host key duration; the selected L2 reference uses a four-frame impulse.
Implement that in the existing Board control owner and extend its existing
input smoke (estimated production +20/-2, test +25/-2); no Shared changes or
public interface are needed. Verify held, release, repeat and both coin slots.

The Board now emits one active-low four-vblank impulse per Coin press edge;
holding the host key does not retrigger it, and releasing early does not cut
it short. The existing Board smoke exercises both slots, early release, a held
key, re-press and reset. The existing Sound smoke exercises harmless zero-mask
controls and correct stop-mask bits. Both smokes pass on x86 and x64. The
unchanged 30-frame host-held selected-set sequence now reaches seven million
instructions on both widths with matching frame/PCM digests, both OKI devices
starting voices, and nonzero PCM. A further x64 11-million-instruction run
completed without a machine fault. A transient rotated final frame showed a
player aircraft, score/life text and game-over text; the picture was deleted.
This is stronger evidence of progression, not proof that movement, shooting,
actual audio delivery, desktop interaction, or release qualification works.

A bounded MAME 0.289 write/read-tap comparison examined the same frame-300
Coin1 / frame-360 Start1 schedule through frame 600. During the Coin hold,
the reference emitted two nonzero sound response writes and its main-side bus
read tap counted two values other than zero or 0xff; the previously measured
earlier local time-window aggregate was interpreted similarly. The MAME bus
tap's lane/mask interpretation was not separately qualified, so the counts do
not prove matching response bytes, guest state or equivalent read lanes.
The reference issued 12 OKI sample-select writes over the whole run; the local
11-million-instruction probe, at 616 vblanks, issued none. Those differing
observations do not establish why or imply equivalent startup phase. The
reference probe emitted counts only and its temporary Lua was removed.

A follow-up directly observes the actual input level at the Sound callback and
the actual response setter while that level is asserted. At Coin1 frames
300--330 the local Sound callback confirms active-low input was read, but no
nonzero response was written while active; MAME's Sound write tap records two
nonzero response writes in the corresponding input interval. This corrects the
earlier indirect local aggregate claim and identifies a narrower observable
Sound-execution discrepancy, not yet its cause. The reference reports only
response index and bit count, not response bytes; all transient instrumentation
was removed. Phase and sample-boundary differences remain possible.

The next bounded comparison found the first active Coin read in both models
within the same four-byte Sound-CPU instruction neighborhood; the engines'
different fetch position conventions were not independently resolved. Sound RAM digests at that point do
not match. This points to an earlier execution or scheduling difference, not
an incorrect Coin register address, but it does not identify the first changed
byte or prove an instruction defect. No guest memory or instruction trace was
retained, and the transient reference/local probes were removed.

## Archived Packet — M1 T7 S75

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S74; one person performs executor and coordinator roles. |
| Admission And Approval | Owner authorized automatic S admission and external emulator behavior as L2. |
| Objective | Determine whether the selected game progresses differently after Coin/Start using the actual current Board and existing integration probe, and identify the next evidenced gameplay receiver. |
| Non-goals | No Shared or other App changes, protected payload retention, invented success, or unrelated recovery framework. |
| Reference Baseline | S65 established bounded execution with Coin/Start but did not prove acceptance or gameplay; S72 and S73 subsequently changed video composition. |
| Candidate Proposal | Compare bounded no-input and vblank-aligned Coin/Start cases, then correct the independently established character/background bit and plane ordering at the existing graphics decoder owner. Do not equate a changed frame with gameplay. |
| Files And ABI Surface | MyRaidenII graphics decoder, existing graphics/compositor tests, diagnostic wrapper, Current and evidence; no Shared change or ABI extension. Initial estimate decoder +2/-2 lines, tests +15..50/-5..25, wrapper +1/-1. |
| Applicable Rules | MyRaidenII source policy, architecture and UI; shared execution and documentation rules. |
| Verification | Stable Ninja builds, bounded owner-ROM probe and cleanup; any code change requires focused tests and full repository units on both widths. |
| Expected Markers | Report actual paired outcomes, accepted input observability, sound/frame status and limitations; no ROM data or raw trace retained. |
| Asset Needs | Existing verified external selected-set archive, read-only. |
| Reporting Requirements | Identify result, comparison limits, actual changes and next receiver; distinguish no-input/control differences from proven gameplay. |
| Stop Conditions | A necessary fix would require the prohibited Shared changes or an unapproved source/license import. |
| Exit Criteria | Paired observation and its actionable disposition recorded, applicable tests and governance reviewed and pushed. T7 remains open unless its full gameplay and release contract is met. |
| Temporary Work | Wrapper-owned unique child under existing external diagnostics root; one probe at a time, bounded 100 million instructions and a 15-minute wall-clock budget; verify child exits and cleanup. |

S75 has corrected the L2 character/background bit and plane ordering. Both
repository-only unit suites pass 698/698, and both widths complete the bounded
selected-set input run. An x64 temporary frame visibly reaches a readable
title; a later aircraft scene also occurs without input and cannot establish
accepted credit. Audio remains silent in these observations, and the YM mixer
is explicitly L1 diagnostic rather than complete synthesis. See the
[evidence](../etc/evidence/t7-s75-gameplay-progression.md). No Shared or other
App files changed. Coordinator review accepts P1 `3e5a96583`; S75 is closed.

## Archived Packet — M1 T7 S74

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S73; one session performs coordinator and executor roles. |
| Admission And Approval | Owner authorized automatic S admission and continued gameplay implementation. |
| Objective | Reconcile MyRaidenII guest controls at the paused-to-running transition so stale held controls do not survive resume. |
| Non-goals | No Shared, other App, new input ledger, public API, change to source-retirement semantics, board input polarity or host binding. |
| Reference Baseline | Session synthesizes source releases only while running; releases after pause do not reach guest. The driver disables heartbeat on the worker before publishing paused state, but currently does not release Board controls there. |
| Candidate Proposal | On the Session control thread, when a PAUSED-to-RUNNING completion is observed, enqueue ordinary key-release events for the actual mapped MyRaidenII controls before processing later Session input. The existing Machine FIFO orders prior accepted input, these releases, and subsequent input; the driver applies them on its worker. Report any rejected release and stop rather than silently leave a partial reconciliation. Do not use an artificial event marker. |
| Files And ABI Surface | MyRaidenII product composition, machine input mapping and existing product/machine tests, Current and evidence/index. No Shared interface or ABI. Initial estimate source +30..60/-5..15, tests +45..100/-0..10. |
| Applicable Rules | MyRaidenII architecture, UI and coding, shared execution/documentation. Source-specific release while running remains Session-owned. |
| Verification | Extend the existing driver and product tests for every mapped control, transition selection and enqueue failure; exercise pause/resume ordering with the actual Machine worker and FIFO; run dual-width focused tests and complete repository-only unit suites, documentation governance and whitespace. |
| Expected Markers | Already accepted pre-resume inputs precede reconciliation releases; later Session input follows them. Each actual mapped control is released once; queue rejection is visible and does not silently continue with partial reconciliation. No claim that releases precede PAUSED publication. |
| Asset Needs | None; synthetic input only. |
| Reporting Requirements | Record actual diff, lifecycle boundary, test results and unverified desktop/RDP behavior. |
| Stop Conditions | FIFO ordering cannot preserve reconciliation, a release failure cannot be reported safely, or a Shared/API change is required. |
| Exit Criteria | Single Board-owned control state and worker-side release, complete focused and dual-width repository units, reviewed and pushed. |
| Original Owner Request | Implement a playable MyRaidenII with correct lifecycle and input, without unnecessary user approval or physical-hardware blockers. |
| Similar-Issue Sweep | Inspect pause, reset, stop, focus loss, source retirement, state-read continuation, held coin/start/direction/buttons and failure propagation. |

S74 executor delivery uses ordinary queued releases after the paused-to-running
completion, with reported stop on partial admission failure. Focused tests and
the actual Machine FIFO regression pass on both widths; the complete `unit`
suite passes 698/698 on each. The [evidence](../etc/evidence/t7-s74-pause-controls.md)
records the rejected heartbeat-only candidate and remaining desktop, RDP and
real-game verification limits. Coordinator actual-change review accepts P1
`5a2dc85c0`: no Shared or other App files changed, FIFO rejection is not silently
reported as success, and the maintained regression exercises the real Machine
worker. S74 is closed; T7 remains open for the remaining gameplay work.

## M1 T7 S73 Closure

Coordinator review accepts P1 `0e80c5f1e`: the Machine driver alone converts
native Board pixels to ROT270 portrait; capture failure preserves the output
slot. The existing driver test covers the four corners, an interior pixel,
dimensions and failure; both Product targets built and each complete unit suite
passed 697/697. No Shared component, other App, guest raster or public API was
changed. The [evidence](../etc/evidence/t7-s73-portrait-output.md) records the
L2 source, scratch-memory cost and unverified real-game/desktop boundaries.

## Archived Packet — M1 T7 S73

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S72; one session performs coordinator and executor roles. |
| Admission And Approval | Owner approved automatic S admission within T and use of external emulator behavior as L2. |
| Objective | Publish the native 320x240 Board frame as a correctly oriented 240x320 ROT270 portrait frame through the existing Machine driver. |
| Non-goals | No Shared, other App, Core guest raster, control mapping, renderer, media, API, thread, queue or physical aspect change; no gameplay or release claim. |
| Reference Baseline | Current driver publishes Board dimensions unchanged. T4 source disposition and the MAME Raiden II driver designate native 320x240 and ROT270. |
| Candidate Proposal | Preserve the existing Board frame copy and one output route; use Machine-owned scratch storage to rotate its native pixels into the existing KVM frame, publish only after successful capture, and retain current sequence/failure semantics. |
| Files And ABI Surface | MyRaidenII machine driver, existing driver smoke, Current and evidence/index; no public interface. Estimated source +15..30/-3..6, tests +15..35/-3..6. |
| Applicable Rules | MyRaidenII source policy and architecture/coding; shared execution and documentation. The orientation is L2, not a physical-aspect claim. |
| Verification | Existing machine driver unit proves orientation with distinct corners and an interior sample, frame size/stride, failure and sequence; build and run focused x64/x86, complete repository-only unit suites, documentation governance and whitespace. Long runs use persistent background sessions. |
| Expected Markers | Native top-left maps to portrait bottom-left, native top-right to portrait top-left; dimensions become 240x320. No frame is published on capture failure. |
| Asset Needs | None; synthetic frame and existing local L2 source only. |
| Reporting Requirements | State exact direction, model grade, actual source/test diff, tests, unresolved gameplay and desktop checks, and artifact status. |
| Stop Conditions | Contradictory orientation evidence, required Shared API change, inability to preserve frame failure behavior, or a licensing conflict. |
| Exit Criteria | One Machine output conversion, meaningful corner/interior regression and complete required dual-width units; actual diff reviewed and pushed. |
| Original Owner Request | Implement MyRaidenII and use independent emulator evidence as L2 without blocking for physical hardware. |
| Similar-Issue Sweep | Check all frame-copy callers, input mapping, KVM dimensions, failure/sequence and native Board probes; do not rotate the Board or introduce a parallel presenter. |

## Archived Packet — M1 T7 S51

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S50; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII qualification. This S is read-only analysis of the X86 Core internal case-error diagnostic reached by S50; it admits no Shared change. |
| Objective | Audit every existing `VCPUINS_EXCEPT_CE` producer, its overloaded detail-code contract and available copied diagnostic fields, then decide the smallest source-policy-compliant way to classify S50's finite Core terminal without retaining guest payload. |
| Non-goals | No source/test/API/build/manifest/artifact/media change; no ROM probe rerun, trace retention, raw guest instruction/address output, exception suppression, special-case map, guessed opcode repair or public-interface expansion. |
| Reference Baseline | S50 establishes an identical two-width Core case-error-class terminal after crossing S40's former Sound receiver. `exception_code` is currently an internal detail value rather than an enumerated cause. |
| Candidate Proposal | Inventory existing CE producers and their detail domains; inspect existing diagnostic copy/observation routes and tests. If no existing finite classifier exists, record the exact minimum proposed diagnostic boundary for a separately approved receiver. |
| Files And ABI Surface | Current and one evidence record/index only. No source/test/build/manifest/public interface/Shared/product artifact/ROM/media file changes. Estimated documents +45..110/-0..15. |
| Applicable Rules | MyRaidenII and Shared Architecture/Coding/Execution/Documentation rules; source policy. X86 Core remains the sole CPU owner; external assets are not accessed by this S. |
| Verification | Static source inventory, affected existing-test review, documentation governance and whitespace. No dynamic run is claimed or required. |
| Expected Markers | A complete owner/discriminator ledger establishes whether the existing copied snapshot can classify the terminal; any needed new diagnostic is isolated from machine semantics and deferred to an explicit receiving packet. |
| Asset Needs | None. |
| Reporting Requirements | Record source-level cause classes, existing observer limits, changed/no-changed status and proposed boundary only. Do not record guest payload, bytes, addresses or traces. |
| Stop Conditions | Ambiguous/overlapping current detail contracts, a required public Shared change, source-policy conflict or any need to execute a raw trace stops selection and records the boundary. |
| Exit Criteria | Complete CE-owner audit is indexed; it either identifies an existing safe classifier or specifies a minimal separately admitted diagnostic need; no code path is modified. |
| Original Owner Request | Continue MyRaidenII under governance and use precise component boundaries rather than patching a first observed failure. |
| Similar-Issue Sweep | Review all CE detail writers, copied snapshot consumers, current X86 Core diagnostic tests and MyRaidenII probe use; distinguish an internal implementation invariant from a guest architectural exception. |

## M1 T7 S51 Closure

The source audit establishes that the S50 detail identifies the existing Core
memory-provider failure path for the MyRaidenII COP command window.  The
overloaded CE detail is not an opcode identifier, so no X86 Core observation
or interface change is justified.  The local COP query accepts reads while its
read callback rejects them; external L2 mapping marks the window write-only.
The next receiver is therefore a bounded App COP read-contract repair, not a
CPU/Shared workaround.  Documentation governance and whitespace checks pass;
no source, test, build, manifest, public interface, artifact, ROM or media
file changed.

## Archived Packet — M1 T7 S50

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S49; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation and bounded external-ROM qualification. This S resumes only S40's post-COP full-budget qualification after S41--S48 completed its transferred Sound CPU receiver. |
| Objective | Rebuild and run the existing selected-set probe once per width with its existing vblank-aligned Coin/Start sequence and fixed 100,000,000-instruction containment budget; record its finite result without changing emulator behavior. |
| Non-goals | No source/test/API/build/manifest/release-artifact change; no new input route, ROM/media commit, raw trace/address/opcode/payload capture, external code import, renderer, audio claim, desktop claim, gameplay claim or speculative repair. |
| Reference Baseline | S40 crossed its COP admission boundary but full-budget runs then stopped in the Sound DD/FD executor. S41--S48 reconcile the applicable indexed/ED Sound families. S34/S35 establish the exact existing vblank-aligned delivery and consumption path. |
| Candidate Proposal | Reuse the existing probe target and external wrapper exactly as registered, passing `--coin-start-frame-sequence` and the already supported maximum 100,000,000 budget. The wrapper alone stages verified owner media below the external diagnostics root and deletes its child. |
| Files And ABI Surface | Current and one evidence record/index only. No production/test/build/manifest/public interface/Shared/product artifact/ROM/media change. Estimated documents +40..100/-0..15. |
| Applicable Rules | MyRaidenII Architecture and Coding; shared Architecture, Coding, Execution and Documentation rules; source policy. Every build/probe runs in persistent background terminal sessions. |
| Verification | Build the existing probe in both stable Ninja trees; invoke the existing wrapper once per width; compare only finite aggregate outcome and delivery facts; verify cleanup, documentation governance and whitespace. |
| Expected Markers | Both widths either reach the same bounded success budget or the same finite existing owner category after S40's old Sound boundary. Neither result by itself proves a title screen, accepted credit, gameplay, graphics fidelity, audible audio or release readiness. |
| Asset Needs | Read-only external archive `O:\assets\raidenii\raiden2.zip`, verified through the recorded inventory; staging only under `O:\assets\raidenii\myraidenii-diagnostics\`, automatically removed. |
| Reporting Requirements | Record width, budget, finite terminal, existing input-delivery result, aggregate evidence and staging cleanup only. Do not retain protected payload, guest bytes, addresses, traces or third-party code. |
| Stop Conditions | Archive/inventory mismatch, missing target, inconsistent widths, non-finite behavior, retained stage or terminal outside established owner categories stops without repair selection. |
| Exit Criteria | One bounded maximum-budget diagnostic per width completes with cleanup checked, evidence is indexed, and the next receiver is selected only from its finite owner-valid result. |
| Original Owner Request | Continue MyRaidenII under governance; use L2 external results only as such, keep assets outside the repository and execute all long tasks in background. |
| Similar-Issue Sweep | Preserve S34/S35's existing vblank schedule and all four edges; compare S40's former Sound boundary against the post-S41--S48 result; do not weaken fault handling or re-open already qualified input routes. |

## M1 T7 S50 Closure

Sequential coordinator review accepts the bounded two-width qualification.
Both widths deliver the existing four vblank-aligned input edges and reach the
same finite X86 Core case-error-class terminal at 43,714,177 instructions,
well before the containment cap.  The former Sound decoder receiver is not
present; no COP or Board-control terminal is reported.  Staging cleanup,
documentation governance and whitespace checks pass.  The result is a
receiving boundary only: the next S must audit the complete existing Core
case-error owner/family before proposing any repair.  No source, test, build,
manifest, public interface, artifact, ROM or media file changed.

## Archived Packet — M1 T7 S49

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S48; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation and bounded external-ROM diagnostics. This S is admitted to measure the post-S45--S48 selected-set terminal before selecting any further receiver. |
| Objective | Rebuild and run the existing selected-set startup probe once per supported host width, record only its finite terminal category, and determine whether the completed local CPU families changed the next owner-valid repair boundary. |
| Non-goals | No production/test/API/build/manifest/release-artifact change; no ROM/media commit, raw guest trace, address, opcode, payload, desktop claim, gameplay claim, guessed decoder repair, or Shared change. |
| Reference Baseline | S45's original post-batch probes stopped at `DECODER`; S46--S48 then complete the admitted ED pair, NEG, RRD and RLD receivers. The existing probe and external wrapper remain the sole owner-ROM diagnostic path. |
| Candidate Proposal | Use the already registered probe target and existing wrapper with the verified inventory and external archive. Stage only under the caller-owned external diagnostics root; retain only neutral category/exit evidence and remove the wrapper-created staging child after each run. |
| Files And ABI Surface | Current and one evidence record/index only. No source, test, public interface, build graph, manifest, Shared component, product artifact, ROM or media file changes. Estimated documents +35..90/-0..15. |
| Applicable Rules | MyRaidenII Architecture and Coding; shared Architecture, Coding, Execution and Documentation rules; source policy. Long builds/probes run only as persistent background terminal sessions. |
| Verification | Build the existing `myraidenii-selected-set-startup-probe` target and invoke it once on x64 and once on x86 through `Invoke-SelectedSetStartupProbe.ps1`, with the fixed 2,000,000-instruction budget; verify wrapper cleanup, documentation governance and whitespace. |
| Expected Markers | Each width either reaches the same finite category or produces a bounded reproducible diagnostic failure. A matching `DECODER` category triggers a complete applicable local decoder-family inventory before code selection; it never licenses a single-opcode patch. |
| Asset Needs | Read-only `O:\assets\raidenii\raiden2.zip` verified against `docs/myraidenii/etc/evidence/t1-s1-rom-inventory.json`; temporary extraction only below `O:\assets\raidenii\myraidenii-diagnostics\`, removed by the wrapper and checked afterward. |
| Reporting Requirements | Record host width, finite result, budget, target identity, staging cleanup and unexecuted desktop/audio/gameplay validation. Do not record guest bytes, addresses, instruction traces, ROM payloads or proprietary source. |
| Stop Conditions | Archive/inventory mismatch, missing probe target, non-finite result, inconsistent width result, retained staging, or a terminal outside existing owners stops the S and transfers a bounded diagnostic conclusion; no speculative repair. |
| Exit Criteria | Both widths have one bounded run with cleanup verified; a source-policy-compliant evidence record is indexed; the next receiver is either an owner-valid complete family or an explicit research boundary. |
| Original Owner Request | Continue MyRaidenII under governance; use external assets only outside the repository, implement by complete owner-valid families, and run every long operation in background. |
| Similar-Issue Sweep | Compare the real terminal with the S43/S44 static decoder inventory and the S45--S48 completed families before naming another receiver; do not select an opcode only because it is first observed. |

## M1 T7 S49 Closure

Sequential coordinator review accepts the bounded two-width diagnostic.  Both
existing startup probes complete the 2,000,000-instruction budget with a zero
wrapper exit status and without a decoder, map, COP, control or CPU terminal.
The external wrapper removes its generated staging child, and documentation
governance plus whitespace checks pass.  This evidence establishes continued
boot/attract execution only: neutral input was used, so it makes no title,
coin/start, gameplay, audio-output, desktop, RDP or release claim.  The next
receiver must select an unclosed owner-valid hardware or Product boundary
rather than adding a speculative CPU repair.  S19/S31/S34/S35 already cover
the existing controlled input paths, so S49 does not reopen that work.  No
source, test, build, manifest, public interface, artifact, ROM or media file
changed.

## Archived Packet — M1 T7 S48

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S47; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation and routine bounded in-scope receivers. This S consumes the S46 ED ledger's CPU-local scalar/decimal subset. |
| Objective | Complete all eight documented `NEG` ED aliases and the two decimal memory forms `RRD` and `RLD` in the sole Sound ED executor. |
| Non-goals | No I/R refresh-state transfer, port or block I/O, map widening, external source import, Shared/public interface, queue, thread, renderer, product, ROM probe, or release artifact change. |
| Reference Baseline | The pinned original Zilog Z80 CPU User Manual UM008011-0816 is L3 for the opcodes, flag effects and 8/18-T-state timings. The static S47 follow-up audit confirms A/F, HL and the Sound memory owner already exist. |
| Candidate Proposal | Reuse the existing 8-bit subtract helper for all `NEG` aliases. Add one small local decimal-nibble helper or direct cases for `RRD/RLD`, using the existing read/write helpers and logic-flag helper while retaining carry. |
| Files And ABI Surface | MyRaidenII `core/sound.c`, existing Sound/Board smoke, Current, one evidence record/index. No header, public API, Shared component, new object, or persistent state. Estimated production +20..70/-0..20; tests +45..130/-0..30; documents +45..100/-0..20. |
| Applicable Rules | MyRaidenII Architecture and Coding; shared Architecture, Coding, Execution and Documentation rules; source policy. Sound remains the one ED executor, flag owner and memory-map client. |
| Verification | Build/run focused Sound and Board units and the full MyRaidenII unit label on x64/x86; test all NEG aliases, both decimal directions, flag/carry behavior, map failure and unchanged decoder rejection; run whitespace/documentation checks. |
| Expected Markers | All ten forms use existing local state/owners, accurate L3 nominal ticks, no duplicate map/flag path, unchanged undefined ED rejection, and no I/R state implied by this receiver. |
| Asset Needs | The pinned original Zilog manual is read-only outside the repository; no ROM/media input or retained temporary research output is needed. |
| Reporting Requirements | Record L3 facts, actual source/test line deltas, retained owner paths, dual-width proof, no-release rationale, and desktop/audio validations not run. Do not retain guest bytes, addresses, traces, ROM payloads or third-party code. |
| Stop Conditions | A required I/R state contract, unowned map behavior, Shared/public API, conflicting primary source, non-finite behavior or failing unchanged regression stops and transfers the issue. |
| Exit Criteria | All ten forms exist at one owner; focused semantics/failure paths and both complete unit labels pass; evidence is indexed; actual diff review finds no second executor, map or flag path. |
| Original Owner Request | Continue MyRaidenII under governance; use L3 only for directly sourced manual facts, do not import protected media/source, and run long work in background sessions. |
| Similar-Issue Sweep | Reconcile the complete legal NEG alias set and both decimal directions together; retain accumulator/refresh transfers, port forms and block forms as explicit later ledger receivers rather than leaving same-family omissions hidden. |

S48 closes after implementing all eight legal `NEG` aliases and both decimal
memory exchanges at the one Sound ED executor.  Focused Sound/Board tests and
the complete twelve-test MyRaidenII label pass on x64 and x86.  The receiver
does not add I/R state, external map routes, release artifacts or a selected-ROM
qualification claim; those residual ED families remain explicit later work.

## Archived Packet — M1 T7 S47

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S46; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation, manual-derived L3 instruction work and ordinary in-scope changes without repeated approval. This S consumes the S46 CPU-only ED pair-family receiver. |
| Objective | Complete `ADC HL,ss`, `SBC HL,ss`, `LD (nn),dd` and `LD dd,(nn)` for all four `ss`/`dd` selections at the sole Sound ED executor. |
| Non-goals | No port or block I/O, map widening, accumulator/refresh transfer, decimal rotate, ROM probe, Shared/public interface, queue, thread, renderer, product or release artifact change. |
| Reference Baseline | The original Zilog UM008011-0816 is L3 for all sixteen documented forms, their flags and 15/20-T-state timings. S46 corrects the prior label: existing `ED 52` is `SBC HL,DE`, not ADC. |
| Candidate Proposal | Extend the private 16-bit arithmetic helper only enough to distinguish ordinary add from full-flag ED ADC; reuse its existing subtract behavior for ED SBC. Generalize the existing DE-only absolute pair transfer cases through the existing pair accessors and read/write helpers. |
| Files And ABI Surface | MyRaidenII `core/sound.c`, existing Sound smoke, Current, one evidence record/index; correction to S46 evidence. No header, public API, Shared component or new object. Estimated production +35..95/-10..30; tests +55..150/-0..35; documents +45..100/-0..20. |
| Applicable Rules | MyRaidenII Architecture and Coding; shared Architecture, Coding, Execution and Documentation rules; source policy. Sound owns execution/flags, its existing map owns memory access, and one decoder remains the only instruction path. |
| Verification | Build/run focused Sound and Board units and the full MyRaidenII unit label on x64/x86; test all pair selections plus arithmetic carry/overflow and transfer direction; run whitespace/documentation checks. No selected-ROM probe is required because this CPU-only batch does not itself establish the previous category's opcode. |
| Expected Markers | Sixteen documented forms use one pair selector and existing helpers; ED arithmetic records full `S/Z/H/PV/N/C`, ordinary add behavior remains unchanged, transfer failures propagate, and undefined ED forms remain rejected. |
| Stop Conditions | A needed port/device contract, Shared/public API, new state owner, conflict with the manual, non-finite behavior or failing unchanged ordinary-add regression stops and transfers the issue. |
| Exit Criteria | All sixteen forms are present at one owner; focused semantic/error paths and complete dual-width unit labels pass; source-grade evidence and correction are indexed; actual diff review finds no duplicate map or arithmetic path. |
| Original Owner Request | Continue MyRaidenII under governance, use L3 only for directly sourced manual facts, retain external behavior as L2 when needed, and run long work in background sessions. |

S47 closes after one source-local decoder extension: all four pair selectors of
`ADC HL,ss`, `SBC HL,ss`, `LD (nn),dd`, and `LD dd,(nn)` now use the existing
Sound pair and memory owners.  Focused Sound/Board tests and all twelve
MyRaidenII unit tests pass on both x64 and x86.  The receiving evidence records
the corrected S46 opcode name and the remaining ED families; no release,
selected-ROM, gameplay, timing-accuracy, or Shared-component claim is made.

## Archived Packet — M1 T7 S46

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S45; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued M1 implementation, primary-manual L3 facts and ordinary in-scope work without repeated approval. This is a static receiving audit for S45's finite `DECODER` transfer. |
| Objective | Reconcile the sole Sound ED decoder into complete documented semantic families and select the smallest coherent implementation batch. |
| Non-goals | No ROM probe, map widening, I/O-device modeling, external code/table import, Shared change, public ABI, queue, thread, renderer, product or release artifact change. |
| Reference Baseline | S43 retains the complete ED default inventory; S45 completes the base accumulator/carry family but leaves the selected-set category at `DECODER`. The pinned original Zilog UM008011-0816 is the L3 source for ED operation, flags and clocks. |
| Candidate Proposal | Audit the existing ED switch and original instruction families, separate pure register/memory CPU forms from forms requiring an unevidenced Sound I/O map, and nominate a complete pair-arithmetic/absolute-transfer receiver if its ownership is already local. |
| Files And ABI Surface | Current, one evidence record/index only. No source, test, build, manifest, public interface, Shared component, ROM/media or executable artifact change. Estimated documents +55..120/-0..20. |
| Applicable Rules | MyRaidenII Architecture and Coding; shared Architecture, Coding, Execution and Documentation rules; source policy. The existing Sound executor remains the only decoder and Sound map remains the sole map owner. |
| Verification | Inspect the complete local ED switch against the primary manual, perform source-policy/documentation/whitespace checks, and review the resulting receiver for one owner and no implied map behavior. |
| Expected Markers | Each documented ED family has an explicit implemented, receiving or deferred disposition; undefined encodings remain rejected; one bounded follow-up receiver has a complete opcode/flag/timing contract. |
| Stop Conditions | Required map behavior, port/device semantics, external-code import, a Shared/public contract, conflicting primary facts, or a non-finite family stops selection and records the boundary. |
| Exit Criteria | A complete L3-backed ED-family ledger exists, no guest payload is retained, the next receiver is bounded and owner-valid, checks pass, evidence is indexed and the packet is closed. |
| Original Owner Request | Continue MyRaidenII under governance, use original manuals as L3, external emulators only as L2 where needed, do not import protected source/media, and run long tasks in background sessions. |

## M1 T7 S46 Closure

Sequential coordinator actual-change review accepts P1 `f9c65a50c`. The
source-free ledger reads the entire local ED decoder against the pinned original
manual and isolates its next complete CPU-only receiver: four `ADC HL,ss`, four
`SBC HL,ss`, four absolute pair stores and four absolute pair loads. Port I/O,
block, accumulator/refresh and decimal-rotate behavior remain outside this
receiver. Documentation governance and whitespace checks pass; no source,
test, Shared component, map, artifact or external asset changed.

## Archived Packet — M1 T7 S45

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S44; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued M1 implementation, original-manual L3 facts, bounded L2 external behavior where needed, and ordinary in-scope work without repeated approval. This S consumes only S44's `DECODER` transfer. |
| Objective | Complete the finite Z80 base accumulator/carry-flag family at the sole local Sound executor: `RLCA`, `RLA`, `RRCA`, `RRA`, `DAA`, `CPL`, `SCF`, and `CCF`. |
| Non-goals | No ED/index/CB expansion, Sound-map widening, YM/OKI change, timing-raster claim, guest trace/data retention, external-code import, Shared change, new CPU, second decoder, queue, thread or product behavior. |
| Reference Baseline | S43 inventories the base default and S44 identifies the selected-set terminal only as `DECODER`. The pinned original Zilog UM008011-0816 gives the eight opcode, operation, flag and four-T-state facts; existing Sound owns all execution and flag state. |
| Candidate Proposal | Repair the existing accumulator rotate flag mask once, add the three absent forms and decimal-adjust logic at the same base dispatch owner, then use existing ROM-free Sound/Board paths for result, flag-sensitive control-flow, reset and failure proof. |
| Files And ABI Surface | MyRaidenII `core/sound.c`, existing Sound/Board smokes, Current, one evidence record/index and required manifests only. Private helpers permitted only when they consolidate the four accumulator rotate flag writes. No public interface or ABI change. Estimated production +35..90/-0..25; tests +55..150/-0..40; documents +45..90/-0..15. |
| Applicable Rules | MyRaidenII Architecture and Coding; shared Architecture, Coding, Execution and Documentation rules; source policy. Sound remains App-owned Core, uses Lib types/status, has one executor and one reset owner. |
| Verification | Build and run affected Sound/Board units plus full MyRaidenII unit label on x64/x86; run static source/manifest/doc/whitespace checks; run one bounded persistent-background selected-set probe per width only after ROM-free proof; clear external staging. |
| Expected Markers | All eight forms execute at the same owner, documented flag masks and DAA result/carry behavior hold, reset remains clear, both widths pass, and the selected set either advances or reports a finite next category without a guessed repair. |
| Asset Needs | Read-only original Zilog manual outside the repository and owner-supplied `O:\assets\raidenii\raiden2.zip`; temporary files only below `O:\assets\raidenii\myraidenii-diagnostics\`, removed after each owned background process exits. |
| Reporting Requirements | Record adopted manual facts and grade, actual source/test line deltas, retained executor/flag owner, dual-width proof, probe outcome, staging cleanup and any unexecuted desktop/audio verification. Do not record guest bytes, addresses, instruction traces or ROM payload. |
| Stop Conditions | A needed behavior outside this eight-form family, conflicting primary fact, missing testable existing path, map/ED/index receiver, Shared/public contract or nondeterministic result stops and transfers the receiver. |
| Exit Criteria | One existing decoder owns all eight forms; no duplicate flag path exists; ROM-free result/flag/reset/failure proof and both-width units pass; bounded probe outcome is recorded without a gameplay claim; evidence names the next receiver and staging is empty. |
| Original Owner Request | Continue implementing MyRaidenII under its governance, use source-graded L2 where no physical source exists, do not import third-party code or protected media, and keep long tasks in background sessions. |
| Similar-Issue Sweep | Review all base accumulator/carry forms and their flags together, plus the existing indexed/CB rotate helpers only to confirm their distinct full-flag contract is not accidentally changed. Review every base unsupported default in the family before declaring the batch complete. |

## M1 T7 S45 Closure

Sequential coordinator actual-change review accepts P1 `8fbec9654`.  The sole
Sound decoder now owns the admitted eight-form accumulator/carry batch, with
one private rotate-flag helper and one decimal-adjust owner; no Board map,
Shared component, public interface, queue, thread, product path or release
artifact changed.  Existing Sound and Board smokes cover result, flag-sensitive
control flow, reset and decoder-category continuity.  The complete MyRaidenII
unit label passes 12/12 on x64 and x86.  One persistent-background selected-set
probe per width remains at the same finite `DECODER` category and external
staging is empty.  This S makes no startup, audio, gameplay or hardware-timing
claim; the next receiver must select a complete decoder family from the static
inventory and primary authority.

## Archived Packet — M1 T7 S44

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S43; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued M1 work, bounded owner-ROM diagnostics, L2 external references where primary manuals are absent, and ordinary in-scope work without repeated approval. This S consumes only the S43 diagnostic transfer. |
| Objective | Distinguish the two finite post-S42 Sound error classes—decoder rejection versus existing unified Sound-map rejection—without retaining a guest byte, address, opcode, instruction trace, media payload or mutable guest state. |
| Reference Baseline | S43 establishes that Sound advance can propagate `LIB_STATUS_UNSUPPORTED` from its decoder default or its unified read/write map default. The existing Sound observation already reaches Board and the selected-set Probe without creating another execution path. |
| Candidate Proposal | Add one resettable enum field to the existing Sound observation: none, decoder or map. Set it only at the two existing unsupported-return owners; Board copies it through its existing Sound observation getter and the Probe prints only that finite category. Extend the existing Sound/Board smokes for both categories and reset. |
| Files And ABI Surface | MyRaidenII `core/sound.[ch]`, `core/board.[ch]`, existing Sound/Board smokes and selected-set Probe, Current and one evidence record/index only. No Shared component, new getter, second decoder/map, guest-state capture, ROM/media retention, renderer, queue, thread or host route. Estimated production +18..45/-0..8; tests +35..100/-0..15; documents +45..90/-0..15. |
| Verification | Build/run affected Sound and Board tests plus the complete MyRaidenII unit label on x64/x86; run one bounded selected-set Probe per width in persistent background sessions; clean staging; run manifest/documentation/whitespace checks. |
| Expected Markers | Synthetic decoder/map failures report their own category and reset to none; the live Probe reports one matching category on both widths; no successful execution, map behavior or timing changes. |
| Stop Conditions | Need for a separate port map, guest payload/address/opcode capture, an unbounded trace, external source/code/table import, a Shared/public cross-product contract, a different failure owner, nondeterminism or a guessed repair stops and transfers the receiver. |
| Exit Criteria | One existing Sound observation owns the finite category; current Board/Probe paths copy it; synthetic category/reset coverage and x64/x86 runtime results agree; staging is empty; evidence selects the next bounded receiver without a guessed emulation behavior. |

## M1 T7 S44 Closure

Sequential coordinator actual-change review accepts P1 `0a1db7775`. One Sound
observation now classifies only the existing terminal owners as decoder or
unified map, while Board and the existing Probe only copy that finite result.
Synthetic Sound and real Board-path smokes cover both categories and reset;
the complete MyRaidenII unit label passes 12/12 on x64 and x86. One persistent
background selected-set Probe per width reaches the same `DECODER` category;
external staging is empty. The result admits no guessed instruction repair and
transfers only a source-authorized complete decoder-family batch to the next
packet. No Shared component, ROM/media, executable artifact, renderer, queue,
thread, map route, timing behavior or release claim changed.

## Archived Packet — M1 T7 S43

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after coordinator-closed S42; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued M1 work, permits L2 external references where primary documentation is absent, and directed ordinary in-scope work to proceed without repeated approval. This is a read-only ledger S; it changes no production, test, build or artifact path. |
| Objective | Reconcile the complete finite Sound Z80 `LIB_STATUS_UNSUPPORTED` surface before selecting a repair for the deterministic post-S42 receiver. |
| Reference Baseline | Both persistent background selected-set Probes cross S42 and stop with the same Board-runtime `LIB_STATUS_UNSUPPORTED` detail. Static control flow shows Sound advance can return that status only from its existing instruction/interrupt/device execution path; the runtime result alone does not establish a particular guest opcode or device access. |
| Candidate Proposal | Inventory every base, CB, ED, DD/FD and DD/FD-CB decoder disposition plus the finite Sound interrupt/device status branches. Map each unimplemented finite family to the existing executor owner, existing regression coverage and available L3/L2 authority; distinguish unsupported program forms from deliberately unsupported device routes. Do not record guest bytes, addresses, instructions, media payload or a trace. |
| Files And ABI Surface | Current, one evidence ledger and its index only. No source, test, build, manifest, public interface, Shared component, ROM/media, renderer, queue, thread or host route changes. |
| Verification | Independently review the sole Sound executor and its existing ROM-free smoke against the complete static instruction-family inventory; run documentation governance and whitespace checks. No runtime probe is rerun for a documentation-only reconciliation. |
| Expected Markers | One complete finite ledger states which owner/family can produce the observed status, which forms are already implemented, and what exact bounded repair batch may next be admitted. |
| Stop Conditions | Any need for guest payload, raw opcode/address capture, external source/code/table import, a guessed behavior, a Shared/public cross-product contract, or a non-finite receiver stops this S and transfers the gap. |
| Exit Criteria | The entire static Sound unsupported surface has an explicit disposition and source-grade basis; no individual runtime checkpoint is mistaken for whole-family coverage; an evidence record identifies the next bounded implementation batch or a true external blocker. |

## M1 T7 S43 Closure

Sequential coordinator actual-change review accepts P1 `f972ef203`. The
inventory covers every static Sound unsupported source and confirms that the
post-S42 status alone cannot distinguish a decoder gap from an unowned Sound
map access. It adds no production or test path. Documentation governance and
whitespace checks pass. The next admitted S must use the one existing Sound
error return to report only that category; no implementation semantics are
selected by this documentation-only result.

## Archived Packet — M1 T7 S42

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S41 transfer; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued M1 work, permits external emulator behavior as L2 where primary documentation is absent, and directed in-scope non-degrading work to proceed without repeated approval. |
| Objective | Complete the finite Sound Z80 DD/FD-CB transform receiver reached after S41, through the sole existing indexed executor. |
| Reference Baseline | Both widths pass S41's former indexed-prefix receiver and stop at the same later Sound receiver after 25,416,482 instructions. Temporary category-only diagnostics identify Sound, not COP; no guest bytes, instructions, addresses or media payload are retained. |
| Candidate Proposal | Share the existing CB transform arithmetic between ordinary and indexed CB execution. Preserve one Sound executor, memory route and flag owner; apply the existing indexed memory write-back/register-copy contract. Use a documented Z80 rule where available and record any external-emulator-only conclusion as L2. |
| Files And ABI Surface | `src/myraidenii/core/sound.c`, its existing ROM-free Sound smoke, Current and one evidence record/index only. No Shared/public interface, Board/COP path, new queue, ROM/media or copied source/table. |
| Verification | Extend the existing Sound smoke through its real executor, pass focused and complete MyRaidenII unit labels on x64/x86, then run one bounded selected-set Probe per width with staging removed. |
| Stop Conditions | Need for raw guest payload, an unsupported non-finite opcode family, a new device route, a Shared/public contract, nondeterminism or a failure outside the existing Sound owner stops and transfers the gap. |
| Exit Criteria | The finite indexed transform family is covered through the single executor and qualified on both widths, or its explicit unresolved boundary is recorded without a guessed production behavior; staging is empty and actual diff review is complete. |

## M1 T7 S42 Closure

Sequential coordinator actual-change review accepts P1 `aaaf124a2`, P2
`1f933e64b` and P3 `6c7c9ac70`. The ordinary and DD/FD-CB transform paths now
share one private Sound helper; indexed memory write-back and optional register
copy retain the existing executor, memory route and flag owner. The existing
ROM-free Sound smoke covers the finite indexed transform cases without a second
decoder fixture or a Shared/public contract.

The current complete MyRaidenII unit label passes 12/12 on both x64 and x86.
One persistent background selected-set Probe per width crosses S42's previous
receiver and reaches the same later Board-runtime `LIB_STATUS_UNSUPPORTED`
boundary. That result is a transfer, not a guessed Sound repair or a
gameplay/release claim; external staging is empty. M1 T7 remains open for an
independently admitted receiver packet.

## M1 T7 S40 Closure

S40 removes the unused COP upload-table admission mirror and accepts recognised
commands through the pre-existing classifier and deferred-operation path.  It
also adds the two missing members of the already modelled angle-from-vector
family.  Existing Board smoke now proves no-upload admission, pending-command
rejection and unsupported-command rejection; the full MyRaidenII unit label
passes on x64 and x86.

The selected set passes the former COP boundary and a later angle receiver.
The full bounded qualification then exposes a deterministic Sound Z80 indexed
receiver, which is outside S40's COP-only stop boundary.  It transfers to S41;
no Sound behavior is guessed or changed by S40.  See the
[evidence record](../etc/evidence/t7-s40-cop-command-admission.md).

## M1 T7 S41 Closure

S41 corrects the finite Sound Z80 DD/FD indexed-prefix receiver through its
sole existing executor.  Direct IX/IY high/low forms, prefix-ignored forms,
indexed-memory semantics and self-pair addition are covered by the existing
ROM-free Sound smoke; no second decoder, Sound bus path, public contract or
Shared component was added.  Complete MyRaidenII units pass 12/12 on both
widths.

The selected-set Coin/Start probe now crosses the former Sound stop on both
widths and reaches the same later Sound receiver after 25,416,482 instructions.
Its external staging was removed.  The exact finite model, evidence grade and
verification boundary are retained in the
[S41 evidence](../etc/evidence/t7-s41-sound-indexed-prefix.md).  S42 receives
only that separate Sound receiver; S41 makes no gameplay or release claim.

## M1 T7 S38 Closure

S38 establishes, without retaining guest payload, that the S37 finite
sprite-protection source trigger is active in the selected owner ROM: both
widths service 38,400 requests, accepting 37,597 and rejecting 803 during the
same bounded 20,000,000-instruction vblank Coin/Start diagnostic.  The new
observation is Board-local, resettable and copied; it changes no emulation
semantics or Shared/public contract.  The existing Board smoke and both-width
MyRaidenII units pass.  See the
[evidence record](../etc/evidence/t7-s38-sprite-protection-reachability.md).

This closes the reachability question only.  T7/M1 remains open for the
finite output-semantic and gameplay/release receivers; no title, sprite
fidelity or playability claim follows.

## M1 T7 S39 Closure

S39 extends only the bounded selected-set Probe ceiling from 20,000,000 to
100,000,000 instructions.  It establishes a deterministic new finite stop on
both host widths: the existing COP command classifier reports command `0x3bb0`
after 24,517,538 instructions.  No Board, CPU, Video, Sound or Product
behavior is changed.  The bounded diagnostic and its exact non-payload result
are retained in the [S39 evidence](../etc/evidence/t7-s39-extended-startup-receiver.md).

T7 remains open.  A later admitted COP packet must establish `0x3bb0`'s own
bounded semantics before changing production behavior; S39 does not infer them.

## Archived Packet — M1 T7 S37

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S36; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation, authorized external-emulator behavior as L2 where primary board material is absent, and explicitly directed progress without repeated approval requests for non-degrading in-scope work. This packet consumes one finite local Board gap; it does not import external source or data. |
| Objective | Implement the existing Sprite-protection source-trigger endpoint as one bounded Board-local L2 object-culling/write mechanism, rather than leaving its established configuration/output latches disconnected. |
| Non-goals | No Shared/API change; no MAME/source/table/ROM import; no sprite decryption rewrite; no new renderer, queue, thread, host route, guest-state mirror, generic COP framework, or claim of physical protection accuracy, title, gameplay or release. |
| Reference Baseline | S29/S30 established the exact Board-local register directions for source segment, offset, destination, X/Y/max-X and source trigger/output. S33--S36 prove Video and input owners are active yet do not prove the disconnected trigger changes object state. The inspected L2 reference describes a finite trigger that derives a source address from the existing segment/source latches, evaluates one descriptor against the existing bounds, and conditionally emits a compact object record while advancing the existing destination. |
| Candidate Proposal | Extend only the existing Board Sprite-protection latch write owner. A completed write to the existing source-trigger pair sets one private pending bit. The existing `board_advance()` safe point consumes that bit once through the already-public Core DMA memory cycle: it obtains one descriptor, applies an independently written L2 bounds/flag decision using the already owned latches, writes an accepted compact record, advances only the existing destination, and preserves every existing access direction. The bit is necessary because a memory-provider callback runs inside the active CPU transaction and may not nest a DMA transaction; it is not a second queue or new execution path. Invalid memory/service failure reports through the existing Core fault path and does not advance destination. |
| Files And ABI Surface | `src/myraidenii/core/board.c`, existing `test/myraidenii/unit/core/board_bus_smoke.c`, Current, one evidence record/index and relevant manifest only. One private Board pending bit is added to bridge the existing CPU callback to the existing Board safe point. No public header, Shared, product, machine, assets, ROM or media change. Estimated production +55..120/-0..20; test +85..210/-0..30; documents +45..100/-0..15. |
| Applicable Rules | MyRaidenII guide; Architecture/Coding/UI/source policy; shared Execution/Architecture/Coding/Documentation rules; M1 T7 proposal. External facts are L2 only: independently implement the finite behavior and record exact inspected reference identity; no code/text/table transliteration. |
| Verification | Extend the existing Board executable with synthetic descriptor/bounds/byte-lane/reset and memory-failure cases through the real mapped trigger. Build and run affected MyRaidenII Core unit target x64/x86, then the MyRaidenII unit label x64/x86, manifests/documentation/whitespace gates. Run one bounded owner-ROM Probe per width only if the repaired path is observed without retaining raw payload; otherwise record its absence, do not widen scope. |
| Expected Markers | The trigger is no longer a passive latch: its next existing Board safe point consumes one request; accepted descriptors write exactly one compact result and advance destination once; rejected descriptors leave destination/output unchanged; failures do not partially advance. Existing endpoint access restrictions, reset and unrelated sprite/Video routes remain intact. |
| Asset Needs | Existing owner ROM archive is read-only and used only through the existing bounded Probe wrapper. Temporary staging/logs remain external and are removed after each completed run. |
| Reporting Requirements | Record exact L2 facts, local model boundary, source-grade limit, accepted/rejected/failure matrix, x64/x86 result, actual diff, retained/deleted paths and any real-set observation without protected payload. Do not describe a passing synthetic model as gameplay qualification. |
| Stop Conditions | Need for a source/table import, undocumented new register, raw guest payload, decryption change, new Shared/public contract, ambiguous multi-object iteration, a non-finite behavior, nondeterminism, or a failure that cannot remain atomic stops and transfers the gap. |
| Exit Criteria | One Board-owned trigger model and one production access path exist; complete synthetic matrix passes on both widths; affected units and gates pass; any permitted bounded probe is clean; actual diff review finds no duplicate path; evidence and a complete pushed P are ready for coordinator acceptance. |
| Original Owner Request | Continue MyRaidenII implementation efficiently toward running Raiden II, using external emulator behavior as L2 when direct primary material is unavailable, without importing external implementation. |
| Similar-Issue Sweep | Both byte lanes and word writes; partial latch writes; pending coalescence/reset; source-address arithmetic; signed bounds; accepted/rejected descriptors; destination/output alias; advance overflow; DMA read/write failure atomicity; reset; existing CRTC/sprite routes; no outer dependency. |

## M1 T7 S37 Closure

S37 is closed after actual-change review of the finite Board-only trigger
implementation.  The source-trigger latch now defers one descriptor service to
the existing Board safe point; it does not nest a Core transaction inside the
CPU's mapped write callback.  The source/test delta is restricted to the
MyRaidenII Board and its existing Board smoke; there is no Shared/public ABI,
machine/product, ROM/media, artifact or external-source change.

The accepted/rejected/failure matrix passes through the real mapped endpoints
on both widths.  The affected MyRaidenII unit label passes 12/12 on x64 and
x86.  One bounded 20,000,000-instruction owner-ROM vblank Coin/Start probe per
width completes identically without CPU/COP/control fault and retains no media
payload; its result is recorded in the
[evidence record](../etc/evidence/t7-s37-sprite-protection-trigger.md).
This is an L2 finite behavior model, not a claim of protection accuracy,
playability, rendering fidelity, desktop behavior or release qualification.
T7/M1 stays open for its remaining required qualification work.

## Archived Packet — M1 T7 S36

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S35; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation, permits bounded owner-ROM probes and external-emulator behavior as L2, and has not authorized a guessed Board/COP/Video/Sound repair. |
| Objective | Determine whether the existing V30/Sound input reads occur while the already delivered Coin and Start pulses are actually asserted, rather than only elsewhere in the bounded run. |
| Non-goals | No input behavior change, value/history capture, guest-state inspection, ROM/PAL/source import, renderer, state mirror, Shared/API change, timer, automation, gameplay/release claim or hardware repair. |
| Reference Baseline | S35 proves actual main V30 and Sound input reads occur during both no-input and vblank-aligned runs, but its whole-run aggregate does not locate them relative to the named Coin/Start pulse windows. |
| Candidate Proposal | In the existing selected-set Probe only, snapshot the existing copied Board input aggregate immediately before each press and immediately before the corresponding release, then print the monotonic read-count delta for each named pulse window. |
| Files And ABI Surface | Existing selected-set Probe, Current, one evidence record/index. No production code, public interface, state, build path, external asset or Shared change. Estimated source +18..42/-0..8; documents +35..80/-0..12. |
| Applicable Rules | MyRaidenII guide, Architecture/Coding/UI, source policy, shared Execution/Architecture/Coding/Documentation rules and T7 qualification proposal. Selected-set output remains L2. |
| Verification | Build the existing Probe x64/x86; run one vblank-aligned 20,000,000-instruction sequence per width through the existing owner-ROM wrapper; compare window counts and existing neutral summary; run the affected MyRaidenII unit label, documentation governance and whitespace checks. |
| Expected Markers | Each pulse has an explicit before/after counter pair. A positive Player/System/Coin delta locates actual reads in the asserted interval; a zero delta identifies a timing/sampling boundary. Neither result proves accepted credit, title, gameplay, graphics or sound fidelity. |
| Asset Needs | Read-only owner archive through the existing wrapper only; temporary external staging/logs are removed after completed runs. |
| Reporting Requirements | Exact dual-width window-count matrix, preserved neutral frame summary, source-grade limit, actual diff and next receiver; no raw input or guest payload. |
| Stop Conditions | Need for input values/history, raw guest state, a new input route, guessed repair, Shared API, unbounded run, nondeterminism or staging failure stops and records the gap. |
| Exit Criteria | Existing aggregate only is reused, both asserted windows are reported on both widths, affected tests/checks pass, staging is empty, evidence is reviewed and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII implementation efficiently toward real Raiden II execution without copying external implementation. |
| Similar-Issue Sweep | Counter monotonicity, press/release ordering, input-mode exclusivity, all four input registers, reset, getter failure, unchanged legacy modes, Probe-only output and staging cleanup. |

## M1 T7 S36 Closure

S36 is closed after actual-change review accepts P1 `db471affd`.  It adds only
Probe-local before/after snapshots of S35's existing copied input aggregate;
there is no production, public-interface, Shared, input-delivery or hardware
model change.  The 20,000,000-instruction vblank sequence agrees exactly on
x64 and x86: during Coin vblanks 300--330, the counters advance
`0/28/56/98` (DIP/Player/System/Coin); during Start vblanks 360--390, they
advance `0/30/60/98`.  All four edges still deliver once and the neutral final
frame digest/nonblack remains `ccad0e0867e39b9c` / 74,865.

The [evidence record](../etc/evidence/t7-s36-input-window-observation.md)
records the exact L2 scope and result.  The affected 12/12 MyRaidenII units,
Probe builds on both stable Ninja trees, documentation governance and
whitespace checks pass; owner-ROM staging is empty.  T7/M1 remains open.  A
future receiver must establish one finite non-payload game-state or
Board-semantic discrepancy before changing a device model.  S36 makes no
gameplay, desktop/RDP or release claim.

## Archived Packet — M1 T7 S55

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S54; one session performs coordinator and executor roles. |
| Admission And Approval | The owner approved the Shared X86 Core route-failure observer after review of the minimal public contract. |
| Objective | Let a composition-owned memory route observe a selected provider's terminal query/read/write failure, then let MyRaidenII classify the Board/COP owner without retaining raw guest fields in the external-ROM probe. |
| Non-goals | No second bus, route, CPU decoder, timer, thread, ROM/media import, address-map widening, exception suppression, runtime workaround, desktop/gameplay/release claim or raw trace/output retention. |
| Reference Baseline | S53 has a finite but unclassified Core terminal because Core alone knows which selected provider returns terminal failure. S54 removes unsafe raw probe formatting. |
| Candidate Proposal | Add an optional trailing failure observer to the existing route contract. Core saves it with each provider and calls it only for an already selected provider's non-OK/non-UNSUPPORTED query/read/write result. Board and COP routes record separate resettable category/status/access aggregates, preserving COP's existing detailed failure owner. |
| Files And ABI Surface | Shared `src/test/x86-core` memory route interface/implementation/tests; MyRaidenII Core Board/COP and its existing Board/probe tests; Current, evidence/index. Expected Shared +45..100/-5..20, MyRaidenII source +40..100/-10..25, tests +75..180/-10..30, documents +45..110. Existing positional route initializers may receive explicit trailing `LIB_NULL` solely to preserve strict-warning builds. |
| Applicable Rules | MyRaidenII guide/architecture/coding/source policy; Shared execution/architecture/coding/documentation rules. Long build/test/probe work is background-only. |
| Verification | Core focused route observer units, MyRaidenII Board units and complete MyRaidenII unit labels on x64/x86; one bounded wrapper run per width only after local tests pass; documentation, dependency and whitespace checks. |
| Expected Markers | `UNSUPPORTED` remains silent/fallthrough; selected terminal query/read/write failure notifies exactly once with existing status; Board/COP report source-safe category only; no raw address or payload is emitted. |
| Asset Needs | Existing external owner archive is read-only through the registered wrapper; staging remains external and is removed after each run. |
| Reporting Requirements | Record interface/consumer change, actual diff, width results, safe category, cleanup and unexecuted desktop/gameplay/audio checks. Do not retain raw guest fields, protected bytes or third-party source. |
| Stop Conditions | A required callback changes route semantics, an observer is invoked on decline/fallback, a consumer needs raw output, an unrelated Shared consumer regresses, or runs diverge by width; stop at that boundary. |
| Exit Criteria | One Core-owned observer contract handles all selected terminal query/read/write failures; MyRaidenII Board/COP use it at their existing owners; focused/full units pass on both widths; one bounded safe-output probe per width is clean and classified; evidence/index/current are complete and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII under governance with a clean single-owner diagnostic path rather than App-local bus wrappers. |
| Similar-Issue Sweep | Raw/reset/standard/replacement/fallback provider selection, query/read/write terminal and decline results, direct inspection/reset fetch, all route initializer consumers, Board fallback/COP local observations and probe output contract. |

## M1 T7 S55 Closure

S55 adds the one approved trailing X86 Core memory-route failure observer.
It is invoked only after a selected provider reports a terminal query, read or
write result; `LIB_STATUS_UNSUPPORTED` remains a silent decline.  The
speculative cache eligibility query is deliberately not observable because it
does not propagate a terminal bus result.  Board and COP retain separate safe
first-failure aggregates, so the existing detailed COP diagnostic is unchanged.

Focused and complete repository-only verification passed on x64 and x86:
the MyRaidenII unit set completed 11 executables per width, and the complete
X86 Core suite completed 183 executables per width.  One registered bounded
owner-ROM run per width produced the same safe classification: a selected COP
provider terminal while the Board aggregate remained clear.  Wrapper staging
was empty after each run.  The result selects a future COP-owned receiver only;
it does not prove boot, title-screen, gameplay, graphics, audio or release
readiness.  S55 is closed; M1 T7 remains open.

## M1 T7 S56 — COP provider-role classification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S55; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII M1 implementation and automatic bounded S progression. S55 establishes one matching dual-width COP provider terminal but intentionally withholds raw guest location. |
| Objective | Extend the existing safe COP provider-failure aggregate with its bounded local COP range role, so the selected-set probe can name a logical receiver without retaining a guest address, byte, trace or payload. |
| Non-goals | No Shared change, second bus/route, map widening, generic read success, CPU decoder, timer, thread, ROM/media import, raw output, gameplay/release claim or device repair. |
| Reference Baseline | S55 records an identical x64/x86 selected COP-provider terminal; `myraidenii_core_cop_read()` and `myraidenii_core_cop_write()` both have several local terminal categories, so status and direction alone cannot select an owner-valid receiver. |
| Candidate Proposal | In the existing COP failure observer, map the Core-supplied physical span through the existing private range lookup and retain only a public bounded range-kind enum plus access/status. Board continues forwarding the existing COP aggregate. No address or range offset enters the public structure or probe. |
| Files And ABI Surface | MyRaidenII `core/cop.[ch]`, Board forwarding header/source only if its existing getter needs the enlarged copied observation, existing Board smoke and selected-set probe, Current/evidence/index and manifests as required. Estimated source +20..55/-0..10, tests +30..85/-0..15, documents +40..95. |
| Applicable Rules | MyRaidenII guide/architecture/coding/source policy; Shared execution/architecture/coding/documentation rules. Long build/test/probe work is background-only. COP remains the sole range/role owner; Core only reports selected terminal provider results. |
| Verification | Static complete range/read-failure inventory; focused COP/Board x64/x86 units; complete MyRaidenII unit labels on x64/x86; one registered bounded safe-output wrapper run per width after local proof; manifests, documentation governance and whitespace. |
| Expected Markers | Every copied kind corresponds to one existing COP role; unrecognised observer span is an explicit none/unknown category rather than a synthetic address; both external runs either agree on one safe role or stop on an explicit divergent/unknown result. |
| Asset Needs | Existing owner archive is read-only through the registered wrapper. Wrapper staging stays external and is removed after each run. |
| Reporting Requirements | Record only range-role category, access/status, width agreement and cleanup. Do not record raw physical/linear address, instruction, register, byte, trace, ROM/media or third-party source. |
| Stop Conditions | A meaningful receiver would require raw range offset, a new Shared contract, an external map inference, a generic success fallback, divergent widths or retained staging stops this S and transfers the boundary. |
| Exit Criteria | The existing COP observer reports a safe complete range-role category; local and full units pass on both widths; each bounded external run is cleaned/classified; evidence/index/current are complete and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII under governance, resolve the real owner by bounded evidence and do not patch the first observed external failure. |
| Similar-Issue Sweep | All COP ranges, read/query outcomes, observer reset/first-failure behavior, Board forwarding, probe output format and synthetic unsupported/terminal paths. |

## M1 T7 S56 Closure

S56 promotes the existing COP range-role vocabulary as the one safe
selected-provider category.  The Core-supplied physical span remains local to
the COP callback and is never copied into Board state, the probe or evidence.
The Board smoke proves distinct configuration and unmodelled-register failures
retain their own role, access and status through the actual installed route.

The complete MyRaidenII unit set passed on both widths (11 executables per
width).  One registered bounded owner-ROM wrapper run per width reports the
same `command` role; x86 additionally establishes write plus
`LIB_STATUS_INVALID_STATE`.  Staging was empty after each run.  This is only a
safe owner transfer: it does not establish a command value, make rejected
commands succeed, or prove boot, gameplay, audio, graphics or release
readiness.  S56 is closed; M1 T7 remains open for a separately bounded COP
command-admission audit.

## M1 T7 S57 — COP command-admission classification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S56; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII M1 implementation and automatic bounded S progression. S56 establishes the same dual-width COP command-role terminal and transfers only its local admission classification. |
| Objective | Classify an already rejected COP command write as pending-conflict, invalid request shape or unsupported command without copying command value, address, guest bytes or external-source data. |
| Non-goals | No command behavior change, generic success fallback, second command path, map widening, Shared change, CPU/timer/thread change, external source import, ROM/media retention, gameplay/release claim or raw diagnostic output. |
| Reference Baseline | `myraidenii_core_cop_write()` rejects command writes only when an existing command is pending, the width/alignment is invalid, or the local classifier returns unsupported. S56 proves a selected command-role terminal but intentionally does not identify which existing admission branch owns it. |
| Candidate Proposal | Add one resettable, COP-owned safe command-admission enum to the existing provider-failure observation. Set it only immediately before the three existing command returns. Preserve range role/access/status and all existing detailed failure behavior; probe prints only the category. |
| Files And ABI Surface | MyRaidenII `core/cop.[ch]`, existing Board/probe tests, Current/evidence/index. Estimated source +15..45/-0..10, tests +35..95/-0..15, documents +40..95. No Shared/public cross-product interface or manifest change expected. |
| Applicable Rules | MyRaidenII guide/architecture/coding/source policy; Shared execution/architecture/coding/documentation rules. The COP write owner remains the sole command admission path. Long build/test/probe work is background-only. |
| Verification | Complete local command-branch inventory; synthetic Board tests for all three existing rejects and reset; focused x64/x86 Board units; complete MyRaidenII unit labels on x64/x86; one safe registered wrapper run per width after local proof; staging, documentation and whitespace checks. |
| Expected Markers | Every category maps to exactly one existing rejection branch; no command value enters copied state or output; no rejected request becomes successful; both external widths agree on one safe existing admission category or S stops. |
| Asset Needs | Existing external owner archive is read-only through the registered wrapper. Staging remains external and is removed by that wrapper. |
| Reporting Requirements | Record only the command admission category, range role, access/status, width agreement and cleanup. Never record command word, address, instruction, bytes, trace, ROM/media or third-party implementation data. |
| Stop Conditions | An observed condition is outside the three existing branches, needs a command value or external map inference, widths diverge, staging remains, or a proposed repair would accept a currently rejected path; stop and transfer. |
| Exit Criteria | The COP command owner reports one complete safe admission category; all required local/full units and two bounded wrapper runs pass/clean; evidence/index/current are complete and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII by bounded owner-valid families, not by guessing an external command or bypassing protection. |
| Similar-Issue Sweep | Command query/read/write, pending state, width/alignment, classifier rejection, reset, detailed failure observation, provider aggregate, Board forwarding and probe formatting. |

## M1 T7 S57 Closure

S57 adds a resettable safe admission category to the existing COP provider
aggregate.  It distinguishes only the existing pending, invalid-request and
unsupported command-write returns, with no behavior or command set change.
The Board smoke proves all three categories through the production route.

The complete MyRaidenII unit set passed on x64 and x86 (11 executables per
width).  One registered bounded owner-ROM wrapper run per width reports the
same `unsupported` command-admission category, and staging was empty after
each run.  This selects a future local unsupported-command-family inventory;
it does not identify an external command value, add a command, prove boot or
gameplay, or establish a release.  S57 is closed; M1 T7 remains open.

## Archived Packet — M1 T7 S58

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S57; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII M1 implementation and automatic bounded S progression. S57 establishes that both widths reach the existing unsupported COP command-admission branch. |
| Objective | Audit the complete local COP command classifier, implementation owners, tests and recorded residual contracts to determine which unsupported command families have a complete source-policy-compliant implementation contract and which must remain explicitly rejected. |
| Non-goals | No guessed command implementation, generic success fallback, ROM/media retention, raw command/address/trace output, external-source import, map widening, Shared change, CPU workaround, release artifact, gameplay or release claim. |
| Reference Baseline | S57 reports the same safe `unsupported` command-admission category on both widths. The local classifier owns all supported command admission; S20/S29 record residual command evidence limits. |
| Candidate Proposal | Build a complete family ledger from the sole local classifier, its one advance dispatcher, existing Board tests and prior evidence. Select a receiver only if its input, output, reset, failure-prefix and publication contract are complete; otherwise retain the existing rejection and document the missing evidence. |
| Files And ABI Surface | Current, one evidence record/index and any directly required task/proposal references. No production/test/build/manifest/public interface/Shared/artifact/media change is planned. Estimated documents +55..130/-0..20. |
| Applicable Rules | MyRaidenII guide/architecture/coding/source policy; Shared execution/architecture/coding/documentation rules. The classifier and pending-operation advance path remain the only command owners. |
| Verification | Static complete-family inventory; cross-check each classifier family against its one executor and existing Board coverage; inspect S20/S29 residual contracts; run documentation governance and whitespace checks. No ROM run is required or claimed. |
| Expected Markers | Every local supported family has one owner and evidence status; every unsupported family is either a separately admissible receiver or a named continued rejection. No external command identity is inferred from S57. |
| Asset Needs | None. |
| Reporting Requirements | Record only command-family names, owner disposition and evidence status. Do not retain command words, addresses, instruction bytes, traces, ROM/media data or third-party implementation material. |
| Stop Conditions | Any selection requires raw external command data, copied reference behavior, an incomplete operand/output/reset/failure contract, a Shared/public change or a second command path; stop selection and retain the existing rejection. |
| Exit Criteria | A complete family ledger is indexed, all unsupported families have an explicit disposition, documentation/whitespace checks pass, and any implementation receiver is bounded without changing the current command contract. |
| Original Owner Request | Continue MyRaidenII by complete owner-valid work, not first-observed opcode patching or guessed ROM behavior. |
| Similar-Issue Sweep | Classifier, pending admission, advance dispatch, all existing COP command tests, S20 residual ledger, S29 unresolved boundary, reset and failure observation. |

## M1 T7 S58 Closure

The complete static inventory confirms that all admitted COP command families
have one classifier/advance owner and existing Board-family coverage. The
remaining historical forms lack the complete contract needed for admission,
and S57's source-policy-safe external category cannot identify one without
retaining prohibited data. The existing unsupported result therefore remains
correct. No source/test/build/public interface/artifact/media file changed.
S58 is closed; M1 T7 remains open for separately evidenced hardware or runtime
receivers.

## Archived Packet — M1 T7 S59

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S58; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized M1 implementation using independently written L2 behavior derived from approved external-emulator inspection. S58 confirms that no unknown command may be accepted generically. |
| Objective | Complete the finite COP aliases whose behavior is expressible by the existing update and numeric executors, without adding a command path, table, device, or ROM-derived input. |
| Non-goals | No COPX attachment, unresolved historical command admission, collision-mirror alias, generic command fallback, external code/table import, Shared change, new public interface, new thread/queue, ROM/media retention, gameplay or release claim. |
| Reference Baseline | The local classifier/advance pair supports complete update and numeric families. The inspected external L2 implementation identifies selected aliases as the same arithmetic/coordinate behaviors, while a separate collision-mirror alias requires state not present in the local collision contract and is excluded. |
| Candidate Proposal | Add only the aliases that reuse existing local algorithms: one subtractive update form; a vector-angle result-store form; and two distance result-publication variants. Parameterize the existing local decision points by command bits/identity rather than create handlers. |
| Files And ABI Surface | MyRaidenII `core/cop.c`, existing Board smoke, Current/evidence/index. Estimated production +15..45/-0..12, tests +40..115/-0..20, documents +50..115. No header, Shared, public ABI, build, manifest, artifact or media change. |
| Applicable Rules | MyRaidenII architecture/coding/source policy; Shared execution/architecture/coding/documentation rules. External GPL material is L2 behavior/layout evidence only; no source, table, literal implementation or license-bearing material is copied. |
| Verification | Extend existing update/numeric Board cases through the installed CPU/Board route, preserving existing failure cases; focused Board x64/x86 units; complete MyRaidenII unit labels x64/x86 in background; source/diff/whitespace/documentation checks. No owner-ROM run is claimed unless the local batch passes and needs one new bounded diagnostic. |
| Expected Markers | All added aliases use the sole classifier and advance dispatcher; each retains checked-memory failure behavior, reset/pending semantics and existing result publication; excluded collision aliases remain rejected. |
| Asset Needs | None. |
| Reporting Requirements | Record only alias-family behavior and L2 source identity, not raw external source, tables, ROM/media content, traces or selected-program command values. |
| Stop Conditions | Any alias needs new state outside its existing owner, a copied external table/algorithm, ambiguous result/status/reset/failure behavior, Shared change or an external command identity; stop that alias and retain explicit refusal. |
| Exit Criteria | Each admitted alias is covered in existing Board tests through production routing; both focused and full unit labels pass on both widths; evidence/index/current document L2 limits and exclusions; reviewed P is pushed. |
| Original Owner Request | Continue MyRaidenII toward its real target by completing bounded owner-valid behavior rather than stopping at a safe diagnostic. |
| Similar-Issue Sweep | All classifier cases, advance dispatch, update/numeric command decisions, result/status publication, pending/reset/failure handling and collision aliases. |

## M1 T7 S59 Closure

S59 admits only four aliases that reuse the existing update and numeric
executors.  The L2 comparison is pinned in the accompanying evidence without
copying external source, tables or protected media data.  Collision-mirror and
historical unresolved forms remain explicit refusals because their required
state or complete contract is absent.  The existing Board smoke passed for the
new paths on x64 and x86, followed by all 11 repository-only MyRaidenII unit
executables on each width.  No owner-ROM run, gameplay or release result is
claimed.  T7 remains open for its separately scoped runtime work.

## Archived Packet — M1 T7 S60

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S59; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation, external assets remain outside the repository, and long work must use persistent background sessions. |
| Objective | Re-run the existing bounded selected-set startup diagnostic after S59, once per supported width, to select the next owner-valid receiver from an actual finite result. |
| Non-goals | No production, Shared, test, build, public-interface, artifact, ROM/media, renderer, desktop, audio, gameplay or release change; no raw guest trace, address, opcode, register, payload or protected output retention. |
| Reference Baseline | S59 adds only aliases already owned by the update/numeric executors and proves repository-only units. The previous selected-set receiver stopped at a safe unsupported command-admission category. |
| Candidate Proposal | Rebuild the existing opt-in probe in each stable Ninja tree. Run its existing archive-verifying wrapper once per width with its established vblank-aligned Coin/Start sequence and fixed maximum instruction budget. Record only width, finite terminal class, wrapper/staging disposition and next bounded owner. |
| Files And ABI Surface | Current, one evidence record/index only unless a separate receiver is selected. No source/test/build/manifest/public interface/artifact/media file change. |
| Applicable Rules | MyRaidenII source policy, architecture/coding and Shared execution/documentation rules. Every long command uses a persistent PTY session; staged external files are wrapper-owned and removed. |
| Verification | Build existing probe targets x64/x86. Execute one bounded wrapper run per width, verify staging root has no generated child afterward, then run documentation governance and whitespace checks. |
| Expected Markers | Both widths either report one safe finite terminal category or stop on an explicit wrapper failure; no diagnostic output persists protected fields. |
| Asset Needs | Read-only `O:\assets\raidenii\raiden2.zip`, verified by the existing inventory; transient staging only below `O:\assets\raidenii\myraidenii-diagnostics\`. |
| Reporting Requirements | Record only neutral category, width, budget, staging cleanup and unexecuted desktop/gameplay/release validation. Do not retain raw guest or asset data. |
| Stop Conditions | Missing/changed asset inventory, inconsistent widths, non-finite process, retained staging, unsafe output or a terminal without one current owner stops selection without speculative repair. |
| Exit Criteria | One bounded background run per width completes with cleanup verified, evidence/index/current are updated, documentation/whitespace pass and a reviewed P is pushed. |
| Original Owner Request | Continue toward real execution using external behavior as L2 when necessary, without importing third-party code or protected media. |
| Similar-Issue Sweep | Existing wrapper verification/cleanup, S59-owned aliases, terminal owner categories, selected-set input schedule and source-policy-safe output. |

## M1 T7 S60 Closure

The existing selected-set wrapper rebuilt and ran once per width in persistent
background sessions after S59.  Both executions reached the fixed budget with
the same safe completion category and no new unsupported admission or provider
failure category.  The wrapper removed its generated external staging child;
the diagnostics root is clean.  This establishes continued bounded execution
only, not a desktop, audio, gameplay, timing-fidelity or release result.  No
production, test, Shared, asset or artifact file changed.  T7 remains open for
a separately admitted qualification question.

## Archived Packet — M1 T7 S61

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S60; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation under the existing source policy and requires long operations to use persistent background sessions. |
| Objective | Qualify the existing Product→Machine→Core composition launch with the reviewed external selected set once per supported width. |
| Non-goals | No release deployment, product/UI behavior change, Shared change, asset/media commit, gameplay/title/audio claim, raw guest output retention, extra lifecycle route, manual UI interaction or compatibility fallback. |
| Reference Baseline | S60 proves the selected Board/Machine path reaches its bounded budget in both widths. The existing wrapper can generate a temporary adjacent INI, launch the actual Product and terminate its owned process after a fixed observation period. |
| Candidate Proposal | Build the existing Product executable in each stable Ninja tree. Invoke the current archive-verifying wrapper once per width in Product mode, with its existing window configuration and bounded observation. Record only launch disposition, width and staging cleanup. |
| Files And ABI Surface | Current, one evidence record/index only unless a real launch failure identifies one existing owner. No production/test/build/manifest/public interface/artifact/media change. |
| Applicable Rules | MyRaidenII product/UI/source policy and Shared execution/documentation rules. External stages remain wrapper-owned; each observed process runs under a persistent background PTY session. |
| Verification | Build Product x64/x86; one Product-mode wrapper run per width; verify generated staging children are absent afterward; documentation governance and whitespace checks. |
| Expected Markers | Each process remains alive for its bounded observation or returns an explicit wrapper failure; no unowned process or external staging remains. |
| Asset Needs | Read-only `O:\assets\raidenii\raiden2.zip`, verified by the existing inventory; temporary staging only below `O:\assets\raidenii\myraidenii-diagnostics\`. |
| Reporting Requirements | Record only width, bounded launch result, cleanup and unexecuted interactive desktop/gameplay/audio validation. Do not retain raw guest/media data, screenshots or external implementation. |
| Stop Conditions | Build failure, asset mismatch, early Product exit, wrapper/staging failure, divergent width result, unowned child process or any need to alter UI/control behavior stops selection without speculative repair. |
| Exit Criteria | Both Product executables build, one bounded wrapper observation per width completes with cleanup verified, evidence/index/current are updated, checks pass and a reviewed P is pushed. |
| Original Owner Request | Continue toward a real MyRaidenII executable using existing composition and external assets under explicit governance. |
| Similar-Issue Sweep | Product configuration load, adjacent INI/media resolution, composition startup, UI/session ownership, process exit/cleanup and width parity. |

## M1 T7 S61 Closure

The existing Product executables built in the stable x64 and x86 Ninja trees.
One wrapper-owned Product-mode launch per width remained alive for its complete
bounded observation period and then cleaned up normally.  The external
diagnostics root is empty and no Product child process remains.  This proves
composition startup only; it does not claim interactive desktop, controls,
graphics, audio, gameplay or release readiness.  No production, test, Shared,
asset or artifact file changed.  T7 remains open for a separately admitted
user-visible qualification.

## Archived Packet — M1 T7 S62

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S61; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation using external emulators only as L2 behavior evidence and preserving source-policy boundaries. |
| Objective | Audit the complete local Board Sound-to-PCM publication path against existing safe selected-set aggregates and identify one finite owner-valid receiver only if its contract is complete. |
| Non-goals | No source, test, Shared, API, asset, media, product UI, thread, queue, renderer, ROM/PAL import, raw guest trace or speculative sound implementation change. |
| Reference Baseline | S60 reaches the bounded selected-set budget without Sound unsupported/provider failure, while the existing safe aggregate does not establish an audible selected-set result. Machine audio bridge and Board Sound executors are already present. |
| Candidate Proposal | Trace local command transport, sound CPU execution, FM/ADPCM device state, Board PCM production, Machine drain and Lib enqueue contracts. Compare only L2 behavioral facts from pinned external references if primary material is absent. Classify each observed no-output condition as implemented, incomplete, not-yet-triggered or unprovable; select a repair only when one owner has complete semantics. |
| Files And ABI Surface | Current, one evidence record/index only. No production/test/build/manifest/public interface/artifact/media change. |
| Applicable Rules | MyRaidenII source policy, architecture/coding and Shared execution/documentation rules. No external source/table or protected data is copied. |
| Verification | Static local route audit, existing safe aggregate review, documentation governance and whitespace checks. No owner-ROM rerun unless a separately complete receiver requires it. |
| Expected Markers | One complete producer-to-consumer ownership map; each potential silence cause has an explicit disposition; any selected follow-up is finite and owned by one existing component. |
| Asset Needs | None for this static audit. |
| Reporting Requirements | Record only safe aggregate categories and source-grade limits; never retain raw guest bytes, commands, addresses, payload or external-source implementation. |
| Stop Conditions | Required behavior needs imported source/table, unbounded reverse engineering, a new Shared contract, no single owner or ambiguous selected-set trigger; record the boundary rather than manufacture sound. |
| Exit Criteria | Evidence/index/current document the complete local route and one next owner-valid receiver or explicit unprovable boundary; governance/whitespace checks pass and a reviewed P is pushed. |
| Original Owner Request | Continue toward genuine MyRaidenII execution without replacing evidence with a passing internal scaffold. |
| Similar-Issue Sweep | Board command lanes, Sound CPU scheduling/interrupts, YM/OKI control, PCM generation/copy/drop, Machine staging/drain, Lib accepted-prefix handling, reset/pause/stop and existing units. |

## M1 T7 S62 Closure

The static route audit confirms one Board-to-Lib PCM chain and existing
coverage for each owner; there is no evidence for a transport or Machine audio
repair. Existing safe selected-set aggregates establish device traffic but not
a selected program state that requests a playable voice. The next productive
receiver is the independently admitted COPX-D2 Board-contract research gate.
No production, test, Shared, asset or artifact file changed.

## Archived Packet — M1 T7 S63

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S62; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized L2 external-emulator research without source import and directed implementation to continue through complete owner-valid contracts. |
| Objective | Determine whether the existing COPX-D2 external image has a finite, independently implementable Board request/index/result contract sufficient for a later bounded receiver. |
| Non-goals | No image attachment, configuration key, Board route, generic lookup, source/table import, ROM/media commit, protected payload retention, Shared change, renderer/audio change, guessed game-state repair or release claim. |
| Reference Baseline | The audited image identity exists outside the repository, but Product/Machine/Board intentionally have no consumer. S62 confirms no safe audio repair is selected before a game-state dependency is understood. |
| Candidate Proposal | Reconcile current local ownership and the pinned L2 reference's semantic COPX behavior. Record only request shape, state owner, result publication, reset/failure expectations and uncertainty. Select a later receiver solely if every part is complete and independently implementable; otherwise retain the explicit absence. |
| Files And ABI Surface | Current, one evidence record/index only. No production/test/build/manifest/public interface/artifact/media change. |
| Applicable Rules | MyRaidenII source policy and architecture/coding; Shared documentation/execution rules. External code is behavior evidence only and must not be copied, transliterated or retained. |
| Verification | Static local route inventory, reference identity/license verification, source-policy review, documentation governance and whitespace checks. No owner-ROM run or production build is required for research-only work. |
| Expected Markers | One unambiguous disposition: complete finite receiver, or explicit unresolved boundary with named missing semantic facts. |
| Asset Needs | Read-only external research checkout only; no image staging or media access. |
| Reporting Requirements | Record source grade and exact reference identity without raw external code/table/image data; do not record guest command/address/payload/trace information. |
| Stop Conditions | Any contract depends on copied lookup data, raw asset inspection, unbounded reverse engineering, new Shared semantics, ambiguous ownership or unknown reset/failure behavior; stop and retain the gap. |
| Exit Criteria | Evidence/index/current document the complete contract or precise insufficiency, all checks pass and a reviewed P is pushed. |
| Original Owner Request | Implement MyRaidenII toward Raiden II execution using permitted L2 research but never substitute guessed support for a missing hardware contract. |
| Similar-Issue Sweep | Current unused image disposition, Product/Machine config boundary, Board/COP state, L2 reference ownership, image lifetime, request/result/reset/error semantics and source-policy constraints. |

## M1 T7 S63 Closure

The bounded L2 review confirms that the pinned external reference declares a
separate COPX image but does not expose a finite request, index, result,
reset or failure contract.  Local Product, Machine and Board correctly retain
no COPX consumer.  The explicit TODO remains the receiving boundary; neither
an inert loader nor a guessed lookup is admitted.  Documentation governance
and whitespace checks pass; no production, test, build, manifest, public
interface, artifact or media file changed.

## Archived Packet — M1 T7 S64

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S63; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation through complete owner-valid contracts and permits external-emulator behavior as L2 only. |
| Objective | Determine whether the existing sprite-flags latch has a finite, independently implementable blend/shadow contract sufficient for a later bounded Video receiver. |
| Non-goals | No renderer rewrite, palette/table import, ROM/media access, new graphics format, guessed blend fallback, Shared change, second compositor, artifact or release claim. |
| Reference Baseline | Board owns the two-byte sprite-flags latch and the Video compositor deliberately has no flag-dependent blend/shadow behavior. The current TODO records the missing fidelity contract. |
| Candidate Proposal | Reconcile the existing local sprite pipeline, prior L2 evidence and pinned external behavioral reference. Record only flag ownership, input classification, output-compositing rule, reset/failure expectations and uncertainty. Admit a later receiver only if every fact is complete and can be verified with synthetic non-ROM pixels. |
| Files And ABI Surface | Current, one evidence record/index only. No production/test/build/manifest/public interface/artifact/media change. |
| Applicable Rules | MyRaidenII source policy and architecture/coding; Shared execution/documentation rules. External source is behavior evidence only and is never copied, transliterated or retained. |
| Verification | Static local pipeline inventory, prior-evidence and reference-identity review, source-policy review, documentation governance and whitespace checks. No owner-ROM run or production build is required. |
| Expected Markers | One unambiguous disposition: complete finite blend receiver, or an explicit unresolved boundary with named missing semantic facts. |
| Asset Needs | Read-only external research checkout only; no image, palette or media staging. |
| Reporting Requirements | Record evidence grade and reference identity without raw external code/table/pixel data; do not record guest addresses, payloads, traces or protected media. |
| Stop Conditions | A contract depends on copied palette/table data, raw media inspection, unbounded reverse engineering, unknown blend priority, unknown reset/failure semantics or a Shared output change; stop and retain the gap. |
| Exit Criteria | Evidence/index/current document the complete contract or precise insufficiency, all documentation checks pass and a reviewed P is pushed. |
| Original Owner Request | Implement MyRaidenII toward Raiden II execution using permitted L2 research but never substitute guessed fidelity for a missing hardware contract. |
| Similar-Issue Sweep | Sprite flags, descriptor decode, palette lookup, compositor order, output publication, reset, failure handling and source-policy constraints. |

## M1 T7 S64 Closure

The review confirms that the current Board/Video split is already single-owned:
Board maps the latch, Video owns it and the one compositor owns ordinary
priority phases.  Existing L2 evidence deliberately does not establish a
flag-dependent blend/shadow rule, colour transformation, ordering or
reset/failure contract.  The TODO remains the receiving boundary; no guessed
visual behavior is added.  Documentation governance and whitespace checks
pass; no production, test, build, manifest, public interface, artifact or
media file changed.

## M1 T7 S65 — Residual COP L1 Compatibility Receiver

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S64; one session performs coordinator and executor roles. |
| Admission And Approval | The owner clarified that missing physical documentation is not an implementation blocker: original material is preferred, external emulator behavior is L2, and an explicit L1 model is allowed when neither exists. |
| Objective | Admit the three residual locally known COP command forms as one explicit L1 compatibility family that completes through the sole classifier/dispatcher without inventing registers, image lookups, result writes or a second command path. |
| Non-goals | No copied external algorithm/table/data, COPX attachment, generic unknown-command success, inferred command operands/results, Shared change, new public API, queue/thread, ROM/media import, gameplay or release claim. |
| Reference Baseline | Both inspected L2 implementations leave the same three residual forms unimplemented. The current local command admission instead stops selected startup at unsupported-command classification. |
| Candidate Proposal | Add a private residual command kind for exactly the pre-audited forms. Its one executor is an L1 completion no-op: it clears no existing state, publishes no result and succeeds only after normal pending-command admission. All other unknown commands remain rejected. |
| Files And ABI Surface | MyRaidenII `core/cop.c`, existing Board smoke and integration qualification evidence/current/index. No header, Shared/public ABI, asset or artifact interface change. Estimated production +12..35/-0..8, tests +25..90/-0..15, documents +45..110. |
| Applicable Rules | MyRaidenII architecture/coding/source policy and Shared execution/documentation rules. COP retains one classifier, one pending owner and one dispatcher. |
| Verification | Existing Board unit proves exact-admission, deferred completion, no state/result side effect, reset and unchanged unknown rejection. Build/run focused and complete MyRaidenII units on x64/x86; then run the existing bounded selected-set wrapper once per width in background and retain only safe aggregate outcome/cleanup. |
| Expected Markers | Exactly three named residual forms reach a single L1 executor; unsupported unknowns still fail; every successful completion preserves prior observable COP state; real-set qualification either advances or names the next safe existing boundary. |
| Asset Needs | Read-only owner archive through the existing external wrapper only; temporary stage stays below the existing diagnostics root and is removed by the wrapper. |
| Reporting Requirements | Record L1 limitation, complete command-family boundary, actual diff, dual-width proof, safe aggregate result and cleanup. Do not retain raw guest command/address/payload/trace data. |
| Stop Conditions | A form needs a non-empty state/result contract, an observed failure cannot be safely classified, a test shows state mutation, archive/inventory mismatch, inconsistent widths, retained stage or any Shared requirement stops and transfers the new boundary. |
| Exit Criteria | The finite residual family has one explicit L1 owner, focused/full units and one bounded two-width qualification pass with cleanup, evidence/index/current are updated and reviewed P is pushed. |
| Original Owner Request | Continue MyRaidenII toward a runnable emulator without treating unavailable physical documentation as a reason to stop; label L1/L2 limits honestly. |
| Similar-Issue Sweep | All current classifier fall-through forms, external L2 disposition, pending lifecycle, result/status preservation, reset, failure observation, generic unknown rejection and selected-set consumer behavior. |

## M1 T7 S65 Closure

S65 adds the three finite residual COP forms as one private L1 compatibility
family at the sole classifier and dispatcher. They retain normal deferred
admission and completion but introduce no result, register, memory-transfer
or lookup semantics; generic unknown forms remain rejected. The existing
Board smoke proves admission, pending rejection, no additional observable
state mutation, reset and unchanged unknown rejection. Focused tests and the
complete twelve-test MyRaidenII unit label pass on x64 and x86.

One bounded selected-set Coin/Start frame-sequence qualification per width
reaches the fixed 100,000,000-instruction budget with the same neutral
completion category and wrapper cleanup. This establishes only continued
bounded execution; true residual-command semantics remain explicitly tracked
as L1 debt. No Shared, public ABI, ROM/media, artifact or desktop claim
changes. S65 is closed with no active packet.

## M1 T7 S66 — Post-COP Product Launch Qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S65; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation without treating missing primary hardware material as a blocker. This packet verifies the real existing Product path after the COP receiver change. |
| Objective | Rebuild the current Product entry on x64 and x86, launch each through the existing verified external-asset wrapper, and establish bounded process survival plus wrapper cleanup. |
| Non-goals | No release publication, ROM/media commit, desktop screenshot, guest-state capture, input automation, audio/playability claim, source/API change, Shared change or second launch path. |
| Reference Baseline | S61 previously proved the one Product composition launch route. S65 changes only the private COP completion classifier, so this is a transitive Product regression qualification. |
| Candidate Proposal | Reuse the one current Product target and the wrapper's existing Product mode. Each host width runs once at its fixed observation period with the verified external archive, then wrapper-owned staging is checked empty. |
| Files And ABI Surface | Current, one evidence record and supporting index only. No production, test, build, public API, artifact or media file change. Estimated documents +30..70/-0..12. |
| Verification | Build existing Product target on both stable Ninja trees; invoke the wrapper once per width in persistent background sessions; verify normal wrapper exit, staging cleanup, documentation governance and whitespace. |
| Expected Markers | Both product processes remain alive for the bounded observation and are then wrapper-terminated; no claim is made about what was rendered or played. |
| Asset Needs | Read-only owner archive through the existing wrapper; temporary child only below the established external diagnostics root. |
| Reporting Requirements | Record widths, target identity, bounded survival and cleanup only. Do not retain guest payload, screenshots, raw traces, ROM data or third-party source. |
| Stop Conditions | Missing target, archive/inventory mismatch, early product exit, retained stage or inconsistent host results stops qualification and records the actual Product owner boundary. |
| Exit Criteria | One bounded Product launch per width completes with staging cleanup, evidence/index/current are updated and reviewed P is pushed. |
| Original Owner Request | Continue implementing MyRaidenII toward a usable Raiden II emulator without letting unavailable physical documentation stop ordinary bounded implementation and qualification work. |
| Similar-Issue Sweep | Existing Product target/entry, Machine composition, verified inventory wrapper, width-specific output identity, child cleanup and absence of a second Product launch route. |

## M1 T7 S66 Closure

S66 rebuilds the existing Product on both stable architecture trees and
launches the actual process once per width through the verified external-asset
wrapper. Both processes survive the fixed observation period; each wrapper
then terminates its owned process and removes its staging child. This confirms
the post-S65 Product/Machine/configuration route does not regress to an early
exit. It makes no rendered-output, input, audio, gameplay, desktop/RDP or
release-readiness claim. S66 is closed with no active packet.

## M1 T7 S67 — Bounded Product Surface Observation

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S66; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directs continued implementation without treating absent physical-hardware evidence as a blocker: original/manual facts remain L3, external emulator behavior may establish L2, and an explicit independently implemented L1 model is permitted when neither exists. |
| Objective | Observe the already qualified selected-set Product in its real Window surface during one bounded external-ROM launch, then classify the next missing receiver from actual visible/lifecycle behavior rather than inventing COPX-D2, PAL, blend, or input semantics. |
| Non-goals | No production/test/API/build/manifest/artifact/ROM/media change; no ROM disassembly, trace retention, protected screenshot retention, external-source import, PAL equation inference, copied table, guessed blend bit, or release/playability claim. |
| Reference Baseline | S65 admits the three residual COP forms as L1 compatibility completions; S66 proves each Product process survives a bounded launch. COPX-D2/PAL and sprite-blend semantics remain explicitly unowned by a complete L2/L3 contract. |
| Candidate Proposal | Reuse the existing selected-set Product wrapper with a bounded observation interval, inspect only the live Window surface and public Product state, then retain a neutral evidence summary and wrapper cleanup result. If the surface exposes a finite local receiver, admit that receiver next; otherwise select a constrained L1 model only after recording its owner and synthetic oracle. |
| Files And ABI Surface | Current and one evidence record/index only. Estimated documents +35..90/-0..15. |
| Applicable Rules | MyRaidenII Architecture, Coding, Execution, Documentation and source policy; long process work runs through the existing wrapper in a persistent terminal session. |
| Verification | Build is reused; start the existing x64 Product through the wrapper, inspect its Window while it is alive, verify wrapper cleanup, then run documentation governance and whitespace checks. No screenshot or protected payload is retained. |
| Expected Markers | A bounded observation records whether a Product Window appears and whether its surface is blank/active without asserting a title, accepted credit, audio, gameplay, visual fidelity or release readiness. |
| Asset Needs | Read-only verified external archive `O:\assets\raidenii\raiden2.zip`; wrapper-owned temporary staging only under `O:\assets\raidenii\myraidenii-diagnostics\`. |
| Reporting Requirements | Record only host width, product launch/surface category, bounded interval, cleanup and the next owner decision. Do not retain ROM bytes, addresses, instruction traces, screenshots or third-party source. |
| Stop Conditions | Archive/inventory mismatch, missing Product, no bounded Window observation path, retained staging, or any need to inspect protected payload stops selection without an invented repair. |
| Exit Criteria | One bounded live Product observation and cleanup are recorded; the next receiver is selected with an honest L1/L2/L3 grade, or a concrete no-observation limitation is retained without blocking unrelated work. |
| Similar-Issue Sweep | Distinguish Product launch/surface state from Board/COPX/PAL, sprite blend, sound, input and release claims; do not use a visible Window to silently close any of them. |

## M1 T7 S67 Closure

The bounded x64 Product process survives and cleans its wrapper-owned staging,
but has no discoverable Window because the standardized initial lifecycle is
`STOPPED` and the wrapper does not submit `start`.  The existing owner-ROM
Board probe separately establishes an active, changing 320-by-240 frame
surface through the same selected set.  Thus no PAL/COPX/renderer repair is
selected from a stopped Product's absent Window.  S67 changes only this
evidence/current record; no source, test, API, build, artifact or media file
changed.  The next receiver is controlled Product monitor/UI start
qualification, not automatic startup or a guessed hardware workaround.

## M1 T7 S68 — Evidence-Grade Admission Alignment

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S67; one session performs coordinator and executor roles. |
| Admission And Approval | The owner explicitly directs that absent physical-hardware evidence is not a blocker: L3 is original fact, external implementation behavior is L2, and a bounded explicit L1 model may proceed when neither exists. |
| Objective | Align MyRaidenII's goal, roadmap and existing COPX debt admission text with that approved evidence-grade policy. |
| Non-goals | No production/test/API/build/manifest/artifact/ROM/media change; no source import, derived lookup/table, automatic start, or claim that any existing L1 behavior is hardware-accurate. |
| Files And ABI Surface | Goal, roadmap, TODO and Current only. Estimated documents +12..30/-4..16. |
| Verification | Documentation-link, whitespace and actual-diff review. |
| Exit Criteria | The three authorities consistently allow owner-bounded L1 only when L3/L2 do not provide a complete contract, while preserving the requirement for declared behavior and a synthetic oracle. |

## M1 T7 S68 Closure

The goal, roadmap and COPX debt now agree that evidence grade controls the
accuracy claim rather than whether an owner-valid receiver may proceed.  L3
uses original facts, L2 uses independently implemented observable reference
behavior, and L1 remains permitted only with declared input/output/reset/
failure behavior plus a local synthetic oracle.  Documentation links and
whitespace pass; no source, test, API, build, artifact, ROM or media file
changed.

## M1 T7 S69 — External Product Start Qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S68; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directs continued MyRaidenII implementation without physical-evidence blocking and requires reuse over duplicate test paths. This packet may make the necessary Shared test-infrastructure extraction and MyRaidenII integration/wrapper changes. |
| Objective | Exercise the real MyRaidenII Product monitor `start` route against the verified external set, prove the running lifecycle reaches frame publication, then exit cleanly without changing the Product's standardized initial `STOPPED` behavior. |
| Non-goals | No automatic Product start, production lifecycle/configuration change, COPX/PAL attachment, sprite-blend guess, ROM/media commit, protected-payload retention, second console driver, UI framework or extra execution thread. |
| Reference Baseline | S67 proves a stopped Product has no Window by design and direct Board execution produces changing frames. Existing PC integration code owns a generic Windows Console child-process driver but is misplaced below `test/x86-nxvm/setup` despite no PC dependency. |
| Candidate Proposal | Move that generic test-only Console process helper intact to `test/emulator/setup`, update existing PC consumers, add a MyRaidenII external Product smoke which supplies `start` then `exit`, and extend the existing external staging wrapper with a Product-smoke mode that stages owner assets and invokes the test executable. |
| Files And ABI Surface | Shared test helper/CMake/manifests and its PC test callers; MyRaidenII integration smoke, CMake/wrapper, evidence/index/current. No production header/API/layout change. Estimate Shared test +25..80/-25..80; MyRaidenII test/tool/docs +100..230/-0..40. |
| Applicable Rules | MyRaidenII and Shared Architecture/Coding/Execution/Documentation rules; test ownership, inward dependencies, source policy and one-target-per-commit rules. Long external runs use persistent terminal sessions. |
| Verification | Build helper and all moved PC consumers on x64/x86; run affected Shared/PC tests; build/run the MyRaidenII Product smoke once per width through the wrapper against the verified archive; verify exact lifecycle markers, child exit and staging cleanup; run required complete repository unit suites before closure. |
| Expected Markers | One existing generic helper owns native Console process input; both widths prove monitor `start` reaches running/frame publication and `exit` terminates the Product. This does not prove visible title content, gameplay, sound audibility, sprite fidelity, RDP behavior or release readiness. |
| Asset Needs | Read-only verified archive `O:\assets\raidenii\raiden2.zip`; wrapper-owned temporary staging only below `O:\assets\raidenii\myraidenii-diagnostics\`. |
| Reporting Requirements | Record helper move, changed callers, per-width bounded Product result, cleanup, source grades and actual diffs. Do not retain ROM bytes, screenshots, guest traces, addresses or third-party source. |
| Stop Conditions | A helper dependence on PC-specific behavior, unsafe Console ownership, inability to stage validated media, Product lifecycle failure, retained staging, or a required production API change stops the receiver and records the owner boundary. |
| Exit Criteria | The helper has one correct Shared test owner; both-width external Product smoke proves start/frame/exit plus cleanup; applicable tests and documentation governance pass; actual changes are reviewed and committed in target-scoped P commits. |
| Original Owner Request | Implement MyRaidenII under governance, use external emulators as L2 when needed, allow explicit L1 where justified, and do not block on lack of physical-hardware evidence. |
| Similar-Issue Sweep | Inspect all users of the moved helper, existing external Product wrappers and direct Console child-process tests; reject duplicate monitor-input drivers or PC/App-specific behavior in Shared test infrastructure. |

## M1 T7 S69 Closure

The generic Windows Console child-process helper now has the single shared
test owner `test/emulator/setup`; existing PC integrations and the new
MyRaidenII external Product smoke use it directly.  Both widths stage the
verified owner archive, obtain the real Product's `Machine started.` monitor
result, send `exit`, and remove their wrapper-owned staging child.  This
qualifies the monitor start/exit and Product-to-driver route, while existing
Board evidence remains the separate proof of changing frame data.  It does
not claim captured Window output, desktop/RDP input, sound audibility,
gameplay, sprite fidelity or release readiness.

The recently extended X86 Core memory-route interface exposed omitted
no-observer initializers in X86-NXVM and DeskPro code/tests; each now states
`LIB_NULL` without changing routing semantics.  Both x64 and x86 repository
unit suites pass all 697 tests (the x64 cleanup fixture is additionally
validated with its permitted local junction setup).  S69 is closed with no
active packet.

## M1 T7 S72 Closure

S72 corrects the sole Core multi-tile traversal owner to SEI252 column-major
order, using independently inspected MAME and MiSTer behavior as L2 evidence.
The non-square synthetic regression rejects the former row-major expression
without importing external source or assets. Unrelated integration failures
remain explicitly reported, rather than weakening those test contracts.

Focused graphics/sprite tests and the complete repository-only unit suite pass
697/697 on each architecture. A separate full integration run included a MIDI
test relaxation that was subsequently withdrawn; the original MIDI integration
failure remains unresolved. No Shared production source,
public interface or ROM/PAL/media changed.
MyRaidenII has no admitted release artifact yet; no EXE is produced by this S.
The coordinator reviewed P1 `20e3dfc2b`: the single compositor remains the
owner; the non-square fixture distinguishes the old order, and no reference
code or tables were imported. Production is +1/-1 and tests +12/-0 by Git
numstat. Documentation governance and whitespace checks passed. The owned
temporary directory was removed after its processes had exited. The evidence
record retains provenance, actual changes and validation limits.

## Archived Packet — M1 T7 S72

## M1 T7 S72 — SEI252 Multi-Tile Order

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S71; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued use of external emulators as explicit L2 evidence rather than treating absent physical material as a blocker. |
| Objective | Correct the local Core renderer's multi-tile sprite traversal to the independently corroborated SEI252 column-major order. |
| Non-goals | No MAME/MiSTer source, comments, tables, ROM/PAL data or decryption import; no blend-table model, per-line limit, Shared production change, new renderer, public API, thread, queue, external-ROM run or artifact release claim. |
| Reference Baseline | `myraidenii_core_video_sprite_draw()` presently derives a tile as `tile_y * width + tile_x`, which is row-major. Independently inspected MAME and MiSTer SEI252 references both describe the selected board's descriptor stream as column-major. |
| Candidate Proposal | Change the one local tile-offset expression to `tile_x * height + tile_y`, preserving descriptor decode, flip axes, object ordering, palette and the sole compositor. Extend the existing synthetic graphics smoke with a non-square multi-tile fixture that distinguishes both orders. |
| Files And ABI Surface | `src/myraidenii/core/video.c`, `test/myraidenii/unit/core/graphics_smoke.c`, Current and one evidence/index record. No public header/API/layout, Shared component or other App. |
| Applicable Rules | MyRaidenII Architecture/Coding/source policy; shared Execution and Documentation rules. The adopted tile-order fact is L2, while the implementation and synthetic oracle remain independently written. |
| Verification | Run focused graphics/Board units on x64/x86, the complete repository unit suite required for S closure, manifests, documentation governance and whitespace. Report the native-MIDI integration failure separately; a generic I/O error is not proof of an unavailable endpoint. Rebuild artifacts only if executable inputs change, then follow the current artifact rule. |
| Expected Markers | A `2×3` descriptor selects tile offsets in column-major sequence; existing 1×1, flip, priority, transparent-pixel and palette semantics remain unchanged. |
| Asset Needs | None. No external archive/PAL is opened or staged. |
| Reporting Requirements | Record the two independent L2 references by local revision/path, exact local behavior changed, synthetic proof, actual deltas and unexecuted selected-set/desktop/audio/gameplay validation. |
| Stop Conditions | Contradictory external behavior, a required descriptor/API/layout change, a need for source/table copying, or regression of current 1×1/flip semantics stops selection. |
| Exit Criteria | One Core owner has the corrected traversal; synthetic non-square proof and required suites pass on both widths; evidence is indexed and actual diff review finds no second sprite path. |
| Original Owner Request | Use MAME or other emulator behavior as L2 when original hardware evidence is unavailable; do not block progress solely on missing physical evidence. |
| Similar-Issue Sweep | Review every local multi-tile offset calculation and flip path, plus existing descriptor, tile-decode and compositor test coverage; do not alter already matching layer priority ordering. |

## M1 T7 S71 Closure

The locally available MAME v0.289 verifier rejects the owner-supplied selected
set before emulation because its archive lacks both PAL identities required by
that MAME revision.  One is recorded by external MAME material as having no
known-good dump.  The attempted headless observation therefore establishes no
runtime sound fact and cannot select a Sound repair.

This is not a hardware-evidence blocker.  The independently inspected MAME
source remains admissible L2 evidence for finite behavior/layout facts under
the product source policy; it confirms that the existing local Sound map has
the same two OKI address roles.  It does not show that the bounded selected-set
path reaches an audio-producing state, so changing the local Sound owner would
be speculative.  The generated external MAME output root was empty and is
removed.  No source, test, build, API, manifest, artifact, ROM, PAL or media
file changed.  Documentation governance and whitespace pass.  The next
receiver remains a separately evidenced Board/Video/COP qualification item,
not a fabricated PAL or a copied MAME table.

## Archived Packet — M1 T7 S71

## M1 T7 S71 — MAME L2 Sound Checkpoint

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S70; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directs MyRaidenII to continue with external-emulator L2 behavior when primary hardware material is unavailable, rather than blocking on physical evidence. This S admits a bounded MAME black-box sound/startup observation only. |
| Objective | Establish whether the selected external set reaches a finite sound-producing checkpoint under the same bounded startup and Coin/Start conditions, then select the correct local owner without copying MAME source, tables, PAL data or ROM content. |
| Non-goals | No MAME source/code/table transcription, no PAL/ROM import or retention, no MyRaidenII production/test/API change, no second renderer/audio path, no desktop automation, screenshot, trace, raw audio capture, gameplay or release claim. |
| Reference Baseline | Local MAME maps the two OKI devices at the same Sound CPU device addresses as the existing local owner. The S70 full local probes reported device writes but no selected voice starts or nonzero PCM; this alone does not establish a Sound implementation fault because the bounded guest path may not have reached an audio-producing game state. |
| Candidate Proposal | Run the owner-supplied archive through the locally pinned MAME executable with all config/NVRAM/log output directed to `O:\assets\raidenii\mame-s71\`. Record only process terminal status and neutral aggregate audio/device observables if exposed by the tool; remove owned outputs after recording a source-grade disposition. |
| Files And ABI Surface | Current plus one evidence/index record only. No production/test/build/API/manifest/artifact/ROM/PAL change. Estimated documents +35..90/-0..15. |
| Applicable Rules | MyRaidenII source policy; Architecture Sound ownership; shared Execution and Documentation rules. MAME is L2 research only and never a runtime dependency. |
| Verification | Confirm exact local MAME executable identity and external asset path; run one bounded headless observation through a persistent background process; verify its owned external output cleanup; run documentation governance and whitespace. |
| Expected Markers | A finite L2 classification distinguishing MAME startup reaching sound-producing work from a startup-only no-audio interval, without retaining protected output. |
| Asset Needs | Read-only `O:\assets\raidenii\raiden2.zip` and existing external PAL inputs only. MAME configuration/output is task-owned under `O:\assets\raidenii\mame-s71\` and removed after recording neutral facts. |
| Reporting Requirements | Record MAME revision/path, bounded process outcome, aggregate classification, cleanup and explicit limits. Do not record ROM bytes, image frames, audio samples, guest addresses/opcodes/traces or third-party source. |
| Stop Conditions | Missing media, launch/configuration inability, non-finite process, a need to retain protected output, or a conclusion requiring code/table import stops the observation and records only the boundary. |
| Exit Criteria | One bounded L2 observation finishes with owned-output cleanup, evidence is indexed, documentation/whitespace checks pass, and the next local owner is selected without claiming playable-game qualification. |
| Original Owner Request | Implement MyRaidenII and use MAME or other external emulators as L2 evidence instead of blocking on absent physical-hardware documentation. |
| Similar-Issue Sweep | Inspect MAME invocation/configuration ownership, local Sound/OKI map ownership, selected-set startup input schedule and existing no-PCM observation; distinguish a missing audio state from an untriggered bounded checkpoint. |

## Archived Packet — M1 T7 S70

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S69; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directs continued MyRaidenII implementation, permits bounded external-ROM probes and requires missing original hardware facts to use explicit external-emulator L2 or bounded L1 models rather than blocking. The just-observed GUI-child lifecycle defect is in S69's MyRaidenII wrapper and is admitted here. The mandatory complete-unit run also exposes an existing NXVM negative-test assertion that depends on PowerShell's width-sensitive diagnostic formatting; this packet admits only its assertion stabilization. |
| Objective | Make the existing verified-asset wrapper wait for its staged GUI probe or Product-smoke child, propagate its actual exit result and remove the wrapper-owned staging child only after that child exits. Keep the NXVM dependency negative test's real rejection requirement while removing its dependence on wrapped presentation text. |
| Non-goals | No Board/CPU/COP/video/sound behavior change; no MAME code/table import; no ROM/media commit, raw guest trace, screenshot, new thread, test framework, public API, lifecycle policy, dependency-gate semantics or production artifact refresh. |
| Reference Baseline | Direct invocation of the Windows-subsystem startup probe returned control to PowerShell while the child remained live, leaving wrapper-owned staging directories. The probe itself is bounded by an instruction budget but the old PowerShell `&` invocation did not synchronize a GUI child. |
| Candidate Proposal | Use one small wrapper-owned child invocation helper based on `Start-Process -Wait -PassThru`, temporary stdout/stderr inside the existing staging child, visible relay after exit and nonzero-exit rejection. Reuse it for the startup probe and Product Console smoke; retain the existing timed Product-launch branch. |
| Files And ABI Surface | `tools/myraidenii/Invoke-SelectedSetStartupProbe.ps1`, `cmake/nxvm/tests/dependency_dag_negative.cmake`, `test/tools/build_cleanup.ps1`, Current and evidence/index. No production header/API/layout, Shared production component, build graph or manifest change. Estimate tool/test +25..55/-2..10; NXVM test +0..3/-2..6; documents +35..85/-0..15. |
| Applicable Rules | MyRaidenII source policy and coding rules; Shared execution/documentation rules; external assets remain outside the repository; long runs use the one persisted wrapper child and are polled to terminal completion. |
| Verification | Run the existing minimum-budget probe and one full 100,000,000-instruction frame-sequence probe on x64, then the corresponding x86 qualification; prove child exit, exit-code handling and removal of exactly the generated staging child. Re-run the NXVM negative test in the complete repository unit suites, then run tool syntax, documentation governance and whitespace checks. |
| Expected Markers | No wrapper may report success while its probe child is live. A successful bounded child exits before staging cleanup; a nonzero child causes a wrapper failure. |
| Asset Needs | Read-only verified archive `O:\assets\raidenii\raiden2.zip`; wrapper-created staging only below `O:\assets\raidenii\myraidenii-diagnostics\`; this S owns only `build/myraidenii-s70/` for parent-process logs and removes it after recording neutral results. |
| Reporting Requirements | Record only wrapper lifecycle facts, per-width aggregate terminal category, staging cleanup and source-grade boundary. Do not retain ROM bytes, screenshots, guest addresses, opcodes, traces or third-party source. |
| Stop Conditions | Missing/mismatched verified archive, inability to wait for or clean an owned child, non-finite child, retained staging, a need for Board behavior changes or any public API change stops this S without guessing a hardware repair. |
| Exit Criteria | Both widths complete a real bounded probe through the corrected wrapper with child exit and cleanup verified; tool/whitespace/docs checks pass; the actual diff is reviewed and committed by its MyRaidenII, NXVM and Shared test-infrastructure owners. |
| Original Owner Request | Implement MyRaidenII without blocking on absent physical-hardware evidence: original facts are L3, external emulator behavior is L2 and bounded synthetic L1 is permitted when necessary. |
| Similar-Issue Sweep | Check every wrapper child invocation (startup probe and Product smoke) for the same GUI-child non-wait path; retain the distinct timed Product-launch process contract. Inspect the negative test for any other match that observes formatted target display rather than the actual rejected source inputs. |

## M1 T7 S70 Closure

The MyRaidenII wrapper now waits for each staged GUI child, relays its
captured output only after it exits, propagates the child exit code, and then
removes its unique staging child.  Both widths completed the bounded selected
set probe and Product monitor smoke through that route; input edges were
delivered, frames changed, and staging was removed.  The run does not qualify
audible sound, desktop/RDP interaction, graphics fidelity, gameplay or
release readiness.  The full probes continue to leave audio output
unqualified, which remains a future Sound-owner receiver.

The NXVM dependency negative test now checks the actual two rejected probe
source paths instead of width-sensitive wrapped diagnostic presentation.  The
repository cleanup test preserves link/junction rejection coverage on hosts
that can create the fixture and explicitly records the unavailable host
capability otherwise; it never relaxes the cleanup tool's rejection policy.

Documentation governance and whitespace checks pass.  Complete repository
unit suites pass 697/697 on x64 and x86.  S70 owns no release artifact because
it changes only tools, tests and records.  Its task-owned build logs were
removed after neutral results were recorded.

## Archived Packet — M1 T7 S54

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S53; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII work. Static review established that the existing opt-in integration probe formats raw lower-level diagnostic fields despite the source policy. |
| Objective | Restrict probe output to neutral termination, lifecycle and existing aggregate observations, removing raw fault, address, COP and control fields without changing runtime behavior. |
| Non-goals | No production, Shared, CPU, Board, public-interface, ROM/media, runtime-map, host-UI, artifact or gameplay change; no external-ROM execution is required solely for this output-contract correction. |
| Reference Baseline | S53 deliberately held the wrapper output in process memory because the checked-in probe text exposes raw diagnostic fields. The source policy forbids retaining those fields. |
| Candidate Proposal | Remove raw-detail formatting and its now-unneeded observation reads from the existing probe. Preserve neutral terminal reason, bounded execution, input/video/sound aggregates and frame summaries. |
| Files And ABI Surface | `test/myraidenii/integration/selected_set_startup_probe.c`, Current, evidence/index only. No public API, production source, shared component, manifest, asset or media file. Estimated test -20..55 lines; documents +30..75. |
| Applicable Rules | MyRaidenII source policy and Coding; shared Execution, Architecture, Coding and Documentation rules. Any build runs in a persistent background session. |
| Verification | Build the existing probe on x64/x86 in background; statically verify removed formatter tokens; run documentation governance and whitespace checks. No real ROM probe is required or claimed. |
| Expected Markers | Probe output contains only neutral aggregate fields and no raw fault detail, linear location, COP register/physical field or Board-control physical field. |
| Asset Needs | None. |
| Reporting Requirements | Record source-policy correction, exact deleted output classes, dual-width build result and unexecuted owner-ROM run. Never retain prior raw output. |
| Stop Conditions | A required safe diagnostic cannot be represented without a new Shared/Core contract, or a test shows that deleting output changes execution, stops this S for a separate approved receiver. |
| Exit Criteria | The output contract is source-policy compliant, both existing probe targets build, documentation/whitespace checks pass, evidence is indexed and a complete Product-only commit is pushed. |
| Original Owner Request | Continue MyRaidenII implementation under governance without retaining protected ROM data or raw guest diagnostics. |
| Similar-Issue Sweep | Check all probe output fields and corresponding source-policy exclusions; distinguish neutral aggregate outcomes from raw internal/guest fields. |

## M1 T7 S54 Closure

S54 removes the selected-set probe's raw lower-level formatter fields and the
now-unneeded observation reads. The probe retains only neutral terminal and
aggregate summaries. Existing x64 and x86 probe targets rebuild in their
stable Ninja trees without accessing external media or creating staging. The
source sweep, documentation governance and whitespace checks pass. This is a
test-output and documentation correction only: it neither classifies S53's
terminal nor changes CPU, Board, COP, Machine, Shared or release behavior.

## Archived Packet — M1 T7 S53

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation — M1 T7 S53; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII work, permits bounded external-ROM diagnostics and requires long activity to run only in persistent background sessions. S52 leaves a finite fault category but no safe receiving owner. |
| Objective | Classify S52's post-command-read terminal to one existing logical owner without retaining raw guest fields or altering production behavior. |
| Non-goals | No source/test/API/build/artifact/media change; no raw trace, guest address, opcode, register, payload, screenshot, ROM extraction retention, second map, guessed repair, desktop/gameplay/release claim or Shared change. |
| Reference Baseline | S52 removes the COP command-window query/read contradiction. Its one bounded owner-ROM run per width still reports only `FAULT`; the existing probe emits lower-level fields that source policy forbids retaining in task evidence. |
| Candidate Proposal | Run the already built x64 bounded probe once through the registered wrapper. Hold its output only in process memory, classify the existing internal physical-provider detail against current source-defined logical ranges, print only a finite owner category and delete wrapper staging. If the current fault cannot be safely classified, record `UNCLASSIFIED` and stop instead of widening an address map. |
| Files And ABI Surface | Current, one evidence record and supporting index only. No production/test/build/manifest/public interface/artifact/media file change. Estimated documents +35..85/-0..15. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding and source policy; shared Execution, Architecture, Coding and Documentation rules. The wrapper remains the sole external-asset staging owner; long diagnostic work remains background-only. |
| Verification | Build-check the existing x64 probe in its stable Ninja tree; run exactly one bounded 100,000,000-instruction Coin/Start-frame probe in a persistent background session; verify one logical classification, wrapper exit disposition, empty staging, documentation governance and whitespace. |
| Expected Markers | The run yields a finite `COP`, `BOARD_CONTROL`, `OTHER_PROVIDER`, `CORE_NON_PROVIDER`, or `UNCLASSIFIED` category without printing/recording its raw discriminator. Only a category tied to a current owner may select a later repair. |
| Asset Needs | Existing owner archive is read-only and accessed only by the wrapper. The wrapper's external staging child is removed before closure. |
| Reporting Requirements | Record run width, budget, neutral category, source-category logic, staging cleanup and no-change status. Do not retain raw probe output, guest fields, protected bytes or third-party source. |
| Stop Conditions | Unexpected wrapper error, retained staging, no finite terminal, any need to retain raw data, a category with no single current owner, or a needed Shared/Core change stops selection and records the boundary. |
| Exit Criteria | Exactly one bounded background run completes; only a safe logical classification is recorded; cleanup and documentation checks pass; no code path changes; a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII toward real execution under governance, using external behavior only as bounded L2 evidence and no front-end long execution. |
| Similar-Issue Sweep | Existing probe fault output, all S51 CE producer conclusions, COP failure observation, Board-control fallback observation, source-defined route ranges, wrapper cleanup and classification ambiguity. |

## M1 T7 S53 Closure

S53 closes at its approved unclassified stop. One background x64 bounded run
exited through the existing fault path, left no staging child and yielded no
safe current owner category. It deliberately retained no raw guest field and
made no implementation inference. The next receiver must first add an
owner-level, source-policy-safe diagnostic contract or otherwise establish a
single owner; T7 remains open and no release, gameplay, desktop/RDP or Shared
claim is made.

## Archived Packet — M1 T7 S52

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation — M1 T7 S52; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation, permits independent L2 models informed by external emulator behavior, and requires long builds/tests/probes to run only in persistent background sessions. This packet changes only the App-owned COP read contract selected by S51. |
| Objective | Reconcile the COP command-window query/read contract so a V30 read accepted by its single COP provider has one deterministic L2 result rather than becoming an X86 Core provider failure. |
| Non-goals | No Lib, Emulator, X86 Core, public-interface, queue, thread, second bus route, command latch, pending-state mutation, ROM/media, renderer, product artifact, or hardware-exact open-bus claim. |
| Reference Baseline | S50 reaches the same finite two-width Core case-error terminal after Sound progress. S51 proves the COP query accepts the command window for reads while its read callback rejects it; the externally inspected L2 map establishes that window as write-only but does not establish a physical read value. |
| Candidate Proposal | Keep one COP provider for both access directions. For the admitted command range only, return zero-filled requested bytes without changing registers, pending operation or failure observation. This is a deterministic local L2 interoperability model, not a claimed physical open-bus value. Extend the existing Board bus smoke with direct and actual V30 read proof, retaining existing command-write admission checks. |
| Files And ABI Surface | `src/myraidenii/core/cop.c`, existing `test/myraidenii/unit/core/board_bus_smoke.c`, Current, one evidence record and supporting index. No public header, Shared component, ABI, artifact or media change. Estimated production +7..18/-0..5; test +35..85/-0..20; documents +40..95/-0..15. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding and source policy; shared Execution, Architecture, Coding and Documentation rules. COP remains the one range/query/read/write owner; all long operations use persistent background sessions. |
| Verification | Build and run the affected Board unit x64/x86 in background, then complete MyRaidenII unit labels x64/x86 in background. Run the existing bounded selected-set wrapper once per width only after focused proof passes; retain only neutral result category and verify external staging cleanup. Run documentation governance and whitespace checks. |
| Expected Markers | Command-range read succeeds with deterministic zero bytes, causes neither a COP failure nor pending-command mutation, and a real V30 `MOV AX,moffs` followed by `HLT` reaches the normal waiting terminal. Existing command writes retain their present admission/failure behavior. |
| Asset Needs | Existing external owner ROM archive is read-only and accessed only through the registered wrapper. Wrapper staging remains beneath its owner-managed external directory and is removed after each completed run. |
| Reporting Requirements | Record the L2 evidence boundary, changed owner, direct/guest test scope, actual line deltas, dual-width results, probe terminal category, staging cleanup and unexecuted desktop/audio/gameplay verification. Never retain ROM bytes, guest addresses, traces or payload. |
| Stop Conditions | Any need for a Shared/Core API change, a second route, a physical read-value claim, divergence between widths, retained stage, non-finite run or regression in command write admission stops and records the boundary. |
| Exit Criteria | One COP owner supplies the complete accepted access contract; direct and V30 paths are covered; focused and complete product units pass on both widths; one bounded owner-ROM probe per width is clean; evidence is indexed; actual diff is reviewed and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII under governance and make concrete progress toward running Raiden II without copying third-party source or bypassing unresolved hardware semantics. |
| Similar-Issue Sweep | Inspect all COP range roles, query/read consistency, read-only/write-only routes, widths, pending/failure/reset behavior, Board fallback ownership and existing guest bus tests. |

## M1 T7 S52 Closure

S52 closes after correcting the one App-local query/read contradiction in the
COP command range.  The command owner now produces a deterministic zero-filled
L2 result for an already admitted read and retains all write/pending/failure
behavior.  Focused Board proof and complete MyRaidenII units pass on both
widths.  One bounded selected-set probe per width reaches the same neutral
fault category and leaves no external staging child; no raw guest data was
retained.  The new terminal is not classified by the existing safe probe
surface, so T7 remains open for a separately admitted owner-valid diagnostic
or receiver.  No Shared/Core/API/artifact/media change, release claim, desktop
claim or gameplay claim is made.

## Archived Packet — M1 T7 S35

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S34; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation, permits bounded owner-ROM probes and external-emulator behavior as L2, and has not authorized a guessed Board/COP/Video/Sound repair. This packet adds only the smallest existing-owner observation required to locate the next receiver. |
| Objective | Determine whether the selected main V30 and Sound Z80 actually consume the already delivered system/player/Coin input registers during the bounded no-input and vblank-aligned Coin/Start runs. |
| Non-goals | No input behavior change, stored input value or payload capture, ROM/PAL/source import, renderer, guest-state mirror, second input path, timer, host automation, gameplay/release claim or Shared change. |
| Reference Baseline | S34 proves all four edges reach the existing Machine driver once at the named local vblank thresholds, yet its neutral frame aggregate equals the no-input result. The Board already owns the only main input read callback and the Sound transport already calls the Board Coin getter. |
| Candidate Proposal | Add one resettable Board-owned aggregate of successful non-observe input reads: DIP, Player, System and Coin. Increment only inside the present actual read/callback owners, expose it through one copied Board getter, exercise it through existing Board routes, and print it in the existing selected-set Probe. |
| Files And ABI Surface | `src/myraidenii/core/{board.c,board_interface.h}`, existing Board smoke, existing selected-set Probe, Current and one evidence record/index. Core-local additive copied observation only; no Shared/API consumer beyond existing MyRaidenII Core/Probe. Estimated production +18..42/-0..8; tests +20..55/-0..15. |
| Applicable Rules | MyRaidenII guide, Architecture/Coding/UI, source policy, shared Execution/Architecture/Coding/Documentation rules and T7 qualification proposal. Selected-set output remains L2. |
| Verification | Extend existing Board read/reset coverage on x64/x86; build and run the Probe on both widths; run one 20,000,000-instruction baseline and one vblank sequence per width; compare only count aggregates and existing neutral summaries; run complete MyRaidenII unit labels, documentation governance and whitespace checks. |
| Expected Markers | Each count represents only an actual owner read and reset clears it. The bounded results either identify a missing consumer boundary (zero count) or rule out the input-read route without implying accepted credits, title, gameplay, graphics or sound fidelity. |
| Asset Needs | Read-only owner archive through the existing wrapper only; temporary external staging/logs are removed after completed runs. |
| Reporting Requirements | Exact owner/count matrix, dual-width baseline/pulse summaries, source-grade limit, actual diff and next receiver; no raw input or guest payload. |
| Stop Conditions | Need for input values/history, raw guest state, a new input route, a guessed repair, Shared API, unbounded run, nondeterminism or staging failure stops and records the gap. |
| Exit Criteria | One actual-read aggregate has a single Board owner, its existing routes/reset are covered, dual-width bounded results and complete units pass, staging is empty, evidence is reviewed and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII implementation efficiently toward real Raiden II execution without copying external implementation. |
| Similar-Issue Sweep | Query/preview reads versus actual reads, byte/word aliases, all input registers, Sound Coin callback, reset, null/getter failures, Probe-only output and unchanged control delivery. |

## M1 T7 S35 Closure

S35 is closed after actual-change review accepts P1 `0aae821bb`.  It adds one
resettable Board-owned aggregate for successful non-preview input-owner reads;
it neither records input values nor changes input, execution, Video, Sound,
ROM, PAL or Shared behavior.  The selected V30 and Sound routes both consume
the existing input owners during the bounded owner-ROM runs: x64 and x86 agree
on the same neutral frame digest (`ccad0e0867e39b9c`), nonblack count
(`74865`) and sampled frame values.  The baseline records `2/1078/2156/3662`
DIP/Player/System/Coin reads; the vblank-aligned Coin/Start sequence records
`2/1078/2156/3660`, while all four edges are delivered once.

The [evidence record](../etc/evidence/t7-s35-input-consumption-observation.md)
retains the exact source-grade limit and results.  Complete repository unit
selections ran on both widths: the restricted executor passed 696/697 and
could not create the Windows junction used only by `repository.build-cleanup`;
that safety test was then rerun with normal filesystem privilege and passed on
each width.  Documentation governance passed, owner-ROM staging was empty,
and the transient unrelated MyNES/NXVM x86 release rewrites caused by the
verification build were restored rather than committed.  T7/M1 remains open:
the next receiver needs a finite non-payload checkpoint that distinguishes
successful input reads from selected-set game-state acceptance before assigning
another hardware repair.  No gameplay, desktop/RDP or release claim is made.

## Archived Packet — M1 T7 S34

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S33; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation and permits bounded owner-ROM probes plus external-emulator behavior as L2. No Shared or production-hardware change is authorized. |
| Objective | Add one existing-Probe control mode which delivers the externally observed Coin/Start pulse at Board vblank thresholds rather than unrelated instruction fractions, then compare bounded local baseline and pulse results on both host widths. |
| Non-goals | No product input behavior, guest Board/COP/Video/Sound behavior, renderer, ROM/PAL, external-source import, raw guest state, host automation, gameplay or release claim. |
| Reference Baseline | S24 records a repeatable MAME L2 pulse: Coin active frames 300--329 and Start active frames 360--389. S31's local instruction-relative sequence is electrically delivered but is not time-equivalent. S33 proves the local Board vblank owner is active. |
| Candidate Proposal | Extend only `selected_set_startup_probe` and its existing wrapper with `--coin-start-frame-sequence`. Query the existing read-only Board aggregate at bounded run points; press/release the already mapped Coin/Start keys when vblank counts reach 300/330/360/390. Print the mode, time unit and all four delivery facts. |
| Files And ABI Surface | Existing MyRaidenII integration Probe and wrapper, Current, one evidence record and its index. No production API/state or Shared surface. Estimated source +20..55/-0..15; wrapper +4..14/-0..4; tests are the actual dual-width integration runs. |
| Applicable Rules | MyRaidenII guide, Architecture/Coding/UI, source policy, shared Execution/Architecture/Coding/Documentation rules and T7 qualification proposal. External schedule is L2 only. |
| Verification | Build Probe x64/x86; preserve existing option exclusivity; run one no-input baseline and one vblank-sequence case per width at the current bounded cap; compare only neutral frame/audio/Video aggregates and all delivery flags; review staging cleanup, docs and whitespace. |
| Expected Markers | Every edge is delivered once after its named vblank threshold. Results either show a finite local pulse difference or honestly retain no difference; neither proves title, accepted credit, gameplay, sound fidelity or release readiness. |
| Asset Needs | Read-only owner archive through the existing wrapper only; temporary staging and logs stay under the external owner directory and are removed after runs. |
| Reporting Requirements | Exact MAME L2 schedule, local event unit/thresholds, dual-width baseline/pulse summaries, diff size, cleanup and the next named receiver. |
| Stop Conditions | Need for a new input route, raw guest-state capture, source/table import, unbounded run, Shared change, nondeterminism or staging failure stops and records the gap. |
| Exit Criteria | The existing Probe has one additional exclusive control mode, both mode cases run on both widths with clean staging and all required checks, evidence records the bounded result, actual diff is reviewed and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII implementation efficiently with bounded probes and independently written L2 reference behavior. |
| Similar-Issue Sweep | Option exclusivity, vblank threshold ordering/overflow, delivery failures, unchanged old modes, output framing, wrapper forwarding and cleanup. |

## M1 T7 S34 Closure

S34 is closed after actual-change review accepts P1 `4e3b1c331`.  It adds one
exclusive Probe-only vblank-aligned Coin/Start sequence; it does not alter the
Product, Machine, Board, Video, Sound, ROM, PAL or Shared behavior.  On both
host widths, all four edges are delivered once at the recorded thresholds, yet
the bounded 20,000,000-instruction result has the same four sampled frame
digests and neutral Video aggregates as its no-input baseline.  The
[evidence record](../etc/evidence/t7-s34-vblank-input-sequence.md) retains
the exact L2 scope, results and limits.

Probe builds, mutual-exclusivity refusal and the complete 12/12 MyRaidenII
unit selection passed on x64 and x86.  The external wrapper staging directory
was empty after the runs.  No raw guest payload or diagnostic log is retained,
and no release claim is made.  T7/M1 remains active: the next receiver must
obtain a bounded non-payload checkpoint before assigning another hardware
repair.

## Archived Packet — M1 T7 S33

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S32; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII qualification and permits bounded owner-ROM probes and external emulator behavior as L2. No Shared change is authorized or needed. |
| Objective | Add one read-only aggregate observation of existing Board/Video/COP success boundaries, then determine whether the bounded selected-set path actually configures the local Video owner before pursuing a title/output repair. |
| Non-goals | No new renderer, register/state mirror, guest payload/ROM/RAM capture, source/table import, changed device behavior, longer guest budget, host automation, media/PAL change, release or gameplay claim. |
| Reference Baseline | S13 verifies raster cadence; S31 reaches 20,000,000 instructions and has only three frame-digest transitions. S32 excludes Coin polarity. The remaining ambiguity is whether existing Video configuration paths are reached. |
| Candidate Proposal | Count only successful existing events: Board vblank service, CRTC-byte writes, sprite-flag writes/latches, and COP palette/tilemap commits. Copy the aggregate through the existing Board query route and print totals in the existing selected-set Probe. |
| Files And ABI Surface | MyRaidenII `core/{board,cop,video}` private/public owner declarations as required by the one Board aggregate, existing Core unit tests, selected-set Probe, Current, evidence and supporting index. Estimated production +30..70/-0..12; tests +35..90/-0..20. No Shared surface, new thread, queue, renderer or media API. |
| Applicable Rules | MyRaidenII guide, Architecture/Coding/UI, source policy, shared Execution/Architecture/Coding/Documentation rules and T7 qualification proposal. Owner-ROM observations are L2. |
| Verification | Exercise every counter through existing synthetic Board/COP routes; run focused MyRaidenII Core/Probe tests x64/x86 and the complete MyRaidenII unit label; run one bounded selected-set probe per width; compare neutral aggregates; review docs/manifest/whitespace. |
| Expected Markers | Each counter has one actual existing owner and reset behavior. Both widths either agree on a finite configuration footprint or expose an owner-specific zero boundary. |
| Asset Needs | Read-only owner archive through the existing wrapper only; wrapper staging/logs use external owner storage and are removed after completed runs. |
| Reporting Requirements | Counter-owner matrix, synthetic coverage, dual-width aggregate result, actual diff, cleanup and the next named owner; no raw protected payload. |
| Stop Conditions | Need for a second execution route, raw guest state, longer/unbounded run, source/table import, Shared API, altered rendering behavior, nondeterministic result or staging failure stops and records the gap. |
| Exit Criteria | The one aggregate has a single Board-facing query, every counter is exercised through the production owner, both bounded runs are compared, required checks pass, external stages are removed, actual diff is reviewed and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII work efficiently with bounded probes; external emulator implementations supply L2 evidence only and are not imported. |
| Similar-Issue Sweep | Reset, success-only counting, failed COP/Board paths, CRTC bytes, sprite flag/latch paths, all Video commit operations, aggregate copy and probe output framing. |

## M1 T7 S33 Closure

S33 is closed after coordinator actual-change review accepts P1 `abf8a8cdd`:
one Board-facing aggregate and the full synthetic owner sweep.  The bounded
selected-set Coin/Start runs reach nonzero vblank, CRTC, sprite, palette and
tilemap boundaries identically on x64 and x86.  The [evidence record](../etc/evidence/t7-s33-video-configuration-observation.md)
retains the neutral totals and the remaining qualification boundary.

The complete MyRaidenII unit label passed 12/12 per width.  The wrapper
removed its external staging; no protected media or diagnostic log remains.
No Shared component, executable release, title, gameplay or audio claim
changed.  T7/M1 stays active for the remaining selected-set runtime/release
work.

## Archived Packet — M1 T7 S32

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S31; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII qualification and explicitly permits external emulator behavior as L2. This packet is a bounded MyRaidenII evidence correction, not an external-source import. |
| Objective | Reconcile the local Coin1/Coin2 electrical polarity with the publicly inspected Seibu Sound input declaration, so the ordered Coin/Start result has no unresolved host-to-Board polarity ambiguity. |
| Non-goals | No production/test/CMake/API/ROM/PAL/media change; no MAME source/data import; no raw trace, guest-state capture, host automation, gameplay, title, sound-fidelity or release claim. |
| Reference Baseline | S28/S31 establish that the local active-low Coin edge sequence reaches the Board and Sound transport. The sole remaining route-level question is the polarity implied by the external Seibu definition. |
| Candidate Proposal | Inspect the exact public MAME `SEIBU_COIN_INPUTS_INVERT` macro and compare only its Coin1/Coin2 active-level facts with the existing local Board reset and press/release logic. Record the disposition; change local code only if a concrete mismatch is proved. |
| Files And ABI Surface | Current, one MyRaidenII evidence record and the supporting index only unless the comparison proves a local Board mismatch. No Shared/public interface or executable/artifact change is expected. |
| Applicable Rules | MyRaidenII guide, source policy, shared Execution/Documentation rules, Coding layout and T7 qualification proposal. The external fact is L2 and cannot authorize source or table import. |
| Verification | Pin public revision/blob/content hash; inspect local Board owner and existing Board input tests; run documentation governance and whitespace checks. If no code changes are justified, do not manufacture builds or test runs. |
| Expected Markers | A named equality or mismatch for both Coin inputs, with active/inactive values, evidence grade and a clear next receiver. |
| Asset Needs | None. No owner archive, ROM, PAL, external tool configuration or staging is used. |
| Reporting Requirements | Exact reference identity, local value mapping, conclusion, whether code changed, and the retained qualification boundary. |
| Stop Conditions | Ambiguous external definition, a required source import, a nonlocal/shared fix, conflicting evidence or any claim beyond electrical polarity stops and records the gap. |
| Exit Criteria | The finite polarity comparison is independently reviewable, documented, indexed, documentation checks pass, and a complete P is pushed. |
| Original Owner Request | Continue MyRaidenII qualification using external emulator implementations only as L2 evidence and do not block on unavailable physical hardware. |
| Similar-Issue Sweep | Coin1/Coin2 reset, press, release, local active-low Player/System conventions, reference macro scope and all callers of the local coin callback. |

## M1 T7 S32 Closure

S32 is closed after coordinator review of P1 `5d9c66db4`. The exact public
reference macro uses active-low Coin1/Coin2, and the local Board already resets
high, clears on press and restores on release through its one Sound callback.
No source change was justified; reversing the local route would regress the
bounded electrical contract. The complete comparison is retained in the
[S32 evidence](../etc/evidence/t7-s32-coin-input-polarity.md).

Documentation governance and whitespace checks passed. No source, test, CMake,
manifest, executable, protected media, external staging or Asset changed. T7
remains active; no successor S is admitted by this closure. The unresolved
qualification boundary remains the selected program's wider startup/title/
gameplay hardware coverage, not Coin polarity.

## Archived Packet — M1 T7 S31

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S30; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII qualification. This packet reuses the existing S28 ordered input route and S30 aggregate Probe output without source changes. |
| Objective | Determine whether the existing ordered Coin then Start delivery changes the fully observed Sound transport or OKI disposition during the bounded selected-set startup window. |
| Non-goals | No production/test/CMake/API change, input schedule change, guest-state mirror, payload capture, external-source import, ROM/PAL change, host automation, gameplay claim or release. |
| Reference Baseline | S28 proves the four ordered edges are delivered by the existing Machine driver. S30 proves the no-input bounded run services Sound transport but emits only OKI stops. |
| Candidate Proposal | Run the unchanged selected-set Probe once per host width with its existing `--coin-start-sequence` option and 20,000,000-instruction containment budget. Retain only its existing aggregate neutral output and compare it to the S28/S30 baselines. |
| Files And ABI Surface | Current, one evidence record and the supporting index only. Temporary owner staging is external and deleted. No source, test, CMake, manifest, interface, executable or asset change. |
| Applicable Rules | MyRaidenII guide, source policy, shared Execution/Documentation rules and T7 qualification proposal. Observations are L2. |
| Verification | Pin existing Probe identity; run once per width; compare neutral summaries and four delivery markers; verify stage cleanup and documentation/whitespace checks. |
| Expected Markers | Both widths deliver Coin press/release and Start press/release once and either show a finite aggregate difference or a neutral no-change result. Neither outcome proves accepted credits, title/gameplay or audible audio. |
| Asset Needs | Read-only owner archive through the existing wrapper only; no acquisition or persistence. |
| Reporting Requirements | Exact pre-existing schedule, dual-width aggregate comparison, cleanup and retained qualification gap. |
| Stop Conditions | A need for input-route modification, raw guest-state capture, unbounded run, host automation, source import, staging failure or nondeterministic width results stops and records the gap. |
| Exit Criteria | Both bounded widths complete through the existing route; all four edges and aggregate results are recorded; external stages are removed; documentation checks pass and a complete P is pushed. |
| Original Owner Request | Continue independently using bounded probes and external emulators as L2 references rather than waiting for physical hardware. |
| Similar-Issue Sweep | Existing mode exclusivity, all four delivery edges, output framing, width equality, stage cleanup and comparison against S28/S30. |

## M1 T7 S31 Closure

S31 is closed after reviewing the unchanged ordered Coin/Start route against
the S30 aggregate.  All four existing edges were delivered on both widths, and
the real Sound program continued to read, acknowledge and accept transport
requests.  It nevertheless emitted only OKI stop commands, with zero sample
commands, selections, starts and generated nonzero PCM.  See [S31 evidence](../etc/evidence/t7-s31-ordered-input-sound-observation.md).

The conclusion is bounded: local input delivery and the already-active Sound
transport are not an evidenced audio repair target.  It does not prove title,
credit acceptance, gameplay or hardware audio.  All owned stages and logs
were removed.  No source, Shared component, executable, protected media or
Assets file changed.  T7 remains active; no successor S is admitted by this
closure.

## Archived Packet — M1 T7 S30

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S29; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation. This packet changes only MyRaidenII's existing private Sound-to-Board aggregate observation. |
| Objective | Establish whether the real Sound program reads, acknowledges and accepts the existing Board command transport before its observed OKI stop-only behavior. |
| Non-goals | No Shared/API change, command-payload output, mapping repair by assumption, Sound-program import, host audio change, ROM/PAL change, new thread/queue, gameplay claim or release. |
| Reference Baseline | S25 reconciles the existing Board/Sound physical lane contract. S29 proves all observed OKI writes are stops, not sample commands or rejected selections. |
| Candidate Proposal | Count existing Sound command-0/1 reads, command acknowledgements and RST18 transport accepts at their present owner branches; copy them through the existing Board observation and print only aggregate counts in the existing selected-set Probe. |
| Files And ABI Surface | MyRaidenII `core/sound.[ch]`, `core/board.[ch]`, existing Sound/Board tests, existing selected-set Probe, Current and evidence. Expected production +12..28/-0..6, tests +12..35/-0..12. No Shared/public cross-product interface. |
| Applicable Rules | MyRaidenII guide, Architecture/Coding/UI, source policy, shared Execution/Coding/Documentation rules and T7 qualification proposal. Real-set counts are L2 observations. |
| Verification | Focused Sound/Board units x64/x86; existing Probe build; one bounded selected-ROM run per width; compare neutral summaries; affected MyRaidenII unit suites; documentation/whitespace checks. |
| Expected Markers | Each counted callback has a direct existing owner; synthetic production routes prove every counter; both widths agree. Counts do not expose command bytes or establish title/gameplay/audio fidelity. |
| Asset Needs | Read-only owner archive through the existing wrapper only; no acquisition or persistence. |
| Reporting Requirements | Counter ownership matrix, dual-width aggregates, retained ambiguity, actual diff and cleanup. |
| Stop Conditions | Need for a new transport path, guest payload capture, external-source import, Shared/public cross-product API, behavior change to force command service, unexplained counter ambiguity or staging failure stops and records the gap. |
| Exit Criteria | Existing observation exposes every named transport-receiver step, synthetic owner tests cover it, bounded results are compared, checks pass, stages/logs are removed and a complete P is pushed. |
| Original Owner Request | Continue independently using bounded probes and external emulators as L2 references rather than waiting for physical hardware. |
| Similar-Issue Sweep | Both command latches, acknowledgement, RST18 acceptance, reset, Board aggregation, no-payload probe output and existing YM/OKI paths. |

## M1 T7 S30 Closure

S30 is closed after actual-diff review.  The existing Sound program repeatedly
reads and acknowledges the Board handoff and accepts RST18 delivery in the
bounded selected-set runs.  The same runs still have only the S29 stop-only
OKI traffic, so neither the Board transport nor the local OKI decoder is a
supported repair target.  See [S30 evidence](../etc/evidence/t7-s30-sound-transport-observation.md).

The affected Sound/Board tests and the complete 12-test MyRaidenII unit label
passed on both host widths.  External stages were removed.  No Shared
component, public cross-product interface, executable, protected media or
Assets release changed.  T7 remains active; no successor S is admitted by this
closure.

## Archived Packet — M1 T7 S29

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S28; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII work; this packet changes only MyRaidenII's existing Sound-to-Board aggregate observation. |
| Objective | Classify existing OKI writes as sample commands, voice selections, stops or locally rejected selections without recording guest payload, so the observed zero voice starts can be assigned to the current receiver or to upstream Z80 behavior. |
| Non-goals | No Shared/API change, raw command/sample output, host audio redesign, emulator reference import, new thread/queue, ROM/PAL change, mixer behavior change, title/gameplay claim or release. |
| Reference Baseline | S26 proves both OKI ports receive writes but active voice starts and generated PCM are zero. The existing OKI state machine already distinguishes its command, selection and stop paths internally. |
| Candidate Proposal | Add bounded counters to the existing private Sound observation and copied Board observation. Increment them at the existing branch owners only; extend the existing Sound/Board tests and selected-set neutral summary. |
| Files And ABI Surface | MyRaidenII `core/sound.[ch]`, `core/board.[ch]`, existing Sound/Board tests, existing selected-set Probe, Current and evidence. Expected production +20..40/-0..8, tests +30..70/-0..15. No Shared/public cross-product interface. |
| Applicable Rules | MyRaidenII guide, Architecture/Coding/UI, source policy, shared Execution/Coding/Documentation rules and T7 qualification proposal. Real-set counts are L2 observations. |
| Verification | Focused Sound/Board units x64/x86; existing Probe build; one bounded selected-ROM run per width; compare neutral summaries; affected MyRaidenII unit suites; documentation/whitespace checks. |
| Expected Markers | Every OKI write has one named local disposition; no raw values leave Sound; both widths agree. A count alone does not establish audible playback or a physical chip contract. |
| Asset Needs | Read-only owner archive through the existing wrapper only; no acquisition or persistence. |
| Reporting Requirements | Before/after branch/accounting matrix, actual diff, dual-width counts, retained uncertainty and cleanup. |
| Stop Conditions | Need for Shared/public cross-product API, raw payload capture, source import, behavior change to force a voice, unexplained counter ambiguity or staging failure stops and records the gap. |
| Exit Criteria | Existing observation exposes every named OKI disposition, synthetic owner tests cover them, bounded results are compared, checks pass, stages/logs are removed and a complete P is pushed. |
| Original Owner Request | Continue independently using bounded probes and external emulators as L2 references rather than waiting for physical hardware. |
| Similar-Issue Sweep | Both devices, pending/nonpending command state, valid/invalid selection, every stop mask, reset, aggregation copy and no-payload output. |

## M1 T7 S29 Closure

S29 is closed after actual-diff review.  The existing Sound observation now
classifies all local OKI receiver paths without exposing payload.  Existing
synthetic tests cover valid selection, stop, rejected selection and ignored
control through the production decoder; both host widths passed the affected
tests and the complete 12-test MyRaidenII unit label.

The bounded selected-set runs agree exactly: both OKI devices received 373
writes, all through the existing stop branch, with zero sample commands,
selections, rejections, starts and generated nonzero PCM.  S25's reconciled
Board-to-Sound lane map remains unchanged.  Thus no local mapping or decoder
change is justified merely to manufacture audio.  See [S29 evidence](../etc/evidence/t7-s29-oki-write-disposition.md).

The external stages were removed after the probes.  No Shared component,
public cross-product interface, executable, protected media or Assets release
changed.  T7 remains active; no successor S is admitted by this closure.

## Archived Packet — M1 T7 S28

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S27; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation and permits bounded probes rather than Computer Use. This is a MyRaidenII test-only packet. |
| Objective | Add one mutually exclusive, ordered Coin then Start pulse to the existing selected-set Probe so its deterministic Board input route can be compared with the prior simultaneous pulse without adding a guest-input path. |
| Non-goals | No Shared, Product, Machine, Core production, API, ROM/PAL, title-state mirror, host automation, timing claim, gameplay claim, external-reference dependency, or release change. |
| Reference Baseline | S19 proved only the simultaneous quarter/half instruction-budget pulse. S24's external input pulse orders Coin before Start at frame checkpoints; its frame schedule is not transferred as local hardware timing. |
| Candidate Proposal | Extend the existing Probe argument enum with one exclusive `--coin-start-sequence` mode. At fixed normalized instruction-budget fractions it presses/releases Coin, then later presses/releases Start through the existing Machine driver. Report the four application flags and thresholds in the existing neutral summary. |
| Files And ABI Surface | `test/myraidenii/integration/selected_set_startup_probe.c`, its existing wrapper only if forwarding needs adjustment, Current and one evidence record. No production or public ABI change. Expected test-only delta +45..75/-8..18 lines. |
| Applicable Rules | MyRaidenII guide, Architecture/Coding/UI, source policy, shared Execution/Coding/Documentation rules and T7 qualification proposal. The schedule is L1 containment/diagnostic policy; resulting owner-ROM observations are L2. |
| Verification | Build the existing Probe on x64/x86; reject conflicting/unknown options; run the owner-ROM wrapper once per width at its existing 20M cap; compare neutral summaries; run affected MyRaidenII tests and documentation/whitespace checks. |
| Expected Markers | Four ordered driver deliveries succeed once each, both widths agree, and either a finite difference or a finite neutral result is recorded without identifying a title/credit state. |
| Asset Needs | Read-only owner archive through the existing staging wrapper only; no acquisition or persistence. |
| Reporting Requirements | Record schedule, implementation/test delta, dual-width output comparison, cleanup and the explicit non-equivalence to external frame timing. |
| Stop Conditions | A need for production input changes, new public state/API, host automation, raw guest-state capture, unbounded run, protected output retention or a failing existing input route stops the S and records the precise gap. |
| Exit Criteria | The existing Probe has the ordered mode with exclusive parsing and all four edge results; verification passes; stages are removed; actual diff is reviewed and a complete P is pushed. |
| Original Owner Request | Continue independently using bounded probes and external emulators as L2 references rather than waiting for physical hardware. |
| Similar-Issue Sweep | Existing held/simultaneous/ordered mode exclusivity, every press/release failure, instruction threshold overflow/order, output summary framing, wrapper forwarding and staging cleanup. |

## M1 T7 S28 Closure

S28 is closed after actual-diff review.  The existing selected-set Probe now
has one exclusive ordered Coin/Start diagnostic mode.  Both widths completed
the full 20M run with byte-identical neutral summaries and all four driver
deliveries accepted.  This rules out only the old simultaneous-pulse shape;
it does not prove a guest title, credit, start, gameplay or sound outcome.
See [S28 evidence](../etc/evidence/t7-s28-ordered-input-probe.md).

The affected MyRaidenII unit suites passed on both host widths.  External
stages and temporary logs were removed.  No production, Shared, public API,
asset or executable changed.  T7 remains active; no successor S is admitted
by this closure.

## Archived Packet — M1 T7 S27

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after closed S26; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII work, permits probes instead of Computer Use, and permits external emulator behavior as L2 evidence. This packet is MyRaidenII research only. |
| Objective | Establish whether the selected set exposes a finite observable COPX-D2 receiver boundary during bounded reference startup, or record the evidence-backed absence of such a contract without inventing a local COPX route. |
| Non-goals | No production/test/CMake/API change, COPX loader, lookup-table import, ROM/PAL download, raw ROM/RAM/trace/pixel/audio retention, MAME source import, protected-media commit, Shared/other-App change, or release claim. |
| Reference Baseline | S5/S8 establish that the local twelve-image transaction deliberately excludes COPX-D2 because no finite receiver exists. S26 proves sound register traffic but no PCM activity. The current Board owns the only local COP model. |
| Candidate Proposal | Inspect the already-pinned external reference only for map/device identity, then run a bounded MAME Lua black-box probe against the owner-supplied selected set. Observe only named device/bus write counts and neutral lifecycle markers for candidate COP boundaries during fixed startup. Adopt no behavior from an unbounded trace or opaque payload. |
| Files And ABI Surface | Current and one MyRaidenII evidence record only. Temporary Lua/configuration/staged archive material is external under `O:\repos.hobby\nxvm-assets\media-myraidenii\t7-s27-mame`; it is removed after process exit. No source, test, manifest, interface, asset or executable file changes. |
| Applicable Rules | MyRaidenII guide, Architecture/Coding/UI, source policy, shared Execution/Documentation/Coding rules and T7 qualification proposal. External observations are L2 only. |
| Verification | Pin external tool/revision identities; bounded reference observations once per specified schedule; retain only aggregate counts and irreversible neutral markers; verify owned process/stage cleanup; run documentation governance and whitespace checks. |
| Expected Markers | Either a repeatable finite candidate request/result boundary with enough facts for a later independently designed contract, or a documented no-contract result. Neither outcome proves gameplay, COPX accuracy, title progress, sound or release readiness. |
| Asset Needs | Read-only owner ROM archive and already owner-approved external PAL files, staged only outside the repository. No asset is acquired, modified or committed. |
| Reporting Requirements | Record exact reference revision/tool identity, candidate observation scope, schedules, aggregate results, evidence grade, cleanup, and what remains unknown. Do not retain protected payloads. |
| Stop Conditions | Any need for source/table/code import, raw guest-state inspection, unbounded tracing, an inferred local lookup rule, unavailable reference boundary, nondeterminism, or a production change stops this S and records the gap. |
| Exit Criteria | A finite evidence-backed disposition is recorded; owned temporary output is removed; applicable documentation checks pass; actual diff is reviewed and a complete P is pushed. |
| Original Owner Request | Continue independently toward MyRaidenII using bounded probes and external emulators as L2 references rather than waiting for physical hardware. |
| Similar-Issue Sweep | Candidate COP map/register traffic, selected-set boot state, device availability, staging isolation, output size limits and cleanup. |

## M1 T7 S27 Closure

S27 is closed after the actual-diff review.  The bounded MAME observation
shows existing COP control, command and trigger windows are active, while the
pinned reference still exposes no COPX-D2 request/result boundary.  It would
therefore be misleading to add an INI role, loader or guessed Board lookup.
The result is recorded as L2 evidence in
[S27 evidence](../etc/evidence/t7-s27-copx-boundary-observation.md); COPX
remains the explicitly deferred receiver gap in TODO.

No production, test, CMake, manifest, interface, asset or executable changed.
The external ROM/PAL staging root and task Lua script were removed after the
reference process exited.  Documentation governance and whitespace review are
the applicable verification for this documentation-only result.  T7 remains
active; no successor S is admitted by this closure.

## M1 T7 S26 Closure

S26 is closed after the coordinator review of `4a68b49fb`.  The single existing
Sound → Board observation route now proves local YM and both OKI write
reachability, active voice starts and generated nonzero PCM without exposing
payload or mutable internals.  Existing Sound/Board regressions cover both
the direct device model and the public Board bridge, including reset.

One bounded Coin/Start selected-set pulse per host width reached YM and both
OKI write ports but reached no active OKI voice or nonzero generated PCM; the
results were identical on x64 and x86.  A finite 600-frame MAME Lua write-tap
run observed the same three address ranges as L2 reference behavior.  The
evidence does not identify a demonstrated local YM/OKI/PCM defect, so no
audio model was changed merely to create output.  Temporary MAME/probe stages
were removed after their processes ended.

The two stable Ninja graphs passed all 697 repository-only unit tests.  The
current x64/x86 MyRaidenII candidates were rebuilt, but no Assets release was
published because T7's initial gameplay/release qualification remains open.
No Shared, other-App, INI or protected-media file changed.  See
[S26 evidence](../etc/evidence/t7-s26-sound-path-observation.md).

T7 remains active.  The remaining receiver is title progression/qualification
beyond the bounded startup state; this result is not an audio, gameplay or
release success claim.  No new S is admitted by this closure record.

## Archived Packet — M1 T7 S25

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S24; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's continuing MyRaidenII implementation approval, reaffirmed by the latest continue request; external emulator facts may be used as L2. Target is MyRaidenII only. |
| Objective | Reconcile the complete main/sound command, response, pending and interrupt handoff at the actual byte-address boundary; repair only demonstrated local discrepancies. This consumes the sound/input receiving-path portion of G04/G05/G11, not gameplay qualification. |
| Non-goals | No Shared or other App changes, new public API, CPU fork, game-state mirror, COPX guess, ROM patch/import, host UI automation or unrelated sound synthesis redesign. |
| Reference Baseline | S24 `2c3ce8354`; existing Board low-byte mapping, Sound transport, board-bus/sound tests, frozen T1 checkpoint ledger. Local address division and MAME delegate offset units need direct verification, not interpretation by name. |
| Candidate Proposal | Use bounded MAME Lua address-space operations with synthetic command/reply values, without guest execution between write/read observations. Compare physical-address results with the local real Board route. Sweep commands, replies, pending/acknowledge, IRQ and unused lanes. If mismatch is demonstrated, repair its existing owner and extend existing synthetic tests. |
| Files And ABI Surface | src/myraidenii/core/board.c, sound.c, private sound.h and existing board-bus/sound tests; evidence and Current. Probe confirms a four-byte register stride with even-lane mirrors, plus two distinct pending directions. Reference IRQ inspection also identifies missing in-service inhibition. Revised estimate: production +65/-25, tests +140/-30. Existing private callback is renamed to its actual response-pending meaning; no public or Shared interface is added. |
| Applicable Rules | Product guide, Architecture/Coding/UI, source policy, shared Execution/Architecture/Coding/Documentation and T7 proposal. External implementation is reference only; synthetic observations are L2, not a silicon claim. |
| Verification | Bounded external synthetic handoff probe; existing Board/Sound units on x64/x86; required complete repository-only unit suites; affected local selected-set startup observation; existing Ninja/ccache trees; rebuild the existing Product candidate pair. T7 still owns initial release/configuration qualification, so this repair does not promote the unqualified candidate into Assets. |
| Expected Markers | Explicit physical addresses and synthetic values agree across each receiving path, or each discrepancy has an owner and regression. No checksum or elapsed budget is labelled gameplay success. |
| Asset Needs | Read-only previously inventoried owner ROM/PAL set for MAME; no acquisition or protected payload retention. |
| Reporting Requirements | Before/after address/handshake matrix, reference revision/tool identity, actual code delta, test results, artifacts if affected and remaining gameplay limits. |
| Stop Conditions | Need for Shared change, protected code/table import or undocumented new CPU/device contract stops that implementation and reports the precise missing authority. A disproved mapping hypothesis is recorded, not patched. |
| Exit Criteria | Entire finite handoff batch is reconciled and any demonstrated in-scope mismatch fixed with receiving-path regressions; applicable verification passes; temporary output removed; complete P pushed and reviewed. |
| Original Owner Request | Continue independently implementing MyRaidenII using probes and explicit L2 external-emulator references rather than waiting for physical hardware. |
| Similar-Issue Sweep | All main sound-window byte/word offsets, inactive lanes, both latch bytes, both directions, pending/acknowledge/IRQ/reset and coin input polarity; retain unrelated video/COP work without attributing an unproven cause. |

Transient scripts are under `build/myraidenii-t7-s25/`; external tool output is
under `<external-assets>/media-myraidenii/t7-s25-mame/`. Each reference probe has
a 20-second emulated ceiling, 60-second wall budget and 1 MiB output budget.
The current session completed cleanup after process exit; no protected output is retained.

## M1 T7 S25 Closure

S25 is closed after coordinator actual-diff review of `d99c89ef4`. The finite
Board/Sound handoff repair and both existing regression suites preserve one
production route. Both host widths passed all 697 repository-only units and
the 20M-instruction real-set pulse produced identical neutral results. Both
Product candidates were rebuilt; initial Assets release remains T7's unfulfilled
qualification, not this bounded repair's outcome. No Shared or other App
files changed. See [S25 evidence](../etc/evidence/t7-s25-sound-handoff.md).

T7 remains active: the sampled PCM is still silent and gameplay is unqualified.
The next receiving investigation should distinguish Sound CPU execution,
device register writes and PCM generation using bounded observations along the
existing route. The corrected latch `00,82` alone proves neither command
completion nor an audible result; it must not be used to blame COPX without
independent evidence. No new S is admitted by this closure record.

## Archived Packet — M1 T7 S24

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S24 follows closed S23. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation, prefers probes over Computer Use, and has authorized external emulator behavior as L2 evidence. This packet is a bounded external black-box diagnostic only. |
| Objective | Use MAME's documented Lua input API to establish whether a finite Coin 1 then Start 1 press/release changes the selected set's visible checkpoint relative to an otherwise identical no-input run. |
| Non-goals | No Computer Use, source/code/table import, local production/test/API change, ROM/PAL acquisition or retention, debugger/memory/trace/screenshot/audio capture, input mapping change, gameplay or release claim. |
| Reference Baseline | S23 proves the local Machine-driver pulse reaches Board controls but cannot infer guest acceptance. S35 provides the owner-approved external PAL BYOB inputs required for current MAME verification. |
| Candidate Proposal | Create one transient Lua script outside tracked source. It enumerates the named Coin 1/Start 1 fields through MAME's documented I/O-port API, applies a bounded press/release schedule, and prints only field discovery plus visible-screen dimensions and non-reversible checksums at fixed frames. Run the same fixed budget once with and once without the pulse; remove all scripts/configuration/logs afterwards. |
| Files And ABI Surface | Documentation/evidence only after the experiment. No repository source, test, CMake, manifest, public interface, asset or executable change. Temporary external MAME output is confined to `<external-assets>/media-myraidenii/t7-s24-mame/`. |
| Applicable Rules | MyRaidenII guide; product Architecture, Coding and UI; shared Execution, Documentation and Coding rules; source policy. MAME Lua is an L2 black-box tool. Its API and visible result do not establish a physical Board contract or local game correctness. |
| Verification | Record MAME version and the previously inventoried read-only ROM/PAL inputs; run bounded no-input and pulse observations with no payload retention; compare the neutral output records; remove owned external output; run documentation governance, whitespace checks and repository-only units on both host widths. |
| Expected Markers | The two cases either produce a repeatable finite difference or a repeatable no-difference. Either result is L2 evidence only and cannot alone prove title, credit, start, gameplay or a local defect. |
| Asset Needs | Read-only owner archive and already owner-approved external PAL files. No asset is added, copied, modified or committed. |
| Reporting Requirements | Record tool/input identities, input-field names, schedule, dimensions, irreversible checksums, host-cleanup and the exact scope limitation. Do not retain pixel, ROM, RAM, sound or trace payload. |
| Stop Conditions | Missing/ambiguous input fields, API inability to schedule the bounded pulse, nondeterministic results, any need for debugger/memory/source inspection, or any local behavior change stops this packet and records the gap rather than guessing. |
| Exit Criteria | One documented, reproducible black-box disposition exists for no-input versus Coin/Start pulse; all owned transient files are removed; required documentation checks pass; no local product behavior is misrepresented as qualified. |
| Original Owner Request | Continue implementing MyRaidenII under the stated L3/L2/L1 classification; probes are the normal diagnostic mechanism, while Computer Use is not required for this task. |
| Similar-Issue Sweep | Inspect both player-one input fields, active-low/active-high semantics through the API rather than assuming polarity, no-input baseline scheduling, frame callback termination, and every transient external output path. |

## M1 T7 S24 Closure

S24 is accepted and closed after coordinator actual-diff review of `27533db46`.
Both host widths passed the full 697 repository-only units, including the
45 MyNES cases omitted by the initial cache. The MAME I/O-field probe identifies the exact
external Coin 1 and Start 1 field names, and a bounded press/release schedule
produces a repeatable 320 x 240 screen checksum distinct from its no-input
baseline.  The external root and transient scripts were removed.  This is L2
evidence that the input schedule is meaningful in the reference, not a local
guest-state or gameplay claim. The local and external schedules differ, so this
is not a controlled cross-emulator comparison. See [S24 evidence]
(../etc/evidence/t7-s24-mame-input-pulse.md).

## M1 T7 S23 Closure

S23 is closed. The existing Machine-driver Coin/Start pulse completed the
full bounded 20M instructions on x64 and x86 with byte-identical neutral
output, then all staging, logs and temporary OS tasks were removed. The result
preserves the unresolved distinction between electrical ingress and guest
acceptance. See [S23 evidence](../etc/evidence/t7-s23-full-budget-machine-pulse.md).

## M1 T7 S22 Closure

S22 is closed. The indexed reconciliation maps every frozen G01--G12
checkpoint to current evidence without inventing a title, credit or gameplay
state. It confirms that KVM Coin/Start electrical ingress is already proven
through the Machine driver, while guest acceptance and title/attract remain
blocked by a missing finite COPX-D2 Board contract. See [S22 evidence]
(../etc/evidence/t7-s22-qualification-reconciliation.md).

## M1 T7 S21 Closure

S21 is closed. The selected-set held/pulse diagnostic now injects KVM `5`/`1`
events through the existing MyRaidenII Machine driver, while retaining its one
existing Core run loop. Both host widths produced identical bounded L2 results
at the default 2M containment cap; all twelve MyRaidenII unit tests passed per
width and the external staging root is clean. This proves neither Window/RDP
focus nor title acceptance, gameplay, graphics fidelity or audible output. See
[S21 evidence](../etc/evidence/t7-s21-machine-input-pulse.md).

## M1 T7 S20 Closure

S20 is closed. Product composition retains one driver route, and the existing
Machine driver consumes ordinary KVM `5`/`1` events into Coin 1/Start 1 Board
controls. The selected ROM Product remained alive for ten seconds on x64 and
x86, with staging removed each time. This does not prove Window focus, title
acceptance or gameplay. See [S20 evidence](../etc/evidence/t7-s20-product-input-route.md).

## Archived Packet — M1 T7 S19

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S19 follows closed S18. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation under the L3/L2/L1 rule and delegated ordinary same-T packet planning. |
| Objective | Replace the existing held Coin/Start-only selected-set diagnostic with one bounded scheduled press/release diagnostic, so the real Board input route can be observed without treating a continuously asserted electrical input as an accepted gameplay action. |
| Non-goals | No Core, Machine, Product, Shared, ROM/PAL, source/table import, longer instruction cap, host-window input, sound-fidelity, title, gameplay or release claim. |
| Reference Baseline | S4 only asserted Coin 1 and Start 1 before execution and held them through the fixed budget. S18 now proves Board-to-Sound IM0 transport acceptance, but command bytes and copied PCM remain zero. The Board already has a public active-low `set_control()` API. |
| Candidate Proposal | Add one mutually exclusive Probe mode that presses Coin 1 and Start 1 at the first quarter of the unchanged budget, releases them at the second quarter, and reports the named schedule alongside existing neutral output. Reuse the existing run loop and Board control API; do not create a guest-input path, scheduler, trace, or state mirror. |
| Files And ABI Surface | Test-only `selected_set_startup_probe.c`, its wrapper option, Current and one evidence record. No production ABI, CMake, manifest, asset or artifact change. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Documentation rules. The scheduled selected-set observation is L2 runtime evidence; the budget is L1 containment only. |
| Verification | Extend existing argument validation and synthetic Probe argument coverage if present; build the existing Probe x64/x86; run it once per width with the unchanged 20M cap and scheduled mode; run complete MyRaidenII units x64/x86, documentation governance and whitespace checks. |
| Expected Markers | Both widths produce the same finite output and report exactly one press/release schedule. Any visual, command or PCM change is recorded as L2 observation only; unchanged output remains a valid result. |
| Asset Needs | Read-only owner archive only for the final bounded Probe; wrapper-owned staging remains transient and is removed on exit. |
| Reporting Requirements | Record schedule, exact host-width output comparison, code/test delta, cleanup and the distinction between an electrical-edge diagnostic and actual Window/RDP/gameplay input qualification. |
| Stop Conditions | Any need for guest-state inspection, raw trace/payload retention, a new input API, host automation, source/table import, timing-grade escalation or production behavior change stops and transfers the gap. |
| Exit Criteria | The existing Probe has one explicit finite edge mode, its parser rejects incompatible modes, both widths are compared under the existing cap, evidence records the result and all named checks pass. |
| Original Owner Request | Only an explicit directly applicable formula, constant or rule in an inspected primary manual PDF is L3; external/range/reference behavior is L2; otherwise it is L1. |
| Similar-Issue Sweep | Inspect all existing selected-set Probe input options and wrapper forwarding for duplicated control setup, incompatible combinations or held-state assumptions. |

## M1 T7 S19 Closure

S19 is closed. The existing Probe now has one bounded Coin/Start pulse mode;
its parser rejects mutually exclusive input modes. Its x64/x86 selected-set
runs apply the same press/release schedule and yield identical neutral frame,
Sound-command and PCM summaries. This proves only the existing Board input
route's finite deterministic edge handling, not title acceptance, host input
delivery, gameplay or release. See [S19 evidence](../etc/evidence/t7-s19-input-pulse-diagnostic.md).

## Archived Packet — M1 T7 S18

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S18 follows closed S17. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued L2 implementation from permitted external-emulator reference behavior when no directly applicable primary-manual-PDF rule is available. |
| Objective | Replace the local selected-Sound IM1-only interrupt assumption with one bounded L2 Seibu-style IM0 arbitration model, using the existing Board latch and YM pending source. |
| Non-goals | No Shared change, imported/transliterated source/table, primary-manual claim, second interrupt loop, second clock, thread, Sound synthesis, ROM/PAL retention, audio-success or gameplay claim. |
| Reference Baseline | S17 proves the local Board source reaches the local transport but the selected ROM retains it. The inspected MAME Raiden II configuration routes the audio CPU through `im0_vector_cb`; inspected Seibu Sound behavior selects RST18 (`0xdf`) before RST10 (`0xd7`), assigns main-CPU request to RST18 and FM/YM to RST10. This is L2 external behavior only. |
| Candidate Proposal | Keep one local interrupt acceptance point. In IM0, choose Board pending first and enter `0x18`; otherwise choose YM pending and enter `0x10`. Board source clears at its accepted RST18 transition; guest acknowledge addresses end service only and no longer conflate all sources with Board latch clear. IM1 is deliberately outside this selected-Sound L2 model. |
| Files And ABI Surface | Local MyRaidenII Core only: `sound.h/c`, `board.c`, existing `sound_smoke.c`, Current and one evidence record. The local transport renames its Board-clear callback to accepted-source semantics; no Shared/public product interface changes. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Documentation rules. The vector/source/priority model is L2 and is not promoted by a passing ROM run. |
| Verification | Update existing Sound smoke: IM0 Board RST18, IM0 YM RST10, Board-over-YM priority and Board clear at accepted delivery. Build/test MyRaidenII x64/x86, run the bounded selected-set Probe on both widths, documentation governance and whitespace checks. |
| Expected Markers | A selected-set run may clear the Board latch or change PCM, but either observation is L2 runtime evidence only; unchanged output remains a valid finite disposition. |
| Asset Needs | Read-only owner archive only for the final bounded Probe; wrapper-owned staging is removed on exit. |
| Reporting Requirements | Pin the external revision/path and facts without retaining its source. Report exact local model and selected-set observation separately from audible/gameplay evidence. |
| Stop Conditions | Any need for undocumented third source, guessed opcode/vector, source/table import, raw ROM disassembly/logging, additional execution loop or L3 claim stops this packet. |
| Exit Criteria | One Sound interrupt acceptance owner implements the stated L2 IM0 source/priority model; existing and new unit coverage passes in both widths; bounded Probe is compared on both widths; evidence retains limits. |
| Original Owner Request | Only an explicit directly applicable formula, constant or rule in an inspected primary manual PDF is L3; external/range/reference behavior is L2; otherwise it is L1. |
| Similar-Issue Sweep | Review every Sound interrupt address for source-clear versus service-end semantics and confirm no Board latch is cleared by unrelated YM/RST10 activity. |

## M1 T7 S18 Closure

S18 is closed. The one local Sound interrupt acceptance point now uses the
bounded L2 IM0 source model: Board RST18 has priority over YM RST10, and the
Board latch clears only once its transition is accepted. Existing Sound and
all MyRaidenII unit tests pass on both widths. The bounded selected-set Probe
observes the Board latch cleared at all four checkpoints identically on x64
and x86; copied PCM remains zero, so this does not claim audible output or
gameplay. See [S18 evidence](../etc/evidence/t7-s18-sound-im0-transport.md).

## Archived Packet — M1 T7 S17

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S17 follows closed S16. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued work under the L3/L2/L1 evidence rule and permits L2 external-emulator behavior reference without source/table import. |
| Objective | Connect the existing Board Sound-interrupt-pending latch to the existing local Z80 IM1 interrupt arbitration through its single Board-to-Sound transport contract. |
| Non-goals | No Shared change, new thread, clock, executor, audio renderer, YM/OKI behavior, ROM/PAL import or retention, source import, timing-grade promotion, audio-success or gameplay claim. |
| Reference Baseline | S16 observes the Board interrupt latch pending through all four bounded selected-set checkpoints while local Sound accepts only YM timer pending. The inspected external sound-map reference is L2 only; the local Z80 IM1 vector and existing acknowledge map are already-owned code. |
| Candidate Proposal | Add one read-only `interrupt_is_pending` transport callback. Board supplies its existing latch. The existing Sound interrupt gate accepts IM1 when either the existing YM source or the Board latch is pending; the existing guest-side acknowledge writes remain the only clear owner. |
| Files And ABI Surface | Local MyRaidenII Core only: `sound.h/c`, `board.c`, existing `sound_smoke.c`, Current and one evidence record. The local transport structure expands; no Shared/public product API changes. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Documentation rules. The Board-to-Sound union is L2 unless a directly applicable explicit primary-manual-PDF fact is inspected. |
| Verification | Extend the existing ROM-free Sound smoke to prove Board-pending IM1 entry, guest acknowledge clear and no interrupt without a source; retain YM interrupt coverage. Build/test MyRaidenII x64/x86, run documentation governance and whitespace checks; rerun the bounded selected-set Probe if local Sound behavior changes successfully. |
| Expected Markers | The synthetic Z80 reaches its existing IM1 vector for a pending Board source and clears that source only by writing its existing acknowledge register. |
| Asset Needs | None for unit work. The existing owner archive is read only only if the final bounded Probe is run; wrapper staging remains transient and removed on exit. |
| Reporting Requirements | Report L2 evidence separately from local deterministic unit behavior. State whether selected-set PCM changes; neither result proves audible sound. |
| Stop Conditions | Any need for a second interrupt path, guessed vector/mode beyond existing IM1 behavior, synthesized audio, external source/table import, protected payload logging or L3 claim stops this packet. |
| Exit Criteria | One transport source owner, no automatic latch clear, existing YM coverage retained, Board-source regression passes on both widths, all touched checks pass and evidence records exact L2 limit. |
| Original Owner Request | Only an explicit directly applicable formula, constant or rule in an inspected primary manual PDF is L3; external/range/reference behavior is L2; otherwise it is L1. |
| Similar-Issue Sweep | Audit all transport callbacks for read-only query versus guest-owned acknowledge, and all interrupt acceptance failure paths for propagated status rather than silent source loss. |

## M1 T7 S17 Closure

S17 is closed. The local Board Sound latch now reaches the existing Sound CPU
IM1 gate through its one transport contract, while guest acknowledge remains
the only clear owner. Existing YM interrupt coverage and the new Board-source
regression pass on both widths. The bounded selected ROM still retains its
pending latch and zero-nonzero PCM summary, identically on x64/x86; therefore
the actual mode/vector/acknowledgement receiver remains open as L2 work rather
than being guessed. See [S17 evidence](../etc/evidence/t7-s17-sound-im1-transport.md).
Coordinator actual-change review accepted the local Core-only contract expansion:
no Shared component, external asset, new execution path or release artifact changed.

## Archived Packet — M1 T7 S16

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S16 follows closed S15. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII work under the stated L3/L2/L1 evidence rule. This packet is a bounded T7 runtime qualification diagnostic. |
| Objective | Identify whether the selected-set main CPU reaches the existing Board-to-Sound command transport during the same bounded startup observation that produces advancing frames but zero copied PCM. |
| Non-goals | No Sound synthesis, YM/OKI model, ROM/PAL import or retention, production behavior change, public API expansion, execution-budget increase, source import, screenshot/trace, Shared change, release artifact or audio-success claim. |
| Reference Baseline | S15 establishes identical x64/x86 frame progression at the existing 20M cap while its one final PCM copy has zero nonzero frames. Board already exposes non-destructive command-byte and interrupt-pending queries. |
| Candidate Proposal | Extend the existing four Probe samples with the two current Board sound-command bytes and the Board sound-interrupt-pending state. The same single helper takes the frame and Sound transport snapshot after each fixed sample. No query acknowledges, clears or consumes any guest state. |
| Files And ABI Surface | Expected only `test/myraidenii/integration/selected_set_startup_probe.c`, Current and one evidence record; no public/production ABI or manifest owner changes. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Documentation rules. Observed selected-set behavior is L2; no result is L3 without an explicit inspected primary-manual PDF fact. |
| Verification | Build the existing Probe on x64/x86; run the existing external staging wrapper once per width at the unchanged cap; require identical finite sample state and no terminal failure; run MyRaidenII units x64/x86, documentation governance and whitespace checks. |
| Expected Markers | A finite result distinguishes no main-to-Sound transport activity from active/pending transport. It may select a later Sound receiver, but cannot itself establish audio fidelity. |
| Asset Needs | Read-only owner archive `O:\assets\raidenii\raiden2.zip`; wrapper-owned transient staging only, removed on exit. |
| Reporting Requirements | Record only command bytes, pending state, existing neutral summaries, host-width comparison and cleanup. Preserve the distinction between transport activity, PCM output and audible sound. |
| Stop Conditions | Any need to alter guest state, acknowledge a command, inspect/dump protected payload, retain a trace, alter production Sound semantics, use MAME/source behavior, or make a gameplay/audio claim stops this packet and transfers the receiver. |
| Exit Criteria | The existing Probe exposes one non-destructive Sound transport sample per fixed frame sample, both widths are compared under the existing budget, all touched checks pass and evidence identifies the next owner without an unsupported implementation. |
| Original Owner Request | Continue with strict evidence: only an explicit directly applicable rule/constant/formula in an inspected primary manual PDF is L3; external/range/board observations are L2; unsupported borrowing is L1. |
| Similar-Issue Sweep | Verify all Board sound queries are read-only, return failures consistently and do not accidentally acknowledge/clear the pending transport; retain the single final destructive PCM copy. |

## M1 T7 S16 Closure

S16 is closed. The bounded selected-set Probe now records existing Board Sound
command bytes and the existing Sound-interrupt latch at S15's four fixed frame
samples. Both host widths observed the same pending interrupt throughout the
unchanged 20M budget; the prior zero-nonzero PCM result remains. This is L2
runtime evidence only. It transfers a finite Board-to-Sound interrupt-arbitration
receiver to a later S; it neither qualifies audio nor introduces production
behavior. See [S16 evidence](../etc/evidence/t7-s16-sound-transport-observation.md).
Coordinator actual-change review accepted the test-only Probe extension: no
production ABI, artifact, protected-input retention or Shared component changed.

## M1 T7 S15 Closure

S15 is closed.  The existing selected-set Probe now samples four non-destructive
frame checkpoints within S9's unchanged finite instruction budget.  Both
widths have the same three observed frame transitions and no CPU, COP or
Board-control failure.  This is L2 runtime progress evidence only; it does not
qualify title/attract, input, sound, blend fidelity, COPX-D2 or gameplay.  See
[S15 evidence](../etc/evidence/t7-s15-progress-sampling.md).
Coordinator actual-change review accepted S15 P1 `01598b1ce`: the only code
path is the existing integration Probe (`+67/-10` source lines); its added
sampling has no production ABI, artifact or protected-input effect.

## M1 T7 S14 Closure

S14 is closed with no source, test, ABI, asset or artifact change. The complete
external L2 Board-map reconciliation found no unowned finite local route: the
existing COP, Video, sprite, sound, input, bank and memory owners cover every
selected Raiden II address class. COPX-D2 and sprite blend remain explicit
non-finite receivers rather than guessed behavior. See [S14 evidence](../etc/evidence/t7-s14-board-map-reconciliation.md).

## Archived Packet — M1 T7 S14

S14 performs one bounded L2 Board address-space reconciliation.  It compares
the locally implemented V30 Board routes with the inspected external Raiden II
reference map, classifies every address-class difference, and admits no source
change unless the difference has a finite independently implementable receiver
contract.  An external map is L2 context only: it cannot promote a constant,
formula, timing value or behavior to L3, and no external implementation,
table, ROM or PAL data may be copied.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S14 follows closed S13. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII work and fixed the evidence rule: only an inspected primary-manual PDF's explicit directly applicable formula, constant or rule is L3; a range, board observation or external reference is L2; unsupported borrowing is L1. |
| Objective | Reconcile the complete finite V30 Board address map against the local Board routes, identify any real finite receiver omission, and preserve the two known non-finite receivers (COPX-D2 and sprite blend) without guessing behavior. |
| Non-goals | No external source/table/data import, ROM/PAL operation, generic board framework, guest behavior claim, raster retune, COPX attachment, sprite blend implementation, or release artifact. |
| Reference Baseline | Local `myraidenii_core_board` owns the selected V30 memory and device routes. The inspected external Raiden II map is a permitted L2 address-ownership reference, not a primary hardware manual or behavioral specification. |
| Candidate Proposal | Enumerate the external map's finite route classes, inspect the corresponding local Board reader/writer paths and tests, then classify each as equivalent, intentionally unimplemented with an existing owner, or a newly finite receiver. Only the last case transfers to a later implementation S with its own bounded contract. |
| Files And ABI Surface | Expected `docs/myraidenii/states/CURRENT.md`, one evidence record and its index only. No source/test/build/API/asset/artifact change is admitted by this audit packet. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding and Source Policy; shared Execution and Documentation rules. Evidence grades follow the owner-defined L3/L2/L1 rule exactly. |
| Verification | Inspect local Board routes and unit coverage; inspect the pinned external map only as L2; reconcile ranges/widths/read-write direction; run documentation governance, whitespace and diff review. |
| Expected Markers | A complete disposition table with no undocumented map-class difference; either no finite omission or a named later receiver with owner and boundary. |
| Asset Needs | None. No payload is downloaded, extracted, logged or retained. |
| Reporting Requirements | State every unresolved route class, its grade and reason. Explicitly distinguish address ownership from operation semantics and avoid any L3 claim from the external reference. |
| Stop Conditions | Any need to infer a formula/constant/semantics from the map, copy/transliterate external code or tables, attach COPX without request/index/result semantics, or alter production behavior stops this S and transfers the receiver. |
| Exit Criteria | Every finite map class is reconciled, evidence grades are correct, any real receiver is explicitly transferred, and governance checks pass. |
| Original Owner Request | Continue under the strict evidence definition: direct explicit primary-manual-PDF constants/formulas/rules are L3; external/range/board evidence is L2; unsupported borrowing is L1. |
| Similar-Issue Sweep | Inspect both read and write paths, byte/word lane handling, local no-op/failure gaps, and existing Board unit tests rather than comparing only address labels. |

## M1 T7 S13 Closure

S13 is closed with no source, test, ABI, asset or artifact change.  The
external FPGA reference independently confirms the existing L2 cadence after
clock-domain conversion: its 8 MHz pixel clock and its 64 MHz, 4096-cycle
renderer line are both the local 64-us line interval.  The local 16 MHz Board
axis must therefore retain 1024 ticks/line.  This is not L3 hardware timing,
nor a sprite/COPX/gameplay qualification.  See [S13 evidence](../etc/evidence/t7-s13-raster-cadence-reconciliation.md).

## Archived Packet — M1 T7 S13

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S13 follows closed S12. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII work and reaffirmed the L3/L2/L1 rule: only an inspected primary-manual PDF's directly applicable formula, constant or rule is L3; a range, board observation or external reference is L2; an unsupported local approximation is L1. |
| Objective | Reconcile the existing local video-raster cadence against an independently inspected external L2 hardware implementation, and determine whether a concrete timing repair is warranted without importing source, tables or protected content. |
| Non-goals | No third-party code/table import, no ROM/PAL acquisition or retention, no sprite-blend implementation, no COPX-D2 attachment, no new timer/worker/frame path, no release claim and no change merely to match an external implementation's internal clock labels. |
| Reference Baseline | Local Video advances a 16 MHz nominal Board axis by 1024 ticks per 512-pixel line, for 282 lines/frame and VBlank after 240 lines. The inspected external FPGA reference reports an 8 MHz pixel clock, 512 pixels/line, 282 lines/frame and separately counts 4096 cycles/line on its 64 MHz internal renderer clock. |
| Candidate Proposal | Independently calculate each source's line/frame duration and only modify local timing if their physical-duration contracts disagree. Record the exact grade and keep the current implementation unchanged when they agree. |
| Files And ABI Surface | Expected only `docs/myraidenii/states/CURRENT.md`, `docs/myraidenii/etc/evidence/` and its index. No source/test/build/API/asset/artifact change is admitted. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution and Documentation rules. L3/L2/L1 labels must match the owner's definition; source policy forbids external code/table/data import. |
| Verification | Inspect the current Video constants and external published clock statements; calculate line/frame/VBlank duration independently; run documentation governance, whitespace and diff review. |
| Expected Markers | A finite conclusion that the local cadence either differs with a named owner or already represents the same duration through a different clock axis. No unsupported timing-grade promotion. |
| Asset Needs | None. External web/source inspection is read-only; no external payload is downloaded or retained. |
| Reporting Requirements | State the two clock-domain calculations, evidence grade and whether code changed. Explicitly distinguish the external internal renderer clock from Board timing. |
| Stop Conditions | Any need to copy/transliterate external HDL/code/table, claim a primary-manual fact, change blend/COPX semantics, or infer a guest checkpoint stops this S and transfers the receiver. |
| Exit Criteria | The cadence relation is documented with exact arithmetic and grade; any justified repair has an identified owner, otherwise no production code changes; governance checks pass. |
| Original Owner Request | Continue under the rule that only a direct explicit primary-manual-PDF formula/constant/rule is L3, external/range evidence is L2, and unsupported borrowing is L1. |
| Similar-Issue Sweep | Inspect existing local raster comments/constants and the external reference's separately stated pixel, line, frame and internal-clock values; reject any conflation of clock domains. |

## M1 T7 S12 Closure

S12 is closed with no source change. Current design and source-map authorities
now name the existing Core, Machine and Product implementations without
promoting their bounded evidence to gameplay or release qualification. The
active T7 receivers, including COPX-D2 and sprite blend fidelity, remain open.
See [S12 evidence](../etc/evidence/t7-s12-current-authority-reconciliation.md).

## Archived Packet — M1 T7 S12

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S12 follows closed S11. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII work under the established L3/L2/L1 evidence definition. This packet corrects current-authority documentation only; it does not upgrade any evidence grade or runtime qualification. |
| Objective | Reconcile current MyRaidenII design/source-map documentation with the existing Product -> Machine -> Core implementation, while retaining the active T7 gameplay/release gaps exactly as unqualified. |
| Non-goals | No production/test/build/API/asset change, no historical-record rewrite, no executable rebuild, no ROM/PAL operation, no claim that composition, bounded startup or a native frame proves gameplay. |
| Reference Baseline | `src/myraidenii/CMakeLists.txt` owns active Core, Machine and Product subcomponents; their corresponding unit roots are registered. Current design/source-map text still describes those paths as future or unimplemented, which can misdirect later qualification work. |
| Candidate Proposal | Correct only present-tense architecture, coding, roadmap and source-root statements. Preserve historical proposal records and explicitly distinguish implemented finite Board/Video/Sound/Product mechanisms from pending external-ROM gameplay, COPX and blend-fidelity qualification. |
| Files And ABI Surface | Expected only `docs/myraidenii/design/`, `docs/myraidenii/states/CURRENT.md`, `src/myraidenii/README.md` and one evidence record. No source ABI or artifact changes. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Documentation and Execution rules. Current design documentation remains authority; history remains evidence. |
| Verification | Compare each amended statement against current source/CMake ownership and existing closure records; run documentation governance, whitespace and diff review. |
| Expected Markers | No current authority says Product/configuration/controls or the local Board Video/Sound path is absent; no current authority calls T7's required gameplay/release evidence complete. |
| Asset Needs | None. |
| Reporting Requirements | List corrected current statements and retained qualification gaps. Do not quote or retain protected content. |
| Stop Conditions | Any required source change, historical correction, Shared change, evidence-grade promotion or game-behavior claim stops this packet. |
| Exit Criteria | Current-source documentation agrees with the active source graph and current task state; governance checks pass; history is unchanged. |
| Original Owner Request | Continue implementation under the strict rule: only an inspected primary-manual PDF's direct formula/constant/rule is L3; external reference/runtime evidence is L2; unsupported local behavior is L1. |
| Similar-Issue Sweep | Search current design/source-map authorities for stale future/unimplemented wording and retain it only when it names a real open receiver. |

## M1 T7 S11 Closure

S11 is closed with no source change.  The single bounded external MAME
reference launch stopped before game execution because the owner archive lacks
two MAME-required binary PAL dumps.  The archive's JED is not a substitute and
was not used as one.  This L2 asset prerequisite neither proves a local defect
nor changes the selected Board contract; its owned external output was removed.
See [S11 evidence](../etc/evidence/t7-s11-mame-reference-prerequisite.md).

## Archived Packet — M1 T7 S11

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S11 follows closed S10. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation and restated the evidence rule: only a directly applicable explicit formula, constant or rule from an inspected primary manual PDF is L3; external implementations, board observations and ranges are L2; unsupported local choices are L1. The owner permits MAME as an external L2 runtime reference only. |
| Objective | Run the owner-supplied selected archive once through the already-present external MAME binary in a finite isolated observation, to distinguish a local early-startup limitation from a reference startup/environment result without importing code or protected payload. |
| Non-goals | No MAME code/table/data import, no ROM extraction retained in the repository, no source-model change, no claimed gameplay qualification, no screenshot/audio dump, no Shared change and no reference-run dependency. |
| Reference Baseline | The local selected-set Probe reaches its bounded 20M-instruction budget without a terminal CPU/COP/control error but cannot label a guest checkpoint. MAME's current Raiden II driver is an allowed L2 external reference, not an L3 hardware authority. |
| Candidate Proposal | Launch the existing external MAME executable with `O:\\assets\\raidenii\\raiden2.zip` available only through its ROM search path; direct all MAME configuration, NVRAM, snapshots and logs to a fresh owner-managed directory below `O:\\assets\\media-myraidenii\\`; use a finite wall-clock budget and remove generated data afterward. Record only neutral process/window/exit facts. |
| Files And ABI Surface | Expected only Current and one evidence record. No source, test, public API, build, executable or shared-component change is admitted. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Document rules. Every reference-run observation is L2. |
| Verification | Verify the selected archive identity before launch; verify the MAME executable identity/version; make one bounded run; wait for owned process exit; confirm all generated output remained below the declared external root; remove it; run documentation governance, whitespace and diff checks. |
| Expected Markers | A finite MAME process result or concrete owned startup error, with no repository files or protected payload retained. The result may establish only that this external reference did or did not remain alive during the finite observation. |
| Asset Needs | Read-only `O:\\assets\\raidenii\\raiden2.zip`; owned temporary MAME output only below `O:\\assets\\media-myraidenii\\t7-s11-mame\\`, removed before closure. |
| Reporting Requirements | State exact external executable/version, archive identity, elapsed budget and process result; do not log ROM bytes, infer a hardware timing fact, or conflate an external result with local qualification. |
| Stop Conditions | Any need to copy/provide MAME source, retain a ROM/config/snapshot outside the owned external root, alter local production behavior, add an unbounded trace, or claim title/gameplay from process survival stops this packet. |
| Exit Criteria | One finite reference observation is recorded or a concrete owned prerequisite failure is documented; all generated external data is removed and no runnable source claim is changed. |
| Original Owner Request | Continue under the strict L3/L2/L1 definition: only an inspected primary manual PDF's explicit applicable formula/constant/rule is L3; external references, ranges and runtime observations are L2; unsupported local borrowing is L1. |
| Similar-Issue Sweep | Check that configuration/log/snapshot paths are all external and owned, that no reference result enters source behavior, and that archive contents are never printed or retained. |

## M1 T7 S10 Closure

S10 is closed with no source change.  Video has one existing sprite-flags owner
and no hidden blend path, but the external L2 reference selects its half-alpha
operation through a non-importable reference colour table.  Without a Board
selection contract or non-ROM oracle, a local implementation would be L1
guesswork; the fidelity receiver remains explicitly deferred.  See [S10 evidence](../etc/evidence/t7-s10-sprite-blend-contract-review.md).

## M1 T7 S9 Closure

S9 is closed without a source change.  The existing staged Probe completed its
maximum 20M-instruction held-control budget identically on x64 and x86, with
no CPU/COP/control terminal and no retained staging files.  This is L2
determinism evidence only, not a game-start or timing result; another longer
run would not select a finite receiver.  See [S9 evidence](../etc/evidence/t7-s9-maximum-budget-probe.md).

## M1 T7 S8 Closure

S8 is closed with no production change.  It repeated the COPX-D2 source
sweep under the owner-restated evidence grades and found only L2 identity/
board-observation facts, not a finite Board receiver contract.  The separate
image therefore remains deliberately unconfigured and deferred rather than
being represented by a misleading path-only input.  See [S8 evidence](../etc/evidence/t7-s8-copx-source-sweep.md).

## Archived Packet — M1 T7 S7

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S7 follows closed S6. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued MyRaidenII implementation and established the strict evidence grades: only an inspected primary manual PDF's directly applicable formula, constant or rule is L3; external references/ranges/runtime observations are L2; unsupported local choices are L1. |
| Objective | Make the existing external selected-set probe's bounded instruction budget explicit and safely variable, then observe a longer identical selected-set run on both widths without converting elapsed diagnostic work into a guest-hardware timing claim. |
| Non-goals | No CPU/Board/Sound/Video model change, ROM import/retention, trace/screenshot/PCM dump, new input path, COPX behavior, playable-game claim or release artifact. |
| Reference Baseline | The current probe always executes a fixed two-million-instruction budget. Its aggregate output proves a nonfaulted bounded run, but cannot distinguish a later guest checkpoint from a missing receiver. |
| Candidate Proposal | Preserve the two-million default. Add one strictly parsed optional budget argument capped at a finite diagnostic maximum; have the existing staging wrapper pass it only in Probe mode. Output the requested budget with existing aggregate metadata. |
| Files And ABI Surface | Expected only the MyRaidenII integration probe, its existing staging tool, Current and one evidence record. No public API or Shared/Product/Machine/Core ABI changes. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding and Source Policy; shared Execution, Architecture, Coding and Document rules. The budget cap is L1 containment policy. Runtime results are L2 and cannot establish physical timing or gameplay. |
| Verification | Build the existing probe for both widths; prove default compatibility and invalid-budget rejection; run exactly one longer owner-input probe per width through the existing verifier/staging route; run complete repository-only unit selection per width; verify cleanup, documents and diff. |
| Expected Markers | Default output retains two-million budget; invalid input is rejected before image loading; both long runs report the same requested/executed budget or a concrete owned terminal result; staging remains empty. |
| Asset Needs | Read-only `O:\\assets\\raidenii\\raiden2.zip`; temporary files remain only below `O:\\assets\\raidenii\\myraidenii-diagnostics\\` and are removed. |
| Reporting Requirements | Separate the L1 diagnostic budget choice from L2 runtime observations; report both widths, terminal reason, aggregate frame/PCM metadata and all nonclaims. |
| Stop Conditions | A need for unbounded execution/trace, retained payload, a guest behavior change, Shared change, inferred timing constant or unsupported production receiver stops this packet. |
| Exit Criteria | The probe remains one bounded diagnostic with default compatibility; both widths complete the one longer observation or expose a concrete owned terminal; cleanup and applicable tests pass. |
| Original Owner Request | Continue under the strict L3/L2/L1 definition: only an inspected primary manual PDF's explicit applicable formula/constant/rule is L3; external references, ranges and runtime observations are L2; unsupported borrowing is L1. |
| Similar-Issue Sweep | Check every external diagnostic argument is bounded and parsed once, staging still validates before extraction, and no changed output exposes protected content. |

## M1 T7 S7 Closure

S7 is closed.  The one selected-set Probe now accepts an explicit bounded
instruction budget while retaining its two-million default and one execution
route.  A five-million held-control observation completed with identical x64
and x86 aggregates and no terminal CPU, COP or control fault.  The budget is
L1 containment policy and the run is L2 only; neither is a game/hardware timing
or gameplay claim.  Existing complete repository unit selections from S6 remain
valid because S7 changes only the opt-in integration Probe and its wrapper; the
affected Probe was rebuilt on both widths and invalid-input handling was
executed on both.  See [S7 evidence](../etc/evidence/t7-s7-bounded-budget.md).

## Archived Packet — M1 T7 S6

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S6 follows closed S5. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continuation and clarified the evidence-grade rule: only an inspected primary manual PDF with a directly applicable explicit formula, constant or rule is L3; ranges, external emulators and runtime observations are L2; unsupported local approximations are L1. |
| Objective | Qualify the already implemented Product composition through a bounded, external selected-set Window launch, then determine whether the existing KVM input path can be observed without inventing a gameplay or hardware claim. |
| Non-goals | No ROM import/embedding, external-source import, COPX model, protection bypass, Shared change, synthetic title/gameplay success, release deployment or claim that a Window observation proves game correctness. |
| Reference Baseline | S1/S4 exercised the Core/Machine selected-set probe only; S2/S3 established a bounded Product launch and optional host PCM endpoint. Product remains Window-only and owns no alternative input route. |
| Candidate Proposal | Add only the minimum reproducible external staging/launch support needed to place the existing Product executable, its adjacent lowercase INI and the twelve already validated external inputs in one temporary owner-managed directory. Observe one bounded launch per width and, when a Window is available, use existing KVM input only; retain no payload and clean the stage. |
| Files And ABI Surface | Expected MyRaidenII tool/test/evidence/current files only. Product/Machine/Core/Shared ABI changes require a separately evidenced defect. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Document rules. All runtime and external-reference conclusions are L2 unless an inspected primary manual PDF directly supplies the applicable rule. |
| Verification | Verify archive identity before staging; build existing Product once per width; check generated INI uses only adjacent relative filenames; bounded process/Window observation and owned-process cleanup per width; documentation/governance/whitespace/diff review. This is external integration evidence, not a CTest or release qualification. |
| Expected Markers | Product locates `myraidenii.ini`, validates all twelve images, remains alive through the bounded observation or yields a concrete owned failure; no stage remains after cleanup. Any visible input observation records only host-to-KVM delivery, not gameplay response. |
| Asset Needs | Read-only `O:\\assets\\raidenii\\raiden2.zip`; temporary input extraction only under `O:\\assets\\raidenii\\myraidenii-diagnostics\\`, removed after the owned process exits. |
| Reporting Requirements | Record commands, widths, staging cleanup, Product exit/Window disposition and exact evidence grade. Distinguish a UI/input observation from guest title, coin/start, sound or stage qualification. |
| Stop Conditions | A retained protected payload, a need to modify Shared contracts, a need for a guessed Board behavior, an unbounded process/trace, or a launch failure whose owner is outside Product/Machine stops this packet and records the receiver. |
| Exit Criteria | Both widths have a bounded real-Product launch result with safe cleanup; any observed input fact is bounded and accurately graded; no unsupported behavior or release claim is introduced. |
| Original Owner Request | Continue under the strict L3/L2/L1 definition: only an inspected primary manual PDF's explicit applicable formula/constant/rule is L3; external references, ranges and runtime observations are L2; unsupported borrowing is L1. |
| Similar-Issue Sweep | Verify all Product configuration paths use the adjacent INI/base directory, both widths use the same image-role transaction, and no diagnostic leaves ROM data, configs or child processes behind. |

## M1 T7 S6 Closure

S6 is closed.  The selected-set wrapper now owns both its established Probe
route and a bounded Product route without adding another Product loader.  Both
x64 and x86 real Product processes remained live for ten seconds from fresh
adjacent-INI stages and were then stopped and cleaned.  The external stage root
was empty after each run.  Complete repository-only unit selections passed
652/652 on each width; the temporary-junction build-cleanup selftest required
the host execution capability rather than the restricted sandbox.  This is L2
startup evidence only: the desktop automation surface did not expose the native
Product Window, so no visual, host-key, title, gameplay or sound claim is made.
See [S6 evidence](../etc/evidence/t7-s6-product-launch.md).

## Archived Packet — M1 T7 S5

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S5 follows closed S4. One session performs coordinator and executor roles. |
| Admission And Approval | The owner instructed continued work under the strict L3/L2/L1 definition and expressly permits external emulator implementations as L2 references. The source policy still prohibits copying/transliterating MAME code, tables or ROM data. |
| Objective | Establish whether the selected set's separately inventoried COPX image has a concrete, independently implementable Board consumer contract, or record a precise deferral instead of adding a path-only image role. |
| Non-goals | No MAME source/data import, no ROM embedding/retention, no guessed lookup function, no configuration role with no Board consumer, no protection bypass, no Shared change, and no release/gameplay claim. |
| Reference Baseline | The archive inventory identifies `copx-d2.u0313` as a 262144-byte runtime image that current Machine configuration does not consume. S4 proves the twelve-image route has no immediate bounded control fault, but not that the COPX-dependent behavior is complete. |
| Candidate Proposal | Inspect the already available external L2 reference only to determine whether it supplies a finite COPX access contract. Cross-check our Board/COP address ownership and consumer paths. If no exact independently implementable contract exists, retain the image as a documented deferred receiver and add no inert configuration/API path. |
| Files And ABI Surface | Expected Current/evidence/TODO only. Any production/test/API change requires a concrete consumer contract and a new bounded implementation packet. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Document rules. Only an inspected primary-manual PDF's explicit applicable rule/formula/constant may be L3. The external reference and observed ROM identity are L2; any unsupported local model would be L1. |
| Verification | Static ownership/call-path audit, external-reference provenance record without copying source/data, Current/TODO/documentation gates and diff review. No CTest or binary deployment is claimed for a research-only packet. |
| Expected Markers | Either one finite Board-owned consumer contract that can be independently implemented later, or a written L2 deferral explaining why the role must not yet be passed through Machine/Board. |
| Asset Needs | Read-only metadata already recorded for `O:\\assets\\raidenii\\raiden2.zip`; no extraction is needed. The external source reference remains outside the repository and is not a dependency. |
| Reporting Requirements | Separate the exact L2 facts from speculation, name every current COPX absence point, state why a path-only input would be false support, and place the concrete deferred receiver in TODO if no consumer is available. |
| Stop Conditions | A request to copy/transliterate external source or tables, retain external payload, claim L3 without a primary manual PDF, add a guessed model, or modify a Shared contract stops this packet. |
| Exit Criteria | COPX ownership is either tied to a finite later receiver or truthfully deferred; no inert code path or unsupported behavior enters the product. |
| Original Owner Request | Continue under the strict definition: only an inspected primary-manual PDF's explicit applicable formula/constant/rule is L3; an external reference, range or runtime observation is L2; unsupported local borrowing is L1. |
| Similar-Issue Sweep | Review every selected image role for a complete Machine-to-Board consumer and distinguish a verified input identity from an implemented hardware behavior. |

## M1 T7 S5 Closure

S5 is closed.  The current twelve-role Machine transaction and Board COP have
no hidden COPX consumer.  The inspected external L2 source confirms the
separate 262144-byte image identity but exposes no finite access contract and
describes its purpose tentatively.  The image therefore remains an explicit
High-priority Board/COP receiver in TODO rather than an inert configuration
role or guessed lookup model.  See
[S5 evidence](../etc/evidence/t7-s5-copx-receiver-review.md).

## Archived Packet — M1 T7 S4

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S4 follows archived S3. One session performs coordinator and executor roles. |
| Admission And Approval | The owner instructed continuation under the strict L3/L2/L1 evidence definition and permanently approved ordinary in-scope MyRaidenII work. No Shared change, ROM import, external-source import or artifact deployment is admitted. |
| Objective | Exercise the already implemented Coin 1 and Start 1 Board-control path through the existing bounded selected-set startup probe, once per host width, and record whether it preserves the established non-faulted bounded result. |
| Non-goals | No claim of title/attract/gameplay/stage qualification; no automated host keyboard/window test; no new controller mapping, ROM reader, COPX integration, protection model, video/audio fidelity change, raw trace, screenshot or binary release. |
| Reference Baseline | S1 established the neutral twelve-image selected-set probe on both widths. The probe already owns an opt-in `--coin-start-held` path that calls the public Board controls before its bounded execution; Core and Machine units separately cover the control mapping. |
| Candidate Proposal | Reuse that exact probe and external staging wrapper with `--coin-start-held`. Compare its terminal reason, fault observation, control-failure observation and published frame/PCM metadata with S1, then delete staging. A successful bounded run establishes only that the current selected control path does not immediately fault this bounded external-input route. |
| Files And ABI Surface | Expected only Current and a new MyRaidenII evidence record. No production, test, public API, build, ROM/archive, shared-component or asset change. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Document rules. This is L2 because it uses owner-supplied runtime input; only an inspected primary-manual PDF with an explicit applicable rule/formula/constant can establish L3. |
| Verification | Build the existing probe only if needed, verify the unchanged inventory once, run the bounded wrapper once on x64 and once on x86, verify staging cleanup, then perform documentation/whitespace/diff review. This is an opt-in diagnostic, not a CTest or release qualification. |
| Expected Markers | `coin-start-held=1`, no reported CPU/COP/control terminal fault, one bounded budget result per width and an empty external staging root after each run. |
| Asset Needs | Read-only `O:\\assets\\raidenii\\raiden2.zip`; temporary files only under `O:\\assets\\raidenii\\myraidenii-diagnostics\\` and removed by the existing wrapper. |
| Reporting Requirements | Preserve output without protected payload, label it L2, compare it to S1 without claiming equivalence to real user input or gameplay, and state the still-unresolved COPX ownership separately. |
| Stop Conditions | Identity failure, retained payload, a need to alter Board behavior/controls or external source, nonempty staging residue, or a terminal fault transfers the concrete receiver to a later packet. |
| Exit Criteria | Both widths complete the existing bounded control diagnostic, staging is clean, no source change is needed, and evidence truthfully states its narrow L2 scope. |
| Original Owner Request | Continue under the strict definition: only an inspected primary-manual PDF's explicit applicable formula/constant/rule is L3; an external reference, range or runtime observation is L2; unsupported local borrowing is L1. |
| Similar-Issue Sweep | Check that the wrapper stages only declared roles, control assertions are not mistaken for host input, external paths are bounded/read-only and cleanup remains complete. |

## Archived Packet — M1 T7 S3

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S3 receives the precise S2 real-Product early-exit outcome. One session performs coordinator and executor roles. |
| Admission And Approval | The owner instructed continuation, previously required host mute/endpoint absence not to make testability depend on physical audio, and permanently approved ordinary in-scope MyRaidenII changes. No Shared change is admitted. |
| Objective | Make the MyRaidenII Machine's existing Board PCM bridge optional when Lib cannot create a host endpoint, while retaining the one Board PCM drain route and preventing endpoint absence from stopping the emulator. |
| Non-goals | No audio synthesizer, alternate mixer, endpoint retry/recovery framework, second queue/thread, Shared API, ROM/archive reader, release artifact, audio-fidelity claim or hardware timing change. |
| Reference Baseline | S2's verified external Product bundle exited before the ten-second observation. Product constructs Lib PCM before Machine; Machine and its Audio bridge currently require a non-null stream and unconditionally call stream methods. The Board already owns produced PCM; missing host output is a host capability condition, not a guest-board state change. |
| Candidate Proposal | Keep one Machine Audio bridge. Let it accept a null host stream and drain/discard Board PCM locally; all stream operations become conditional on the existing borrowed stream. Product treats only `IO_ERROR`/`UNSUPPORTED` from stream creation as the no-endpoint mode, while other creation failures remain fatal. No public function/type is added. |
| Files And ABI Surface | Expected only `src/myraidenii/product/`, `src/myraidenii/machine/`, their existing unit tests, Current and evidence. Existing signatures remain; their null-stream behavior is clarified and tested. No Lib/Emulator/X86/Core/asset/ROM/external source change. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Document rules. This host-fallback policy is L1: no primary manual or external model establishes a Raiden II endpoint requirement. |
| Verification | Focused existing Machine audio/driver and Product composition tests plus complete MyRaidenII unit selection on x64/x86. Re-run the bounded external Product launch only after production tests pass, then inspect cleanup. |
| Expected Markers | Exactly one Audio bridge; null stream never reaches a Lib stream operation; Board PCM is still consumed; non-endpoint failures remain fatal; normal stream behavior is unchanged. |
| Asset Needs | The same read-only owner archive only for the final external launch repro. Temporary files stay beneath the external diagnostic root and are removed. |
| Reporting Requirements | Report the exact fallback statuses, paths that remain fatal, test deltas, actual launch disposition and L1 limitation. |
| Stop Conditions | Need for a Shared audio contract, retained external payload, second host audio route, retry service, or a host failure outside the two existing endpoint-unavailable statuses stops and transfers the gap. |
| Exit Criteria | Both unit widths prove the optional-output path and retained normal path; the external Product launch is rechecked; no duplicate audio path or host-dependent startup failure remains for the identified statuses. |
| Original Owner Request | Continue MyRaidenII under the strict L3/L2/L1 definition: only an inspected primary-manual PDF's explicit applicable formula/constant/rule is L3; range/reference facts are L2; unsupported borrowing is L1. |
| Similar-Issue Sweep | Check configuration filename/case, relative-path base, image role coverage, process ownership, temporary-root safety and cleanup; do not retain protected bytes in build/repository locations. |

## M1 T7 S4 Closure

S4 is closed.  The existing bounded selected-set probe accepted its direct
Coin 1/Start 1 request on x64 and x86 without a CPU, COP or unowned-control
terminal fault; both runs reached the normal two-million-instruction budget.
Its frame/PCM observations matched S1, and the external staging root was
empty after each run.  This is L2 evidence only: it demonstrates neither
host input delivery nor a playable credit/start sequence.  The separate COPX
image remains an explicit later Board-ownership receiver; no speculative ROM
input or lookup model was added.  See
[S4 evidence](../etc/evidence/t7-s4-selected-set-controls.md).

## M1 T7 S2 Closure

S2 verified the real Product path uses the adjacent lower-case INI and temporary
selected image bundle, but both widths exited before the ten-second observation
with code 1.  The bundle was removed in every case.  Product currently
collapses construction failure to the process result, so S2 does not claim the
specific internal status; its construction-order review identifies the
mandatory host PCM stream as the next bounded local receiver.  See S3 for the
repair and recheck; no external payload or release artifact was retained.

## Archived Packet — M1 T7 S1

| Field | Required record |
| --- | --- |
| Identifier Mode | New qualification task; S1 is its bounded external-input startup diagnostic. One session performs coordinator and executor roles. |
| Admission And Approval | The owner accepted continuation of MyRaidenII implementation, supplied the existing `O:\\assets\\raidenii\\raiden2.zip` input, and authorized external emulator behavior only as L2. The source policy permits bounded read-only selected-set diagnostics; no protected data may enter the repository. |
| Objective | Re-run the existing verified selected-set startup probe through the actual current Core/Machine graph, record its first terminal or bounded-budget outcome, and reconcile the result with the qualification ledger. |
| Non-goals | No ROM download/import/embedding, archive runtime reader, Product release INI, executable deployment, source derivation, trace/pixel/sample dump, game-completion claim, or evidence-grade promotion. |
| Reference Baseline | T1's checked inventory identifies the owner-supplied archive and its 12 runtime roles. T6 supplies the one configuration/Product path but has not claimed a runnable release. `Invoke-SelectedSetStartupProbe.ps1` already validates then stages a short-lived external input bundle for the existing diagnostic executable. |
| Candidate Proposal | Build the existing x64/x86 startup probe from the stable Ninja graph, run the existing inventory verifier and staging wrapper once per width against the unchanged owner archive, retain only its bounded neutral output/evidence, and clean the generated external staging directory. Treat any resulting fault as a receiver ledger fact, not an opportunity to invent a device model. |
| Files And ABI Surface | Expected only MyRaidenII Current/evidence/queue records unless diagnostic evidence identifies an already-approved bounded receiver. No production/test/API/build/asset/ROM/external source file change is admitted in S1. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Document rules. L3 requires an inspected primary-manual PDF with an explicit applicable formula/constant/rule. External observations are L2; unsupported local behavior is L1. |
| Verification | Existing inventory verifier plus existing selected-set startup probe on x64/x86; source-policy review; staging cleanup verification; documentation, whitespace and diff review. This is an opt-in diagnostic, not a CTest result. |
| Expected Markers | One verified archive identity, twelve runtime image roles, temporary files only under the external diagnostic root, one bounded probe per width, no payload retained, and a precise terminal/budget disposition. |
| Asset Needs | Read-only owner-supplied `O:\\assets\\raidenii\\raiden2.zip`; generated staging/log output may exist only under `O:\\assets\\raidenii\\myraidenii-diagnostics\\` and must not become tracked data. |
| Reporting Requirements | Record command identities, archive identity check, bounded neutral results, cleanup state, grade limits, and whether a concrete existing receiver is eligible for a later S. |
| Stop Conditions | Archive identity failure, a request to retain protected payload, a need to modify Shared/external code, or a result requiring an unapproved Board/CPU model stops and transfers the gap. |
| Exit Criteria | Both widths complete the existing bounded diagnostic using verified external inputs; no protected payload or misleading release claim remains; the next receiver boundary is explicitly accepted, deferred, or refused. |
| Original Owner Request | Continue MyRaidenII under the strict grade definition: only an inspected primary-manual PDF's explicit applicable formula/constant/rule is L3; range/reference facts are L2; unsupported borrowing is L1. |
| Similar-Issue Sweep | Check every external path, archive handle, temporary extraction location and output record for payload retention, working-directory dependence, unbounded trace output, and false L3 language. |

## Archived Packet — M1 T6 S3

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S3 follows accepted S2 commit `2c0796648`. One session performs coordinator and executor roles. |
| Admission And Approval | The owner accepted M1 Product work, delegated ordinary same-T S planning, and instructed continuation on 2026-10-20. No Shared change, protected input, third-party source import, asset deployment, or executable release is admitted. |
| Objective | Add the one real MyRaidenII process entry and local executable target that invoke the established Product configuration and composition path. |
| Non-goals | No INI template, ROM/archive opening, release artifact, deployment, snapshot/debug implementation, console graphics fallback, new lifecycle path, Shared/Core/Machine API or external-source import. |
| Reference Baseline | S1 supplies the one Product composition owner; S2 supplies its one monitor/hotkey policy. Configuration already resolves exactly the adjacent lowercase `myraidenii.ini`; Machine remains the one image transaction owner. |
| Candidate Proposal | Add a narrow `main.c` that loads the existing Product configuration and invokes the existing Product composition. Add one local executable CMake target linking the existing Product library. It creates no second configuration, ownership or runtime route and is not copied to Assets until a separately qualified external configuration/artifact packet. |
| Files And ABI Surface | Expected only `src/myraidenii/product/main.c`, its CMake declaration, Current and S evidence. No public API, Shared/Core/Machine/test/asset/ROM/external repository file change is expected. |
| Applicable Rules | MyRaidenII guide; Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Document rules. Product -> Machine -> Core remains the only application direction. L3 requires an inspected primary-manual PDF with the explicit applicable fact; external evidence is L2; local policy is L1. |
| Verification | Configure/build the actual entry target on x64/x86, then rerun the complete MyRaidenII unit selection on both widths plus documentation/whitespace/diff review. No external-ROM, desktop, executable deployment or gameplay claim. |
| Expected Markers | One `main`, one configuration load, one Product run, one executable target and no asset-copy/post-build release command. |
| Asset Needs | None. The owner-supplied external selected-set archive remains unopened and read-only. The required adjacent INI and individual ROM files are not invented or committed. |
| Reporting Requirements | Report entry/control-flow ownership, build names, tests and explicit non-claims. |
| Stop Conditions | A need to parse/archive ROM inputs, add a release INI, deploy an artifact, change a Shared contract, alter Machine/Core, or claim successful guest startup stops and transfers the gap. |
| Exit Criteria | The build contains one real process entry into the existing Product route on both widths; it introduces no duplicate configuration/composition path and all scoped checks pass. |
| Original Owner Request | Continue MyRaidenII under the strict grade definition: L3 only for an inspected primary-manual PDF's explicit applicable formula/constant/rule; reference/range evidence is L2; unsupported local policy is L1. |
| Similar-Issue Sweep | Review MyRaidenII for duplicate `main`, configuration-load or composition-run paths and ensure the target does not deploy an executable, INI or protected payload. |

## Archived Packet — M1 T6 S1

| Field | Required record |
| --- | --- |
| Identifier Mode | New implementation task; T6 is allocated from the head Product candidate after T5 closed. S1 is the first bounded composition increment. One session performs coordinator and executor roles. |
| Admission And Approval | The owner accepted M1 Product work in the queue and instructed continuation on 2026-10-20. Ordinary in-scope S planning and implementation are delegated. No Shared change, protected payload import, or source-license exception is admitted. |
| Objective | Establish the one MyRaidenII Product-owned composition context that consumes the existing parsed configuration and Machine image transaction, constructs the existing Core Board and Machine driver, and supplies that one owned Machine to Emulator Product. |
| Non-goals | No second executor, Session provider, audio route, renderer, ZIP reader, ROM embedding, command grammar, snapshot/debug implementation, gameplay claim, App artifact, or Shared API change. |
| Reference Baseline | T5 S16 parses the fixed adjacent INI; T5 S17 materializes/validates the complete external image bundle; T5 closes the sole Board-to-Machine PCM bridge and one Emulator Machine driver. Emulator Product already owns composition, Session, UI creation and teardown. |
| Candidate Proposal | Add a cohesive Product composition owner and the minimum configuration-directory fact needed to pass the already parsed path set to Machine. It creates Board from the one complete image bundle, creates the existing Machine driver, copies its existing driver descriptor into `emulator_product_machine`, and lets `emulator_product_run()` own the neutral composition lifetime. Bind/unbind only establishes the required opaque Emulator Machine borrow. |
| Files And ABI Surface | Expected: `src/myraidenii/product/` and matching `test/myraidenii/unit/product/`, its CMake/manifest and MyRaidenII records. Product config may gain a copied INI-directory output required by the existing Machine transaction. Existing public Emulator, Machine and Core interfaces are consumed unchanged. |
| Applicable Rules | MyRaidenII guide; Architecture, Coding, UI and Source Policy; shared Execution, Architecture, Coding and Document rules. Product -> Machine -> Core remains the only dependency direction. L3 requires an inspected primary-manual PDF with the explicit applicable rule; reference/range facts are L2; unsupported local decisions are L1. |
| Verification | Before S1 closure: focused Product composition/configuration unit tests on x64/x86, complete MyRaidenII unit selection on x64/x86, manifest/whitespace/documentation gates, and actual diff/ownership review. No external-ROM desktop or EXE qualification is claimed by S1. |
| Expected Markers | One Product context owns images, Board and Machine until Emulator Product has completed ordered teardown; one existing driver descriptor; one bind/revoke link; failed construction leaves no candidate reachable; no Product-to-Core file route or second Session/worker. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip` remains read-only and unused by S1 unit work. No asset is copied, retained or committed. |
| Reporting Requirements | Record actual files/API delta, composition/cleanup order, source-grade classifications, test results, retained single paths and explicit non-claims. |
| Stop Conditions | A need for Shared change, archive decoding, payload retention, public Core file API, second execution/session route, protected source import, or evidence-grade escalation stops and transfers the gap. |
| Exit Criteria | The Product has one test-covered composition owner that can construct and cleanly release the existing Machine through Emulator Product without bypassing its lifecycle; all scoped checks pass and no obsolete/parallel route remains. |
| Original Owner Request | Continue MyRaidenII while applying the strict L3/L2/L1 definition: only an inspected primary-manual PDF's explicit applicable formula/constant/rule is L3; range-only/reference evidence is L2; unsupported borrowing is L1. |
| Similar-Issue Sweep | Review all current MyRaidenII Product/Machine construction and cleanup call sites for duplicated path resolution, duplicate resource ownership, direct Core file access, second driver creation, or raw platform/CRT vocabulary. |

## M1 T6 S1 Closure

S1 is closed.  The Product now has exactly one owned construction route from
the runtime configuration through Machine image validation, Board, PCM stream
and Machine driver into Emulator Product.  The matching composition smoke
proves normal bind/revoke/destruction plus image, Machine and configuration
failure boundaries without a test-only production route.  The focused Product
and complete MyRaidenII unit selections pass 12/12 on x64 and x86; the
documentation and whitespace gates pass.  See
[S1 evidence](../etc/evidence/t6-s1-product-composition.md).

T6 remains active.  Later bounded S packets receive the real App entry,
input/hotkey policy and release qualification; they must consume this owner
rather than construct another Board, Machine, Session or PCM path.

## M1 T6 S2 Closure

S2 is closed.  Product now has exactly one generic monitor provider and one
Escape pause-toggle route through the existing Emulator Session/lifecycle
contracts.  Its seven structured help rows describe the existing Machine input
policy without creating a second guest-input or command path.  Fixed snapshot
and debug commands remain honestly unsupported.  Complete MyRaidenII units
pass 12/12 on both x64 and x86, with documentation and whitespace gates
passing.  See [S2 evidence](../etc/evidence/t6-s2-product-monitor-policy.md).

T6 remains active.  A later S must establish the real App entry, adjacent
release configuration and product artifacts before any runnable-product claim.

## M1 T6 S3 Closure

S3 is closed.  `myraidenii-0-0-0006` is the sole process entry and calls the
existing adjacent-INI loader and Product composition exactly once.  It is
configured and linked on x64 and x86, but has no Asset copy command: an
external, user-owned `myraidenii.ini` plus individual ROM inputs remain a
separate release-qualification prerequisite.  No archive or ROM was opened.
Complete MyRaidenII unit selections pass 12/12 on both widths; see
[S3 evidence](../etc/evidence/t6-s3-product-entry.md).

T6 remains active.  A later S must qualify the external release configuration
and artifact workflow without introducing a second configuration or runtime
path.

## M1 T7 S1 Closure

S1 verified the owner-supplied selected set and ran the existing bounded
startup probe once per width.  Both widths reached the same two-million-
instruction budget without CPU, COP or control fault and produced the same
neutral frame/PCM observations.  This is limited L2 execution evidence, not
gameplay, audio-fidelity, desktop or release qualification.  The staging root
was empty after each wrapper run.  See
[S1 evidence](../etc/evidence/t7-s1-selected-set-startup.md).

T7 remains active.  The next packet must address only a concrete, independently
reviewed qualification boundary; it must not reinterpret the bounded probe as
a complete startup or playable-game proof.

## M1 T7 S3 Closure

S3 makes only host PCM output optional.  The same Machine Audio bridge still
consumes Board PCM; it locally discards that data only when Lib reports the
existing endpoint-unavailable statuses during stream creation.  All other
creation failures remain fatal.  Focused and complete MyRaidenII units pass on
both widths, and the real temporary Product launch survived the ten-second
observation on both widths before controlled shutdown/cleanup.  See
[S3 evidence](../etc/evidence/t7-s3-optional-host-audio.md).

T7 remains active.  This removes only host endpoint absence from startup; it
does not qualify audible output, guest input, visuals, gameplay or release.

## M1 T6 Closure

T6 is closed after three bounded deliveries: S1 establishes the single
configuration-to-Board/Machine composition owner; S2 establishes its single
generic monitor and Escape lifecycle route; S3 establishes the sole process
entry and local executable target.  All three retain Product -> Machine -> Core
ownership and consume Emulator contracts unchanged.  No protected input,
external archive, asset deployment, runnable release claim or gameplay claim
entered T6.

The next queued qualification task receives the deliberately separate work:
verified external individual-ROM configuration, production startup, lifecycle
and input observation, release artifacts and owner gameplay acceptance.  It
must not recreate the T6 composition, monitor or entry routes.

## Archived Packet — M1 T5 S18

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S18 follows accepted S17 closure `4c45e54f5`. One session performs coordinator and executor roles. |
| Admission And Approval | The owner’s standing MyRaidenII implementation direction and latest “continue” instruction admit this final bounded T5 closure audit. No source-grade exception is requested. |
| Objective | Reconcile the finite T5 Sound ledger against current source and regressions, close every in-scope Sound/Machine receiver, and explicitly transfer the real user-command qualification to the queued Product task. |
| Non-goals | No new decoder, chip, clock, Product composition, executable, external payload, Shared change, timing-grade upgrade, or playable-game claim. |
| Reference Baseline | S1--S15 implement the one Board transport/time seam, local Z80/device/PCM path, Machine PCM bridge/driver/input adapter, and S16--S17 add strict Product config plus Machine-owned image materialization. |
| Candidate Proposal | Audit the production route and existing tests against the four accepted Sound receivers. Retain one Core Sound owner and one Machine-to-Lib bridge. Transfer only the missing real monitor/input-to-command qualification to the existing Product proposal because no Product composition exists. |
| Files And ABI Surface | Evidence, Current, T5 history/proposal/queue references as needed. No production/test/build/API/asset file is expected to change. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI, Source Policy and shared Execution/Architecture/Coding/Document rules. L3 requires an inspected primary-manual PDF explicit applicable rule; external/reference facts remain L2; unsupported local mechanisms remain L1. |
| Verification | Met: both cached unit targets had no work; full repository-only units pass 651/651 on x64 and x86; selected-set probe passes through the Machine transaction on both widths; documentation governance and whitespace checks pass. |
| Expected Markers | One production Sound owner, one Board transport/time route, one Machine PCM bridge/driver, no direct Product/Core file route, and one named transfer of real command-path qualification to `m1-product.md`. |
| Asset Needs | Existing owner-supplied external `O:\assets\raidenii\raiden2.zip` is read-only, transiently staged only by the existing verified tool, and never committed. |
| Reporting Requirements | Record a finite receiver/disposition ledger, actual run results, retained production route, source grades and explicit Product transfer. |
| Stop Conditions | Need for a new sound contract, Shared change, protected payload, source import, new execution route, or evidence-grade escalation stops and transfers the gap. |
| Exit Criteria | Met: every finite T5 receiver is proven by its owner regression or explicitly transferred to Product; full repository-only dual-width units and the owner-input probe pass; no T5 Sound obligation remains implicit. |
| Original Owner Request | Continue MyRaidenII under the strict L3/L2/L1 definition, without treating external implementations as L3. |
| Similar-Issue Sweep | Review all MyRaidenII Core Sound, Board sound transport, Machine audio/driver and associated tests for duplicate routes or untracked residual Sound receivers. |

Sequential coordinator closure review accepts S18. The production scan retains
one Core Sound owner, one Board transport/time route and one Machine-to-Lib
PCM bridge. The sole unresolved real command-path qualification is transferred
to the queued Product proposal, which must consume this driver rather than add
a second execution or audio route. Full repository-only units pass 651/651 on
both widths; the owner-input selected-set probe passes on both widths through
the Machine transaction. M1 T5 is closed. See [closure evidence](../etc/evidence/t5-s18-ledger-closure.md).

## Archived Packet — M1 T5 S17

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S17 follows accepted S16 closure `22b59920d`. One session performs coordinator and executor roles. |
| Objective | Design and implement the single transactional runtime-image materialization boundary that consumes S16 configuration, validates the fixed selected-set images, and hands a complete owned bundle to later Board composition. |
| Reference Baseline | S16 owns strict adjacent-INI parsing but deliberately neither resolves paths nor opens inputs. Core Board copies a complete supplied bundle and exposes no external-file contract. |
| Candidate Proposal | Keep configuration syntax in Product, but move the fixed image-role enum and materialization transaction to Machine, where external-resource lifetime and later Board construction belong. Product maps named INI keys to the Machine request only. Machine resolves each configured path against the INI directory, opens all twelve individual external files read-only, checks the audited fixed byte count and code-owned SHA-256 digest, and destroys the entire candidate bundle on any failure. It exposes only a complete opaque bundle to later composition. No ZIP reader, fallback filename, archive path, partial Board replacement, payload logging or Shared checksum API is introduced. |
| Evidence Grades | Hashes/sizes are audited asset identity metadata, not CPU/device evidence. Any later model fact follows the user-approved ladder: inspected primary-manual PDF explicit applicable formula/constant/rule is L3; external/reference or range-only evidence is L2; unsupported local engineering is L1. |
| Files And ABI Surface | Product configuration maps keys to the Machine-owned role enum; Machine-local materialization and matching owner tests, Current and S evidence may change. No Shared component, Core ABI, external asset, ROM payload or product artifact is changed. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI, Source Policy and shared Execution/Architecture/Coding/Document rules. One transaction owns candidate lifetime; later Composition remains the sole Board/Machine/Session owner. |
| Verification | Met: dual-width focused wrong-size/digest loader checks, complete repository-only MyRaidenII unit selection (11/11 per width), documentation/whitespace checks, and an owner-supplied selected-set probe through the production Machine transaction. The probe does not claim desktop, host-audio, gameplay, Product composition, or EXE qualification. |
| Stop Conditions | Need for external archive decoding, protected payload retention, altered Shared hashing API, a Board public file API, unapproved asset/source import, or a second composition/session route stops and transfers the gap. |
| Exit Criteria | A complete candidate is either available or no candidate survives; every configured path is relative to the single INI directory unless explicitly absolute; all records are verified against one code-owned contract; no later owner needs to reopen or guess an image. |
| Temporary Artifacts | None. Synthetic test inputs live only within the test process. Existing Ninja/ccache trees are reused. |
| Original Owner Request | Continue implementation while preserving the explicit L3/L2/L1 definition. |

Sequential coordinator actual-change review accepts S17's Machine-only image
materialization. The existing selected-set probe no longer has a test-only
image reader or direct Core configuration route: its controlled temporary
staging supplies ordinary paths to the one production transaction. Both
widths pass the same bounded external-set run, while all 11 repository-only
MyRaidenII units per width, documentation governance and whitespace checks
pass. The run retained no protected payload and its staging root was removed.
This closes S17; M1 T5 remains open for its explicit remaining Sound work, and
the queued Product task remains the sole receiver for runnable composition.
See [S17 evidence](../etc/evidence/t5-s17-machine-image-materialization.md).

## Archived Packet — M1 T5 S16

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S16 follows accepted S15 closure `aca35192d`. One session performs coordinator and executor roles. |
| Objective | Establish MyRaidenII's sole App-owned `myraidenii.ini` grammar and its complete runtime-image role contract, without creating a second machine, session, execution loop, archive reader or media path. |
| Reference Baseline | Core Board already accepts one complete copied image bundle; Machine now exposes its one Emulator driver and input adapter. No Product source, configuration parser or executable target currently exists. |
| Candidate Proposal | Add Product-local configuration parsing for the fixed twelve runtime image roles plus `display=window|console` and `console_control=0|1`. Resolve the adjacent lower-case INI through Lib Base/Storage. Require every role, reject duplicates and unknown keys, and leave file opening, relative-path resolution and content validation to the next composition transaction. |
| Evidence Grades | This parser has no hardware model claim. The fixed role list is an audited selected-set asset contract; it is not promoted to L3. The user-approved ladder applies to all later device facts: only an inspected primary manual PDF's explicit applicable formula/constant/rule is L3; external/reference or range-only evidence is L2; unsupported local engineering is L1. |
| Files And ABI Surface | `src/myraidenii/product/config_interface.h`, `config.c`, Product CMake registration and matching `test/myraidenii/unit/product/` only, plus Current. No Shared component, Core/Machine ABI, archive support, external media, ROM, Product executable or asset is changed. |
| Applicable Rules | MyRaidenII guide, Architecture, Coding, UI, Source Policy and shared Execution/Architecture/Coding/Document rules. Product remains the only configuration owner; Core stays platform/media-free; Machine remains the one Board-to-Emulator adapter. |
| Verification | Met: focused Product configuration test and complete repository-only MyRaidenII unit selection pass 9/9 on x64 and x86; documentation-governance and whitespace checks pass. No external-ROM, desktop, endpoint, integration or EXE claim applies because no runnable Product target exists. |
| Stop Conditions | Need for ZIP decoding, runtime ROM-name guessing, Shared API change, machine/session construction, a second command route, protected payload retention, or a source-grade claim beyond the stated ladder stops and transfers the gap. |
| Exit Criteria | Met: one strict, test-covered grammar owns all twelve roles and UI options; loading finds only adjacent `myraidenii.ini`; no production route loads a file yet; scoped gates and diff review pass. |
| Temporary Artifacts | None. Existing Ninja/ccache trees are reused. |
| Original Owner Request | Continue implementation while preserving the explicit L3/L2/L1 definition. |

Sequential coordinator actual-change review accepts S16's Product configuration
foundation. The sole parser owns the lower-case adjacent `myraidenii.ini`, the
twelve fixed selected-set image roles and the two shared presentation options.
It rejects missing, duplicate and unknown assignments without guessing a role
or opening any external input. File opening, relative-path resolution,
size/hash validation, Board construction and Emulator composition remain a
separate receiving increment; no archive reader, protected payload, Product
executable or Shared route was introduced. Both cached widths pass the complete
MyRaidenII repository-only selection 9/9, with documentation governance and
whitespace checks passing. S16 is closed; M1 T5 remains open for the
transactional image loader and one Product/Machine composition route.

M1 T4 Video is closed. S50 verifies that the selected-set probe loads the
complete external graphics-role bundle through the sole Core Board API,
executes the real V30 path, and reports one bounded neutral native frame
observation. It retains no ROM bytes and creates no second renderer, Machine,
Product or Shared path. The revised Video proposal explicitly leaves
Machine/Window publication to the later Product/Machine task; unqualified
sprite blend fidelity remains a separately named TODO rather than a false T4
blocker.

M1 T5 Sound remains active. S1 mapped the Seibu Z80, command/response latch,
interrupt, YM2151 and dual-OKI ownership against the existing Board wiring.
Published emulator behavior is accepted as L2 where primary material is absent;
the implementation remains independent, deterministic and Core-local. S2
closed the single Core-owned transport/time seam. S3 closed the bounded private
Z80 bootstrap, fixed map and bank route. S4 now closes the local YM2151 and
dual-OKI register/status/timer/sample boundary; deterministic mixing and host
PCM delivery remain later bounded Sound receivers. S5 now closes the first
Core-only PCM publication seam: guest time produces a bounded copied queue,
but the L1 diagnostic mixer is not a real-chip claim and Machine/Lib delivery
is still deferred.

Sequential coordinator actual-change review accepts S5 P1 `f5b9f0a23`.
The local Sound owner is the sole PCM queue/mix owner; Board has only the
one forwarding operation. The committed evidence records the L3/L2/L1
classification, bounded oldest-frame drop semantics and the retained limits.
Cached x64/x86 MyRaidenII unit selections each pass 6/6; focused Core
Sound/Board rows, documentation governance and `git diff --check` pass.
No external ROM was opened, no Shared component or release artifact changed,
and no host audio, desktop or playable-game conclusion is claimed. S5 is
closed; M1 T5 remains open for a separately admitted Machine/Lib delivery and
real-set qualification receiver.

Sequential coordinator actual-change review accepts S6 P1 `9abe996e4`.
The one existing selected-set probe retains its sole Board route and reports
only aggregate PCM observations; no sample payload, source import or product
path was added. Both widths reached the same established early stop with 616
PCM frames, zero drops and zero nonzero frames, so this is a transport
observation rather than an audio-result claim. Cached x64/x86 MyRaidenII units
pass 6/6 and documentation/whitespace checks pass. S6 is closed. M1 T5
remains open for the later Machine/Lib delivery and qualified real command
path; neither is silently implied by this diagnostic.

Sequential coordinator actual-change review accepts S7 P1 `e946c2d9b`. The
sole Core Sound owner now distinguishes the manual's nine attenuation levels
from L2 field-code disposition and its retained L1 fixed-point diagnostic
gain. The same command owner correctly gives pending phrase data priority over
the overlapping stop bit, then decodes a non-pending stop mask by channel.
The existing smoke executable proves the retained mapped path rather than a
test-only entry. Cached focused Sound/Board rows pass 2/2 per width; complete
MyRaidenII units pass 6/6 per width, with documentation/whitespace gates
passing. The task-owned rendered manual pages are removed. No Shared change,
external payload, host delivery, desktop result or real-game audio claim is
implied. S7 is closed; M1 T5 remains open for qualified decoder, Machine/Lib
delivery and real command-path receivers.

Sequential coordinator actual-change review accepts S8 P1 `822b15f24`. The
sole Core Sound owner now owns per-voice decoded signal and adaptation step
state; it consumes nibbles exactly once in its existing advance path and PCM
uses that state rather than raw nibble amplitude. The inspected MAME behavior
is explicitly L2, while the local fixed-point implementation is L1; neither
is presented as manual or silicon proof. The existing actual-route smoke now
shows opposite PCM signs for opposite synthetic nibble streams. Cached focused
Board/Sound rows pass 2/2 per width; complete MyRaidenII units pass 6/6 per
width, and documentation/whitespace gates pass. No Shared/API/media/artifact
change, external-set run, host delivery, desktop result or temporal-resampling
qualification occurred. S8 is closed; M1 T5 remains open for resampling
alignment, Machine/Lib delivery and real command-path receivers.

Sequential coordinator actual-change review accepts S9 P1 `4da7a5ecd`. PCM frame
conversion now consumes each existing delivered Z80/device slice through one
rational phase; the old whole-Board-interval path is gone. Board remains the
only elapsed-time source. The existing actual-route phrase smoke now confirms
that PCM arrives in the same bounded advance that executes the phrase start.
Focused Board/Sound rows pass 2/2 and complete MyRaidenII units pass 6/6 on
each width; documentation/whitespace gates pass. No Shared/API/media/artifact
change, external-set run, host delivery, desktop result, physical timing or
playable-game qualification is claimed. S9 is closed; M1 T5 remains open for
Machine/Lib delivery and qualified real command-path receivers.

Sequential coordinator actual-change review accepts S10 P1 after dual-width
qualification. The first MyRaidenII Machine component is a bounded PCM bridge:
it borrows the sole copied Board PCM consumer and the existing Lib stream,
stages one ordered suffix, and retires exactly the prefix Lib accepted. It has
no guest clock, worker, callback, mixer, alternate output route, Shared change
or imported material. `core/audio_interface.h` now names the pre-existing
48 kHz, interleaved stereo boundary once, so the Machine does not borrow a
Sound-private format declaration.

The retained FIFO/retry behavior is L1 local engineering; S10 adopts no manual
formula (therefore no L3 fact) and no external emulator behavior (therefore no
L2 fact). Its focused actual-route unit proves partial-prefix retirement and
failed-clear retention. Cached x64 and x86 builds pass the Machine target and
the complete MyRaidenII repository-only unit selection, 7/7 each; documentation
governance and whitespace checks pass. The owned temporary logs are removed.
No native endpoint, desktop, external-ROM, audible-output, Product-driver or
playable-game qualification is claimed. The later Machine driver must bind this
adapter as the sole live Board-to-Lib route. S10 is closed; M1 T5 remains open
for that driver and genuine real-command-path qualification.

Sequential coordinator actual-change review accepts S11 P1 `13aa69b47`. One opaque
MyRaidenII Machine driver is now the sole adapter from the constructed Board to
Emulator Machine and the already-created Lib PCM stream. It has one execution
route (the existing Core machine), one Board-to-Lib PCM bridge, and one
complete RGB32 frame copy into the granted Window slot; it neither retains the
slot nor creates a second guest clock, worker, output path or App dependency.

The caller transfers stream ownership only after driver creation succeeds;
construction failure leaves it with the caller. A later native-stream teardown
failure retains the Machine object for retry. The 256-instruction host-control
quantum, normal control wake and its cancellation of the existing writable
wait are all explicitly L1 local mechanisms. No manual PDF fact is claimed as
L3 and no external-reference behavior is claimed as L2.

Cached x64/x86 MyRaidenII unit selections pass 8/8 each, including the actual
Machine driver callback unit; documentation governance and whitespace checks
pass. No endpoint, desktop, Product/Session, control, ROM, audible-output or
playable-game verification occurred. S11 is closed; M1 T5 remains open for
Product composition and qualified real command-path work.

Sequential coordinator actual-change review accepts S12 P1 `9f8574f28`. The
sole approved external-set probe now emits only non-payload CPU-fault summary
fields and corrects its staging description; it has no production or Shared
change. Cached x64/x86 unit selections pass 8/8 each, documentation governance
and whitespace checks pass, and each width reaches the same bounded Core
`STOP_FAULT` with `LIB_STATUS_UNSUPPORTED` after 12,721 instructions and
205,420 elapsed ticks. The public CPU diagnostic and COP observation are both
empty; Board's fixed Sound-before-COP advance order therefore transfers the
earliest current receiver to the local Core Sound decoder.

This is an implementation diagnosis, not a hardware conclusion: S12 adopts no
manual-PDF L3 fact and no external-reference L2 behavior. The next decoder
receiver must obtain an eligible L3 formula/constant/rule, a clearly bounded
L2 external behavior, or state an L1 local model. The probe retained no ROM
payload, trace, frame or PCM sample; its task staging was removed. No audible
output, startup, graphics, input, desktop or gameplay qualification is
claimed. S12 is closed; M1 T5 remains open for the decoder receiver, Product
composition and qualified real command-path work.

Sequential coordinator actual-change review accepts S13 P1 `be53c2556`. Sound now
owns the two missing fixed-map behaviors and nothing else: the L2 MAME board map
marks `0x4004` no-op read/write and routes both YM ports; the no-device `0xff`
read value is explicitly L1 because neither inspected manual defines it. The
existing smoke was extended through the actual Z80 path, not by adding another
decoder entry; it proves no-device write stability and second-YM-port status
read. No public API, Shared component, Board timing route, Product, Machine or
external material changed.

The bounded owner-supplied selected-set probe now reaches its two-million
instruction budget on both widths instead of a Sound fault. This proves only
that the fixed-map refusal was removed: it does not qualify graphics, zero
PCM output, host audio, startup, desktop, controls or gameplay. Cached x64/x86
MyRaidenII unit selections pass 8/8 each; focused Sound checks, documentation
governance and whitespace checks pass. Debug staging was deleted without
retaining program bytes, opcode/address/PC output, trace, frame or PCM payload.
S13 is closed; M1 T5 remains open for Product composition and qualified real
command-path work.

Sequential coordinator actual-change review accepts S14's bounded diagnostic.
The public Board control route remains the only control owner, and the normal
selected-set probe is unchanged unless explicitly given its diagnostic option.
Holding Coin 1 and Start 1 through the fixed budget is explicitly L1; the
existing active-low mapping is L2. Both widths reached the same budget with no
CPU/COP/control failure and zero nonzero PCM frames. This is not an audio,
startup, input, desktop or gameplay result. S14 is closed; M1 T5 remains open
for later qualified Sound work, while Product/Machine configuration and the
real user-input route remain the queued receiving task.

## Archived Packet — M1 T5 S15

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S15 follows accepted S14 closure `eb440284a`. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directs continued implementation under the explicit L3/L2/L1 source ladder. Product-visible host key bindings are a local L1 policy unless separately supported; the Board's semantic JAMMA controls remain the previously recorded L2 board contract. |
| Objective | Replace the Machine driver's current input discard with its one required KVM-to-Board control adapter, including release/reset hygiene. |
| Reference Baseline | `myraidenii_machine_deliver_input()` currently ignores every KVM event despite the Board already owning active-low semantic controls. No Product path is created by this S. |
| Candidate Proposal | Map a finite L1 host default (arrows, Z/X, 1/5 and F2) to existing Player 1 direction/button, Start 1, Coin 1 and Service controls. Forward only KVM key transitions. Emulator Session already turns INPUT_RESET/SOURCE_RETIRED into source-owned key releases, so the driver creates no second held-key ledger. No second queue, product parser or public interface is added. |
| Files And ABI Surface | `src/myraidenii/machine/driver.c`, its existing Machine-driver unit, evidence and Current only. No Shared, Product, Core ABI, ROM/media or artifact change. |
| Applicable Rules | MyRaidenII guide; source policy; Architecture, Coding, Documentation and Execution rules. Machine remains the sole KVM-to-Board adapter; Board remains sole electrical/polarity owner. |
| Verification | Met: focused Machine-driver and complete MyRaidenII unit suites pass 8/8 on x64 and x86; documentation governance and whitespace checks pass. |
| Stop Conditions | Need for a configurable binding registry, product/session parser, additional input source, unavailable KVM event fact, external payload, Shared API change or nonlocal key policy stops and transfers the gap. |
| Exit Criteria | Met: actual Machine-driver tests prove every listed make, a break, unrelated-event ignore and no reset/retirement-ledger duplication. |
| Original Owner Request | Continue toward MyRaidenII under strict evidence grades without promoting an external/reference or local policy to manual-backed L3. |

Sequential coordinator actual-change review accepts S15's Machine-only input
adapter. It recognizes a finite L1 host policy and delegates all recognized
make/break transitions to the existing Board semantic-control owner. Emulator
Session remains the sole source-reset/release ledger; no second held-key state
or input route was added. Both cached widths pass focused Machine-driver and
complete MyRaidenII 8/8 unit selections, documentation governance and
whitespace checks. There is no Product executable, desktop input or gameplay
claim. S15 is closed; M1 T5 remains open for qualified Sound work and queued
Product/Machine configuration.

## Archived Packet — M1 T5 S14

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S14 follows accepted S13 closure `f0034a7a6`. One session performs coordinator and executor roles. |
| Admission And Approval | The owner directs continued MyRaidenII work and clarifies the source-grade rule: only an inspected primary manual PDF's explicit applicable formula or constant is L3; external/reference behavior or a range-only fact is L2; an otherwise unsupported local model is L1. No source, table, ROM, firmware or generated-output import is authorized. |
| Objective | Establish the next bounded receiver for the selected-set sound path without conflating a budget-limited, zero-PCM observation with a sound-chip or product failure. |
| Reference Baseline | S13 removed the two observed fixed-map refusals. The external-set probe now reaches its declared instruction budget on both widths, with no unsupported decoder result and with zero-valued PCM observation. Current product composition and real input/control routing are still absent. |
| Candidate Proposal | Audit the sole existing Board-to-Sound command origin and the private Z80/device advance route. Adopt only a finite fact supported by the approved L3/L2/L1 ladder; if no receiver can be isolated without a Product control path or protected payload observation, record the transfer rather than widening an unproven device model. |
| Files And ABI Surface | Initially read-only research/evidence and Current. Any later source/test delta must stay within MyRaidenII Core Sound/Board and its existing owning unit tests, unless a separately demonstrated Product dependency is needed. No Shared, external media or artifact change is in scope. |
| Applicable Rules | MyRaidenII guide; source policy; Architecture, Coding, Documentation and Execution rules. Board remains the only guest-time and command transport owner; Sound remains the sole decoder/device/PCM owner. |
| Verification | Met: cached x64/x86 probe builds and one bounded held-control diagnostic per width completed; repository-only MyRaidenII units pass 8/8 on both widths; documentation governance and whitespace checks pass. |
| Stop Conditions | Need for a Product input route, a second execution path, protected payload/trace retention, external-source/table import, Shared API change, or an unsupported timing/decode assertion stops and transfers the gap. |
| Exit Criteria | Met: the held-control experiment is explicitly L1 and leaves the normal probe unchanged. It isolates no further Sound decoder receiver; the required real Product/Machine input route is precisely transferred without speculative Sound behavior. |
| Original Owner Request | Continue under the strict L3/L2/L1 classification: explicit applicable manual-PDF formulas/constants only for L3; external/range-only references L2; unsupported local engineering L1. |


## Archived Packet — M1 T5 S6

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S6 follows accepted S5 closure `6c2efe7a5`. One session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued M1 Sound work and explicitly permits bounded external-reference use as L2 while retaining the L3/L2/L1 distinction. No Shared or media import is authorized. |
| Objective | Extend the existing selected-set startup diagnostic to observe the sole Board PCM output once after bounded real V30 execution, recording only neutral aggregate facts. |
| Non-goals | No production Sound/Board change, decoder change, host PCM delivery, Machine/Product implementation, ROM retention, PCM dump, new renderer, timing claim, audible/playable claim or Shared change. |
| Reference Baseline | S5 owns the only local bounded PCM queue; Board has one forwarding operation. The existing startup probe already stages fixed external input roles transiently, runs a bounded V30 budget and reports neutral frame facts. |
| Candidate Proposal | Reuse that probe and its one Board instance. After execution, copy at most the fixed queue capacity via `myraidenii_core_board_pcm_copy()`, compute only frame count, cumulative dropped count, nonzero-frame count and a deterministic digest, then release the local copy. A zero/nonzero result is observation, not pass/fail evidence of audio fidelity. |
| Files And ABI Surface | Expected only `test/myraidenii/integration/selected_set_startup_probe.c`, its existing launcher/evidence/Current and no source ABI change. No Shared, Core production, ROM/media, artifact or app file changes. |
| Applicable Rules | MyRaidenII guide; source policy, Architecture, Coding, Execution and Documentation rules. Existing probe remains the one external-set diagnostic owner; Board/Sound remain the only Core route. |
| Verification | Met: cached x64/x86 probe builds and the external selected-set launcher both complete with identical neutral output. The closing source will also run the complete MyRaidenII unit selection on both widths plus documentation and whitespace checks. |
| Expected Markers | Probe calls exactly one Board PCM copy after bounded execution, emits no sample payload, releases copied storage, and returns successful diagnostic completion regardless of zero/nonzero PCM content unless the existing Core route actually fails. |
| Asset Needs | The owner-supplied external archive remains read-only. Existing temporary staging is deleted by the current launcher. No protected bytes, hashes, sample data or trace enter tracked files. |
| Reporting Requirements | Record command/result by width, the observed neutral PCM fields, source/test delta, and explicit distinction between a transport observation and audio fidelity/host delivery. |
| Stop Conditions | Need for a second audio path, retained external payload, raw audio dump, host output, timing workaround, external-source import or a changed Board contract stops and transfers the gap. |
| Exit Criteria | Met: the existing external-set probe has one safe PCM observation on both widths. It reports 616 copied frames, zero drops and zero nonzero frames at the existing early stop; no protected payload, production change or component boundary change occurred. |
| Original Owner Request | Continue using direct manual facts only as L3, external behavior as L2 and unsupported local mechanisms as L1. |
| Similar-Issue Sweep | Inspect all external-set diagnostic output/staging/cleanup fields for protected payload leakage, duplicate Board routes, hidden host-output behavior or a pass predicate based on observed audio content. |

## Archived Packet — M1 T5 S5

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S5 follows accepted S4 delivery `db8f88167`. One session performs coordinator and executor roles. |
| Admission And Approval | The owner approved the finite T5 Sound sequence, authorized external emulator behavior as L2 when primary material is unavailable, and clarified the L3/L2/L1 classification on 2026-10-20. This packet consumes that approval only. |
| Objective | Add one Core-local, bounded PCM publication seam driven exclusively by the existing Board guest-tick axis, then establish a deterministic mixing proof for the existing local YM/OKI ownership without host delivery. |
| Non-goals | No Lib/Emulator change, host audio stream, thread, second clock, generic audio framework, imported source/table/ROM, physical-chip fidelity claim, desktop playback or playable-game claim. |
| Reference Baseline | S4 has one local Sound owner with Z80, YM register/timer state and two OKI channel/sample-address states. The current `advance()` is called only by Board attachment time. Architecture reserves Core PCM creation before later Machine-to-Lib adaptation. The supplied OKI manual establishes the device class and channel role but does not supply a directly reusable decoder formula in the inspected material; any decoder/mix approximation must be L1 unless separately backed by a specific eligible reference. |
| Candidate Proposal | Extend the existing local Sound owner with one fixed-rate bounded PCM queue and one copied, read-only Core output operation. Advance converts only Board ticks to output frames, creates samples through the current device state and defines explicit overflow/drop accounting. Board exposes that existing Sound output without duplicating state. A local synthetic vector proves deterministic non-silent command-triggered output, queue order, reset and bounded overflow behavior. |
| Files And ABI Surface | Expected MyRaidenII-only paths: `src/myraidenii/core/{sound.c,sound.h,board.c,board_interface.h}`, existing Core Sound/Board tests, evidence, Current and manifests. Any additive API is Core-local and uses copied bounded samples. No Shared, Product, Machine, ROM/media or artifact change. |
| Applicable Rules | MyRaidenII guide; Architecture, Coding, source policy and repository execution/architecture/coding/documentation rules. Board remains the one Core composition/API root; Sound remains the sole local audio state/mix owner; no external payload is retained outside existing copied role inputs. |
| Verification | Met: cached x64/x86 focused Sound/Board tests pass; the complete six-row MyRaidenII unit selection passes on both widths; `git diff --check` passes. No external set, host audio or desktop result is counted. |
| Expected Markers | Board time is the only producer clock; a device state transition yields deterministic copied PCM in FIFO order; reset discards unconsumed samples; overflow has one stated outcome and does not silently duplicate frames; Board output observes exactly the Sound-owned queue. |
| Asset Needs | No additional asset. Existing owner-supplied archive stays read-only and is not opened by unit vectors. |
| Reporting Requirements | Record every adopted audio fact with explicit L3/L2/L1 grade, source/edition where applicable, actual code/test deltas, queue ownership/overflow semantics, x64/x86 results and the absence of host/real-game qualification. |
| Stop Conditions | A needed Shared contract, imported algorithm/table, second time owner, retained external payload, generic framework, or a demand for physical audio fidelity stops and transfers the gap. |
| Exit Criteria | Met: one local Sound PCM queue has a single guest-time producer and copied Board consumer; the retained existing Sound smoke covers output/order/reset/overflow; no second audio/timing path exists. The evidence record names the L3/L2/L1 basis and the deferred host/real-chip work. |
| Original Owner Request | Continue MyRaidenII sound work using manuals only for explicit L3 facts, external references only as L2, and unsupported approximations only as L1. |
| Similar-Issue Sweep | Inspect every Sound time/state/output path, Board callback, reset/destroy path and existing test for duplicate frame ownership, host-time use, silent overflow or an ungraded evidence claim. |

## Archived Packet — M1 T5 S4

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; S4 follows accepted S3 closure `95df75bbe`. One session performs coordinator and executor roles. |
| Admission And Approval | The owner approved the finite T5 Sound sequence and repeatedly authorized mature external emulator behavior/layout as L2 evidence when primary board material is unavailable, most recently 2026-10-20. This packet consumes that approval; no source, ROM, table or generated-output import is permitted. |
| Objective | Give the existing private Sound owner deterministic, local YM2151 and two MSM6295 register/status/channel models at their one fixed mapped addresses, including their bounded timer/interrupt and sample-address behavior. |
| Non-goals | No MAME/source import or transliteration, ROM/sample retention, host PCM delivery, mixing, second guest clock/thread, Shared API, generic chip framework, physical-silicon claim or playable-game claim. |
| Reference Baseline | S3 owns the copied Z80 program, sole Board-derived tick axis, fixed 0000--ffff map and transport. YM/OKI map addresses currently reject. Published Raiden II board wiring identifies YM at 4008--4009, OKI devices at 6000/6002, YM at Z80 clock and each OKI at 28.636363 MHz/28 with pin 7 high; these facts are L2 only. |
| Candidate Proposal | Extend the one local Sound object—not Board, Lib or a new device framework—with private YM and two OKI state. Map accesses through the existing sole Z80 read/write switch; drive all device time from already delivered Z80 ticks; expose only map-visible status/IRQ effects to the existing local CPU/transport path. Copy supplied sample images only if the Board config later admits their fixed role/size contract; otherwise preserve explicit unavailable behavior. |
| Files And ABI Surface | Expected: `src/myraidenii/core/{sound.c,sound.h,board.c,board_interface.h}`, the existing Sound/Board test families, selected-set probe/staging only if sample-role ingress is needed, evidence and Current. Any additive Board config roles remain Core-local and copied. No Lib, Emulator, other Shared or runnable App changes. |
| Applicable Rules | MyRaidenII guide; Goal, Architecture, Coding, source policy; repository architecture/coding/documentation/execution rules. Sound remains one Core-local owner; Board remains the only main-side transport/time source. |
| Verification | Met: focused synthetic register/timer/status/channel vectors, mapped transport paths and reset/bounds proof pass on x64/x86. All six MyRaidenII unit tests pass on both widths. The selected external archive probe supplies both sample roles through Board, releases its buffers after creation and completes on both widths without retaining payload. |
| Expected Markers | Reads/writes at 4008--4009, 6000 and 6002 reach exactly one local owner; device time changes only from the Board-to-Z80 timeline; channel/status/IRQ outputs are deterministic; invalid forms fail without mutating accepted state; missing sample inputs cannot look like successful playback. |
| Asset Needs | The owner-supplied external `O:\assets\raidenii\raiden2.zip`, read-only, only if fixed sample-role ingress is admitted. Temporary unpacking is under ignored `build/`, deleted after execution; no protected media, bytes or hashes enter tracked source. |
| Reporting Requirements | Record L2 sources/facts, actual source/test line delta, retained owners/routes, width-by-width verification, and the distinction between register semantics and deferred mixing/host PCM/real-game audio. |
| Stop Conditions | A necessary Shared contract, unresolved fixed sample role/size, need to retain external payload, conflicting route, second clock/thread, source-license issue or behavior requiring a generic framework stops and transfers the bounded gap. |
| Exit Criteria | Met: one local Sound owner implements the fixed YM/two-OKI map and deterministic guest-time semantics with synthetic proof; no duplicate device/timing path remains. The L2 facts, caller-buffer ownership and width evidence are recorded in `docs/myraidenii/etc/evidence/t5-s4-local-sound-devices.md`. Mixing, Lib PCM delivery and qualified selected-game sound are explicitly deferred. |
| Original Owner Request | Implement MyRaidenII under governance; use external emulator implementations as L2 where required, without repeated L3 back-and-forth. |
| Similar-Issue Sweep | Inspect all Sound map reads/writes, reset/destroy paths, Board time consumers, transport acknowledgements, tests and selected-set staging for duplicate device state, unowned success paths or hidden host-time dependence. |

## Archived Packet — M1 T5 S3

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation; follows S2 delivery `e011c6998`; one session performed coordinator and executor roles. |
| Objective | Add the first bounded, private Z80 execution owner to the existing Core Sound seam and connect the fixed L2 sound-side address map without creating a second command/clock path. |
| Non-goals | No copied external CPU source, generic Z80 framework, YM/OKI synthesis, host PCM, second clock/thread, Shared API, ROM/PAL retention or playable-game claim. |
| Reference Baseline | Board owns the main-V30 command/response/pending registers; S2 owns deterministic rational Z80 elapsed ticks but deliberately does not consume them or alter latch state. |
| Candidate Proposal | Independently implement the minimum local Z80 state/fetch/execute/map owner needed to consume S2 ticks. It alone acknowledges commands/interrupts when its mapped Z80-side operations execute; bank mapping remains private and follows accepted L2 map facts. |
| Files And ABI Surface | MyRaidenII Core Board/local Sound source and its existing Board-owned unit family only. No Lib, Emulator, Shared or public Board API change. |
| Applicable Rules | MyRaidenII guide; architecture, coding, documentation, execution and source-policy rules. |
| Verification | Met: the existing Sound/Board synthetic vectors cover reset, fetch/decode, bounded elapsed execution, fixed map/bank routing and mapped transport operations. The selected external archive ingress probe ran in both widths without retaining payload. Complete repository unit suites passed x64/x86; each restricted run had only the deliberate Junction-fixture sandbox failure, and `repository.build-cleanup` was then rerun successfully under normal Windows permissions on both widths. |
| Stop Conditions | A required Shared contract, ROM retention, host-time callback, second clock, copied source/table or silent latch completion stops and records the gap. |
| Exit Criteria | Met: one private Z80 owner consumes S2 ticks through the sole Board timeline, has one fixed L2 map/bank route, and cannot acknowledge a command or interrupt outside its actual mapped execution path. This is not a claim that the selected sound ROM, YM2151, either OKI, PCM delivery, or game audio is complete. |

## Archived Packet — M1 T5 S2

| Field | Required record |
| --- | --- |
| Delivery | `e011c6998` adds the private rational Board-to-Z80 clock seam and the local sound unit. |
| Exit Criteria | Met: only the Board elapsed callback advances the rational sound clock; reset clears it; no command/interrupt state is prematurely read, acknowledged or completed; x64/x86 focused and full repository unit qualification passed. |

## Archived Packet — M1 T5 S1

| Field | Required record |
| --- | --- |
| Delivery | `67420101d` closes T4 Video, corrects the active-packet record, and records the finite S1 sound contract. |
| Exit Criteria | Met: every Sound subsystem has one owner, grade, route and synthetic proof owner; S2--S5 are explicit with no source/table/media import or second time owner. |

## Archived Packet — M1 T4 S50

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: follows accepted S49 P2 `571e03f9e`; one session performs coordinator and executor roles. |
| Objective | Extend the existing selected-set startup integration probe so it validates the complete immutable graphics input bundle and one Board-owned native RGB32 frame after bounded real V30 execution. |
| Non-goals | No production behavior/API change, shared change, new renderer, Machine/Product executable, external payload retention, ROM dump, screenshot, raw trace, sound/protection completion or claim of playable qualification. |
| Reference Baseline | S44--S49 establish one copied graphics ingress, sprite decrypt/pixel reader, latched object RAM and Video compositor. The existing program-only probe already reaches two million real V30 instructions on both widths without CPU/COP/control fault. |
| Candidate Proposal | The probe accepts the two program lanes plus the seven fixed-role graphics files, validates exact existing sizes through Board creation, runs its existing budget, calls the existing Board frame-copy API once, and emits only dimension, non-black count and a deterministic frame digest. It stages inputs transiently outside the repository. |
| Files And ABI Surface | `test/myraidenii/integration/selected_set_startup_probe.c` and MyRaidenII evidence/current only. No production file, declaration, manifest, shared component or artifact changes. |
| Applicable Rules | MyRaidenII guide; architecture, coding, documentation, execution and source-policy rules. Board remains the only graphics ownership/API root; Video remains the only compositor. |
| Verification | Passed: cached x64/x86 probe builds; selected external set on both widths through two million instructions; complete five-entry MyRaidenII unit suite on both widths; one wrong-size graphics-role negative run; documentation governance and `git diff --check`. No desktop/RDP/gameplay result is claimed. |
| Expected Markers | Missing/wrong graphics role rejects before Board execution; correct role bundle survives caller-buffer release; both widths complete bounded execution without a terminal CPU/COP/control fault; a complete sized frame is copied through Board once without retaining protected pixels. |
| Asset Needs | The owner-supplied external `O:\\assets\\raidenii\\raiden2.zip`, read-only. Temporary unpacked lanes/images live under ignored `build/`, are deleted after each run, and no payload/hash is committed. |
| Reporting Requirements | Record exact command form without raw paths where unnecessary, neutral width-by-width observations, changed source/test/doc totals, and the limitation that this is Board/Core integration rather than product/window/gameplay evidence. |
| Stop Conditions | A missing/incorrect role size, terminal Board fault, need for a second frame path, or need to retain payload stops and becomes a bounded follow-up; it is not papered over with fallback graphics. |
| Exit Criteria | Met: the only Board frame path accepts the complete selected image bundle and returns a sized RGB32 frame after real selected-set execution on both widths; no protected media is retained; named tests and governance checks pass. |

## Archived Packet — M1 T4 S49

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S49 follows accepted S48 P2 `cf6215917`; one session performs coordinator and executor roles. |
| Objective | Correct Video's only latched-sprite painter to scan the fixed 4 KiB object image in selected descending-entry order and omit non-empty descriptors whose tile code is zero. |
| Non-goals | No external source/table import, ROM/media, sprite-bank callback, blend/shadow, protection behavior, Board-map change, Machine/Product work, Shared change or physical-hardware claim. |
| Reference Baseline | The MAME BSD-3-Clause `sei25x_rise1x_spr.cpp` documents the compatible eight-byte layout and scans object entries downward; its loop skips zero tile code. The existing decoder already represents this layout, while S48's initial painter used ascending order and only skipped all-zero descriptors. |
| Files And ABI Surface | `src/myraidenii/core/video.c`, its existing Core graphics smoke, L2 evidence and task record only. No declaration, public API, allocation, component boundary or mutable state changes. |
| Verification | Passed: focused Core tests plus all five MyRaidenII units on cached x64/x86 Ninja trees, documentation governance and `git diff --check`. |
| Exit Criteria | Met: the sole compositor has one bounded descending scan, tile code zero preserves the previous pixel, lower-address descriptors win within a priority phase, and named verification passes. |

## Archived Packet — M1 T4 S48

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S48 follows accepted S47 P1 `0cd527357`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directs continued MyRaidenII implementation using external mature emulator behavior as explicit L2, without recurring L3 back-and-forth. Existing source policy permits independently written behavior derived from the inspected reference. |
| Objective | Add one Video-owned compositor path that copies only latched Sprite Buffer entries, decodes existing copied descriptors and already-decoded pixels, and merges their non-transparent RGB32 output at the selected five priority phases. |
| Non-goals | No MAME source import/transliteration, ROM/media payload, sprite-protection emulation, blend/shadow behavior, tile extension/banking interpretation beyond the existing copied descriptor, board-map change, Machine/Product work, Shared change or physical-hardware claim. |
| Reference Baseline | S45 owns live/latched object RAM, S46 owns the eight-byte descriptor and S47 owns one decrypted packed sprite stream. Existing Video owns the only RGB32 tile compositor; Board owns the only frame API. |
| Candidate Proposal | Video receives the opaque Sprite Buffer only for `frame_copy`, reads one copied eight-byte latched entry at a time through its existing bounded API, and paints decoded 16-by-16 tiles in descriptor order. Four descriptor priorities are inserted before background, between Background/Midground/Foreground, and before Text; pen 15 stays transparent and Sprite palette groups use the existing 0x000 palette region. |
| Files And ABI Surface | `src/myraidenii/core/{video.c,video.h,board.c}` and focused Core unit tests/evidence/Current only. Core-local `video_frame_copy` gains an opaque read-only Sprite Buffer input; Board adapts its existing owned buffer. Lib, Emulator, other X86, Machine, Product and App code stay unchanged. |
| Applicable Rules | MyRaidenII guide; architecture, coding, documentation, execution and source-policy rules. Video is the sole pixel/composition owner; Sprite Buffer remains the sole mutable/latched RAM owner; Board remains the sole composition/API root. |
| Verification | Add synthetic tests for latched-not-live source, descriptor tile extent and flips, transparent pen, palette group, priority phases, clipping and error preservation. Run focused x64/x86 Core tests, cached complete MyRaidenII selection and repository units, documentation governance and `git diff --check`. No protected ROM or desktop result is claimed. |
| Expected Markers | A live post-latch mutation cannot alter the copied frame; all four priority values have one defined phase; out-of-frame tiles clip; invalid Sprite Buffer reads fail without publishing a partial destination; existing tile-only frame remains unchanged. |
| Asset Needs | Read-only inspected MAME behavior/reference facts only. No ROM, PAL, media, screenshot, trace or external generated data enters the repository. |
| Reporting Requirements | Record the L2 facts, single retained compositor path, interface delta, source/test/doc line totals, verification by width and deferred blend/bank/protection/real-game work. |
| Stop Conditions | A required unresolved bank/extension, blend/shadow algorithm, protected payload, Shared contract, second render path or Board/Machine/Product expansion transfers to a later packet rather than being guessed. |
| Exit Criteria | One Video path consumes only the Sprite Buffer snapshot and existing Graphics/Palette owners; synthetic tests reject wrong phase, live-RAM use, pen visibility, flip/clip and partial publication; named verification passes. |
| Original Owner Request | Use external implementations as L2 evidence and proceed toward a running Raiden II without treating unavailable physical documentation as a repeated blocker. |
| Similar-Issue Sweep | Inspect all frame callers, descriptor consumers, sprite-buffer reads, tile palette bases, output/error paths and any duplicated object-pixel paths. |

## Archived Packet — M1 T4 S47

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S47 follows S46 P1 `a79641f64`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner reiterated on 2026-10-20 that external mature emulator implementations are approved L2 evidence and directed progress without repeated L3 back-and-forth. This packet uses the separately licensed BSD-3-Clause Raiden II sprite-decrypt unit as a narrowly recorded L2 model; exact provenance and notice are reviewed before any retained constants enter the repository. |
| Objective | Add one Core-owned, deterministic decryption transform for the selected Raiden II sprite stream so a later Video compositor receives decoded four-bit sprite pixels rather than encrypted words. |
| Non-goals | No MAME runtime dependency, ROM/media import, executable, new Shared API, second renderer, generic crypto framework, physical-hardware accuracy claim, sprite priority/composition, Board-map change, or host presentation work. |
| Reference Baseline | S44 owns the 32-bit lane-interleaved 8 MiB private sprite stream; S45 owns latched object RAM; S46 owns descriptor decoding. `graphics_interface.h` deliberately has no sprite pixel decoder because its source bytes remain encrypted. |
| Candidate Proposal | Add one private Core decrypt implementation and one public Core sprite-pixel reader. It transforms the existing private stream once after ingress using the finite Raiden II L2 model, preserves all other graphics ingress, and exposes packed 16-by-16 four-bit pixels through the existing Graphics owner. No caller retains or mutates a decoded stream. |
| Files And ABI Surface | `src/myraidenii/core/{graphics.c,graphics.h,graphics_interface.h,sprite_decrypt_data.h,video.c,video.h,CMakeLists.txt}`, owning Core graphics unit, MyRaidenII source-policy/evidence and exact third-party notice only. The additive Core sprite-pixel declaration is the sole public surface; Lib, Emulator, X86 and Board interfaces remain unchanged. |
| Applicable Rules | MyRaidenII guide, architecture, coding, documentation, execution and source policy. Video remains the sole graphics-stream owner; Graphics remains the sole pixel-decoder owner. BSD-3-Clause provenance is retained without linking to, vendoring, or executing MAME. |
| Verification | Met: synthetic known-answer vectors cover word transform, nibble order and bounds; focused graphics/Board tests, complete MyRaidenII selection and complete repository unit selection pass on cached x64/x86 Ninja trees. The restricted runner cannot create the cleanup-test junction; that exact test passes under normal Windows execution on both widths. Documentation governance and `git diff --check` pass. No external ROM or desktop run is claimed. |
| Expected Markers | Every transformed 32-bit word follows the one L2 model; every sprite tile has 16 by 16 four-bit pixels; invalid pointers/index/coordinates reject; release/reset remain one allocation path; no live object RAM access occurs from Graphics. |
| Asset Needs | Read-only local MAME reference checkout only. No ROM, PAL, media or external generated payload enters the repository. |
| Reporting Requirements | Record exact revision/path/license, the L2 limitation, source/test/document delta, public surface, x64/x86 results and deferred sprite compositing/priority/real-game verification. |
| Stop Conditions | A need for an LGPL unit, unreviewed license, ROM contents, a second data path, Board/Shared change, priority/blending semantics or Product/Machine work transfers to a later S. |
| Exit Criteria | Met: one Video-owned private stream is transformed once, Graphics has one bounded sprite-pixel reader, synthetic vectors reject a wrong transform/nibble order/boundary, existing graphics paths stay valid, and all named checks pass. |
| Original Owner Request | External implementations are usable as L2; do not repeatedly block progress by demanding unavailable hardware-level evidence. |
| Similar-Issue Sweep | Inspect all selected graphic ingress/stream consumers, ownership/release paths, table provenance/license, byte order, error returns and duplicate decrypt/pixel paths. |

## Archived Packet — M1 T4 S46

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S46 follows S45 P1 `328e760bf`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed use of external mature emulator implementations as L2 without repeated L3 approval churn, 2026-10-20. |
| Objective | Give one MyRaidenII Core sprite component a bounded decoder for an eight-byte latched sprite descriptor, including tile index, palette/color index, priority, position, dimensions and both flip bits. |
| Non-goals | No graphics decrypt, sprite pixel decode/draw, bank behavior, blending, frame priority composition, Board-map change, ROM read, Shared change, external payload or source/table import. |
| Reference Baseline | S45 now makes the complete 4 KiB latched object RAM available to the later Video owner, but no Core component can yet name or validate a descriptor's fields. |
| Candidate Proposal | Add one independent Core sprite descriptor function that accepts exactly eight little-endian V30 bytes and emits a copied value object. It validates only the bounded input/output contract; later rendering owns object iteration and visibility. |
| Files And ABI Surface | `src/myraidenii/core/{sprite.c,sprite_interface.h,CMakeLists.txt}`, matching Core unit test, evidence and Current only. This adds a Core-local copied descriptor API, with no Board or Shared public interface change. |
| Applicable Rules | MyRaidenII guide, architecture, coding, documentation, source policy and execution rules. Sprite-buffer remains sole RAM owner; the decoder owns only field extraction; tests retain no external bytes. |
| Verification | Passed focused descriptor test x64/x86; complete five-entry MyRaidenII unit selection x64/x86; documentation governance and `git diff --check`. No runnable Product/Machine EXE exists. |
| Expected Markers | Valid synthetic descriptors preserve all named fields; signed 9-bit coordinate boundaries, one-to-eight tile spans, flip bits and input-size failures are explicit; no mutable descriptor or graphics state is retained. |
| Asset Needs | None. Synthetic eight-byte vectors only. |
| Reporting Requirements | Report source/test/doc added/removed/net lines, finite L2 layout facts, width-by-width verification, public API scope and deferred decrypt/draw behavior. |
| Stop Conditions | Any needed decryption table, real ROM content, board-specific sprite bank, priority algorithm, renderer/frame change, Shared API or copied/transliterated source transfers to a later S. |
| Exit Criteria | Met: one Core decoder exposes the finite descriptor fields from exactly eight bytes; synthetic regression covers bit-field/sign/size boundaries; no duplicate parser or rendering path exists. |
| Original Owner Request | Continue implementation toward RAIDEN II using external implementations as L2 instead of treating absent physical L3 evidence as a recurring blocker. |
| Similar-Issue Sweep | Recheck endianness, coordinate sign-extension, all descriptor bit fields, mutable-layout exposure, duplicate field extraction and accidental graphics/buffer ownership overlap. |

## Archived Packet — M1 T4 S45

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S45 follows S44 P2 `a238d3a84`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner directed continued implementation with external emulator behavior/layout accepted as L2 on 2026-10-20, without repeated approval churn for absent L3 sources. |
| Objective | Establish one MyRaidenII Core owner for the selected board's 4 KiB live sprite RAM and its display-latched snapshot, then wire the real Board address and latch trigger to it. |
| Non-goals | No sprite decrypt/decode/draw, object attribute semantics, priority, frame publication, Shared change, ROM import, external payload, second memory path or generic device framework. |
| Reference Baseline | The Board currently leaves `0xC000–0xCFFF` as generic RAM and swallows `0x68E–0x68F` inside a stateless object-write aperture. Accepted L2 references describe sprite RAM and a buffer trigger at those ranges. |
| Candidate Proposal | Add one opaque Core sprite-buffer owner with live/latched storage, bounded read/write/latch/reset operations and a future-consumer snapshot copy. Board replaces the generic RAM range, routes the trigger, resets the owner and removes the trigger from its former stateless aperture. |
| Files And ABI Surface | `src/myraidenii/core/{sprite_buffer.c,sprite_buffer_interface.h,board.c,CMakeLists.txt}`, matching Core unit tests, evidence, Current and no Shared/App files. The Core-local opaque sprite-buffer interface is the only new API. |
| Applicable Rules | MyRaidenII guide, architecture, coding, documentation, source policy and execution rules. Board remains the sole bus owner; sprite buffer remains the sole live/latched data owner; tests use synthetic bytes only. |
| Verification | Passed focused sprite-buffer and Board bus smokes on x64/x86, then the complete four-entry MyRaidenII unit selection on both widths, documentation governance and `git diff --check`. No product EXE exists yet. |
| Expected Markers | Guest writes/readbacks at `0xC000–0xCFFF` use the Board-owned live RAM; a write at either byte of `0x68E–0x68F` copies live into the snapshot; later live writes do not mutate the snapshot; reset clears both. |
| Asset Needs | None. Tests allocate synthetic data only; external game media remains read-only and untouched. |
| Reporting Requirements | Report source/test/doc added/removed/net lines, the two adopted L2 facts, verification by width, Core-local API scope and deferred sprite work. |
| Stop Conditions | Required decrypt tables, object interpretation, source/table import, Shared API, real-ROM read or any independent rendering path transfers to a later bounded S. |
| Exit Criteria | Met: one owner retains both buffers; Board has one live-RAM route and one trigger route; prior stateless trigger handling is removed; unit regression proves copy isolation/reset and the two L2 map facts. |
| Original Owner Request | Continue MyRaidenII toward RAIDEN II using external implementations as L2 rather than treating absent physical L3 material as a recurring blocker. |
| Similar-Issue Sweep | Recheck Board route precedence/overlap, byte/word handling, reset/destruction, RAM fallback removal, snapshot lifetime and all former `0x68E` aperture claims. |

S43 was accepted after actual-change review of `6b5def499`: two owner-local
helpers read only safe CRTC word pairs and apply them to the existing layer
draw path. Synthetic regression proves enable, per-layer X/Y scroll and
modulo-512 source behavior; Board regression retains its public byte-route and
reset proof. Both cached widths passed all three MyRaidenII unit entries and
documentation governance. No external media, artifact, desktop or playable
game claim is made.

## Archived Packet — M1 T4 S44

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S44 follows coordinator-accepted S43 P2 `9468f4cca`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner explicitly directs continued implementation using external emulator behavior/layout as L2 without further authority churn, 2026-10-20. |
| Objective | Correct the one Video graphics ingress so four immutable 2 MiB sprite lanes become their selected 32-bit little-endian 8 MiB stream for a later sprite owner. |
| Non-goals | No sprite decryption, object decode/draw, Board object semantics, priority/blending, Sprite flags interpretation, Shared change, real media read, or external source/table/ROM import. |
| Reference Baseline | Video currently copies the four sprite inputs consecutively into an 8 MiB allocation, while inspected L2 board layout establishes a four-lane 32-bit little-endian sprite region. No current reader depends on their incorrect contiguous-per-file arrangement. |
| Candidate Proposal | Retain one graphics allocation and one loader; interleave the four owned input lanes into the existing sprite-region capacity, name the stream layout explicitly, and extend the existing synthetic graphics smoke with a finite lane-order proof. |
| Files And ABI Surface | `src/myraidenii/core/{video.c,video.h}`, `test/myraidenii/unit/core/graphics_smoke.c`, L2 evidence and task record only; no external function/type ABI change. |
| Applicable Rules | MyRaidenII guide, architecture, coding, documentation and source policy; execution rules. Video retains sole graphics-copy ownership; synthetic tests use no external payload; L2 records only the finite lane organization. |
| Verification | Passed focused graphics/Board smoke on x64/x86; then passed all three cached MyRaidenII unit entries on each width, documentation governance and `git diff --check`. |
| Expected Markers | Every four-byte synthetic stream group preserves lane order and repeated source indices; character/background layouts remain unchanged; loader failure/release behavior remains one allocation/owner. |
| Asset Needs | None; tests allocate synthetic bytes only and do not access external ROM/media. |
| Reporting Requirements | Report source/test/doc added/removed/net lines, the finite L2 lane fact, verification per width, and deferred decrypt/object/render work. |
| Stop Conditions | Any needed decryption table/algorithm, actual sprite object protocol, Board API, Shared change, or external payload is deferred rather than guessed. |
| Exit Criteria | Met: the only sprite ingress is explicitly lane-interleaved; owning Video regression rejects the former file-concatenation layout; Board route regression, prior graphics ownership and all unit entries remain intact. |
| Original Owner Request | Continue implementing MyRaidenII toward RAIDEN II using external implementations as L2 rather than treating absent physical L3 sources as a repeated blocker. |
| Similar-Issue Sweep | Recheck all seven graphics-role offsets, allocation size/overflow, loader/release failures and consumers for duplicate sprite ingress or accidental interpretation. |

## Archived Packet — M1 T4 S43

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S43 follows coordinator-accepted S42 P3 `b1dd46f0f`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner explicitly directed continued MyRaidenII implementation under external emulator L2 evidence without back-and-forth on 2026-10-20. |
| Objective | Make the existing Video composition path consume the finite CRTC active-low Background/Midground/Foreground/Text enables and three tile-layer scroll pairs. |
| Non-goals | No sprite decode/decryption/drawing, base-scroll behavior, text scroll, blend/priority behavior, Machine publication, Shared change, ROM/media input, or copied/transliterated source/table. |
| Reference Baseline | S42 P2 `37cba797a` establishes correct static map/palette/order ownership, while the existing CRTC register file is routed through Board but has no frame effect. |
| Candidate Proposal | Add owner-local CRTC word and enabled helpers; conditionally draw the four existing layers and apply modulo-512 source coordinates for the three 16 by 16 tile layers. Reuse the sole compositor, Board CRTC route, and existing smoke files. |
| Files And ABI Surface | `src/myraidenii/core/video.c`, its public comment only if required, `test/myraidenii/unit/core/{graphics_smoke.c,board_bus_smoke.c}`, L2 evidence, manifests and task record; no function/type ABI change. |
| Applicable Rules | MyRaidenII guide, architecture, coding, documentation and source policy; execution rules. Video remains the single raster/composition owner, Board remains the one CRTC route, and external evidence supplies only finite L2 behavior/layout facts. |
| Verification | Run focused graphics and Board tests on x64/x86; then cached x64/x86 MyRaidenII unit selections, manifests/dependency gates, documentation governance and `git diff --check`. |
| Expected Markers | Active-low layer masking leaves the frame clear when all tiles are disabled; each three scroll pairs shifts only its own layer; a Board bus write changes the same sole Video frame output. |
| Asset Needs | None; all regressions use synthetic buffers and do not read or modify external ROM/media. |
| Reporting Requirements | Report source/test/doc added/removed/net lines, the exact adopted L2 facts, verification per width, and deferred sprite/base-scroll/text-scroll/Machine work. |
| Stop Conditions | Any needed sprite/decryption/base-scroll contract, Shared API, new renderer, external data payload, or behavior beyond the named finite CRTC fields is transferred rather than guessed. |
| Exit Criteria | Met: one Video owner consumes the named enables/scroll pairs, Board retains the only public CRTC route, and synthetic regression proves the previous inert-register behavior cannot recur. Evidence is updated; this product has no file manifest. |
| Original Owner Request | Continue implementation toward RAIDEN II with external implementations admitted as L2, without treating the lack of a physical L3 source as a blocker. |
| Similar-Issue Sweep | Recheck all existing CRTC frame-affecting fields, Video/Board ownership, source-coordinate bounds, layer order/transparency, and public API changes for a second route or unapproved behavior. |

## Archived Packet — M1 T4 S42

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective continuation: M1 T4 S42 P2 corrects the unaccepted P1 tilemap/palette L2 mapping; one session performs coordinator and executor roles. |
| Admission And Approval | The owner approved MAME/other emulator implementations as L2 evidence and explicitly directed continued use without further back-and-forth on 2026-10-20. |
| Objective | Correct the four non-sprite tile-layer RAM ordering and palette bases in the sole MyRaidenII Video composition path, and make its owning smoke reject the former swapped mapping. |
| Non-goals | No sprite decoding/decryption, scroll/enable behavior, blending, rotation, Machine frame publication, external ROM data, copied reference source/table, or Shared change. |
| Reference Baseline | S42 P1 `6944777f4` publishes an initial 320 by 240 frame, but its Mid/Foreground tilemap offsets and palette bases disagree with the recorded L2 source layout. |
| Candidate Proposal | Retain one Video compositor; draw Background from 000h/400h palette, Midground from 800h/420h palette, Foreground from 400h/410h palette, and Text from c00h/700h palette. Strengthen the existing synthetic smoke with distinct entries/colours and transparent peel-down checks. |
| Files And ABI Surface | `src/myraidenii/core/video.c`, `test/myraidenii/unit/core/graphics_smoke.c`, S42 evidence and task record only; no public API/ABI changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy. The L2 implementation is independent, records revision/path facts only, and does not import or transliterate source, tables, ROM data or decryption material. |
| Verification | Run the owning Core graphics and Board tests x64/x86, static/manifest checks, then the required repository unit selections under the documented junction execution context. |
| Expected Markers | Distinct foreground/midground offsets and palette groups are exercised; transparent layers reveal the correct lower layer in the correct order; no alternative composition owner exists. |
| Asset Needs | None; tests use synthetic buffers only and external ROM/media remain untouched. |
| Reporting Requirements | Report source/test added/removed/net lines, exact L2 limitation, verification by width, and all deferred sprite/scroll/frame-publication work. |
| Stop Conditions | Any needed sprite decrypt source/table, ROM extraction, Shared API change, or behavior beyond finite L2 layer mapping is transferred rather than guessed. |
| Exit Criteria | Met: the sole tile composition path conforms to the recorded L2 map/order/palette facts; the regression rejects the former swap; evidence and manifests are updated. |
| Original Owner Request | Continue MyRaidenII implementation with external emulator behavior/layout as approved L2, without repeatedly requesting that authority. |
| Similar-Issue Sweep | Recheck all four tile layers for one owner, source/test mapping agreement, bounds, transparent-pen behavior and absence of copied source/table/decryption material. |

## Archived Packet — M1 T4 S41

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S41 follows accepted S40 P2 `91f7f76fa`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner explicitly authorizes MAME/other emulator implementations as L2 references. Source policy forbids copying/transliterating their source, tables, ROM data or decryption material. |
| Objective | Derive and independently implement the first bounded Core graphics decode/composition contract from recorded L2 source facts, then qualify it with synthetic ROM-free vectors. |
| Files And ABI Surface | MyRaidenII Core video/graphics, its owning unit test, evidence, manifest and task records only. No Shared, Product, external asset or ROM change. |
| Verification | Record source revision/path and adopted finite facts; run x64/x86 focused Core video tests plus the complete repository-only unit suite before S closure. |
| Exit Criteria | Met: the independently implemented character/background decoder passes synthetic regression and records its L2 scope; no reference source/table/ROM payload entered the repository. |

## Archived Packet — M1 T4 S40

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S40 follows accepted S39 P2 `9add13000`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner approved bounded L2 behavioral modeling with MAME as a black-box reference. MAME's public Lua documentation identifies `emu.pause()` and video frame updates as session control; no reference implementation/source is read. |
| Objective | Determine whether a paused external reference can render two synthetic graphics states without CPU/frame animation, yielding a finite repeatable element coordinate/value observation. |
| Non-goals | No MAME/FPGA source or debugger-memory inspection, no ROM/RAM/register/pixel payload retention, screenshot, trace, decoder/render/API/test/artifact change, decryption claim or playable-game claim. |
| Reference Baseline | S40's initial paused repaint produced no byte effect; its advancing mutation/control pair proves the earlier S37 screen difference was time advancement. S39 leaves no original layout source. MAME documents public pause/session and screen/video Lua capabilities. |
| Candidate Proposal | At a bounded post-startup frame, pause the reference, replace only its external tile region with a synthetic state, call the public video update, hold the baseline only in process, toggle one synthetic byte, call video update again, and print only dimensions, difference count/bounds and a checksum. |
| Files And ABI Surface | Documentation/evidence only; one ignored temporary script under a unique `build/` path. No repository production/test/manifest/API/shared/artifact or external media changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy. MAME stays black-box only; all mutations occur in its process and no protected payload leaves it. |
| Verification | Run two identical paused-mutation trials and one no-mutation control; prove the callback/termination remains bounded; retain only declared neutral summary; delete all temporary script/output; run documentation governance and `git diff --check`. |
| Expected Markers | Either a finite stable element coordinate/value fact or an exact documented reason pause/frame-update cannot yield one under containment. |
| Asset Needs | Existing owner-supplied external archive and S35 external PALs, read-only; generated MAME configuration remains only under `nxvm-assets/media-myraidenii/raiden2/mame-config/`. |
| Reporting Requirements | Record MAME version/API class, pause/update outcome, neutral dimensions/checksum/bounds, repeatability and cleanup only. No raw pixel, ROM, RAM, register, trace or implementation content. |
| Stop Conditions | Pause/update needs debugger/source inspection, a saved state, protected payload retention, MAME modification/plugin, archive change, unbounded run, or non-repeatable output. |
| Exit Criteria | A complete bounded element contract is documented for a decoder S, or a truthful blocked field set is transferred without any production source claim. |
| Original Owner Request | Continue MyRaidenII under the approved L2 model and external BYOB assets until RAIDEN II can be run, rather than stopping after a planning-only result. |
| Similar-Issue Sweep | Confirm no temporary script/log/NVRAM/snapshot persists and no second graphics owner, decoder implementation, MAME-derived source/table or protected payload reaches repository state. |

## Archived Packet — M1 T4 S39

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S39 follows accepted S38 P2 `b32ce2ed9`; one session performs coordinator and executor roles. |
| Admission And Approval | The product source policy permits original NEC/Zilog/Yamaha/OKI manuals and board observations as research. This packet does not import, download, commit or derive executable source from any reference. |
| Objective | Locate original/vendor board documentation or independently recorded physical measurement that specifies a finite Raiden II graphics-element layout/attribute contract suitable for an L2 Core decoder admission. |
| Non-goals | No MAME/FPGA/reference-source inspection, no decoder/render implementation, no third-party code import, no ROM/manual payload retention, no source/test/API/artifact change and no playable-game claim. |
| Reference Baseline | S38 proves the existing no-payload MAME black-box method cannot isolate a finite element coordinate result. S40 later corrects S37's unpaired causal attribution. |
| Candidate Proposal | Search only primary/archival metadata and public original-board documentation indexes. Retain URLs, publisher/holder, document identity, license/access facts and only the finite hardware facts directly needed for a later proposal. |
| Files And ABI Surface | `docs/myraidenii/{states,etc/evidence}` only. No product, Core, shared, asset, test, API, manifest or external-media changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy. Original documentation remains external research unless an independent acquisition/usage decision is later approved. |
| Verification | Recheck provenance and whether each result is original/vendor material rather than derived emulator material; record positive evidence or the exact evidence gap; run documentation governance and `git diff --check`. |
| Expected Markers | A finite provenance-qualified graphics contract, or a documented lack of one and explicit transfer boundary. |
| Asset Needs | None. Existing external game/PAL inputs are out of scope and untouched. |
| Reporting Requirements | Record only source identity, ownership/provenance, URL/access, permitted factual scope and limitations. Do not retain a copyrighted manual, screenshots, ROM content, MAME/FPGA implementation detail or raw game data. |
| Stop Conditions | A candidate is derivative/emulator-source based, access requires acquisition without policy approval, the document lacks element-layout facts, or a result would require source/table/transliteration. |
| Exit Criteria | A finite independently sourced contract is ready for a later decoder S, or the unresolved evidence field is transferred without a production claim. |
| Original Owner Request | Continue MyRaidenII under the approved L2 model and external BYOB assets until RAIDEN II can be run, rather than stopping after a planning-only result. |
| Similar-Issue Sweep | Confirm no local research payload, external tool configuration, MAME artifact, decoder implementation, second graphics owner or non-approved reference-derived content is introduced. |

## Archived Packet — M1 T4 S38

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S38 follows accepted S37 P2 `6eb554da4`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized M1/T4 L2 behavioural modeling and external MAME as a black-box research reference. This is a same-T bounded continuation; existing source-policy prohibitions remain in force. |
| Objective | Determine whether controlled synthetic tilemap, palette and graphics mutations can establish a finite coordinate/value graphics-element oracle sufficient to specify one initial Core decoder contract. |
| Non-goals | No MAME source/table/handler import, reading/dumping/retaining ROM or memory content, screenshots, raw traces, production/test/API/artifact change, layer/sprite composition, decryption or playable-game claim. |
| Reference Baseline | S31 fixed the seven image roles; S32 established L2 RGB555 lookup; S36 fixes 320×240; S37 proves a graphics-region mutation changes later visible output reproducibly. |
| Candidate Proposal | In a transient MAME Lua run, install only synthetic in-process graphics state and one known graphics-bit pattern, then retain only a bounded set of pixel coordinates/colours or an all-screen neutral summary. Repeat each admitted observation twice and delete all script/output files. MAME uses the external `nxvm-assets/media-myraidenii/raiden2/mame-config/` directory explicitly; it must not create repository-root configuration. |
| Files And ABI Surface | Documentation/evidence only; one ignored temporary script under a unique `build/` path. No repository production/test/manifest/API/shared/artifact or external media changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy. MAME is black-box only; all mutations occur in its process and no protected bytes or pixel payload leave it. |
| Verification | Prove synthetic isolation by repeatable observations with and without the selected mutation; verify only declared coordinates/colours/checksums are printed; delete all temporary data; run documentation governance and `git diff --check`. |
| Expected Markers | Either a finite replicated element-layout fact table, or an exact reason a coordinate oracle cannot be obtained under containment rules. |
| Asset Needs | Existing owner-supplied external archive and S35 external PALs, read-only; generated external MAME configuration is stored only under `nxvm-assets/media-myraidenii/raiden2/mame-config/`. |
| Reporting Requirements | Record only MAME version/API class, synthetic state classes, neutral coordinates/colours/checksums, repeatability and cleanup. No raw address-to-content dump, image, ROM byte, memory dump or MAME implementation detail. |
| Stop Conditions | The experiment needs source inspection, protected payload retention, an archive change, an unbounded observation, a MAME modification/plugin or non-repeatable output. |
| Exit Criteria | A complete bounded element contract is documented for a decoder S, or a truthful blocked field set is transferred without any production source claim. |
| Original Owner Request | Continue MyRaidenII under the approved L2 model and external BYOB assets until RAIDEN II can be run, rather than stopping after a planning-only result. |
| Similar-Issue Sweep | Confirm no temporary script/log/NVRAM/snapshot persists and no second graphics owner, decoder implementation, MAME-derived source/table or protected payload reaches repository state. |
| Later Correction | S40's repeated no-mutation control proves that S37's later checksum difference was ordinary reference-frame advancement, not established graphics-region sensitivity. |

## Archived Packet — M1 T4 S37

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S37 follows accepted S36 P2 `b6b80ccda`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner approved continued M1/T4 implementation under L2 behavioural evidence, MAME as a black-box reference only, and external BYOB PAL inputs. |
| Objective | Derive a bounded reproducible L2 graphics-element contract from controlled external MAME runtime mutation, or record the exact missing element without guessing a decoder. |
| Non-goals | No MAME source/table/handler import, ROM/image dump or retained payload, screenshot, raw trace, source/test/API/artifact change, renderer/frame publication, decryption claim or playable-game claim. |
| Reference Baseline | S31 owns fixed-role image ingress; S32 owns RGB555 lookup; S36 fixes the external 320×240 screen checkpoint. MAME's published Lua interface exposes memory-region writing and screen observation. |
| Candidate Proposal | Mutate only synthetic in-process bytes in an external reference and retain only neutral dimensions/checksums; use the result to decide whether a decoder contract is actually established. |
| Files And ABI Surface | `docs/myraidenii/{states/CURRENT.md,etc/evidence/}` plus a transient ignored build script only. No source, test, manifest, shared component, asset or executable changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy. MAME remains research-only, external inputs read-only, and protected payload is never retained. |
| Verification | Run two identical bounded trials, verify official Lua API capability, remove the transient script/output, run documentation governance and `git diff --check`. |
| Expected Markers | A finite L2 fact table or a precise missing-contract transfer; no production-behaviour claim. |
| Asset Needs | Existing owner archive and S35's external PAL files, read-only and untracked. |
| Reporting Requirements | Record tool/API class, synthetic mutation class, neutral repeatability and cleanup; never record raw memory/pixel/ROM content. |
| Stop Conditions | Source inspection, retained protected data, archive mutation, non-repeatability, unbounded trace, or a claim stronger than L2 is required. |
| Exit Criteria | Evidence establishes a complete bounded graphics-element contract, or truthfully records the exact unresolved element with all transient data removed. |
| Original Owner Request | Continue MyRaidenII under owner-approved L2 evidence and external BYOB PAL setup toward running RAIDEN II. |
| Similar-Issue Sweep | Confirm no MAME configuration/NVRAM/snapshot/log/script survives and no second graphics owner, renderer or source-derived layout enters the repository. |

## Archived Packet — M1 T4 S36

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S36 follows accepted S35 P2 `4744a53e4`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner approved continuing implementation under L2 behavioral evidence and explicitly authorized external BYOB PAL inputs. This packet uses MAME's documented Lua black-box API only; it imports no source, table, handler or protected payload. |
| Objective | Establish one reproducible, neutral selected-set screen checkpoint: visible dimensions plus a non-reversible byte-stream checksum at a declared emulated frame. |
| Non-goals | No screenshot, pixel dump, raw trace, ROM/memory/register capture, decoder/layout/decryption implementation, renderer/frame, shared change, product artifact or playable-game claim. |
| Reference Baseline | S35 makes current MAME 0.289 accept the owner archive plus the two external PAL files. MAME documents `-autoboot_script`, `screen:pixels()` and `machine:exit()` as public scripting facilities. |
| Candidate Proposal | Create one transient Lua file outside the repository, wait for a fixed video-frame count, compute Adler-32 over the returned visible-pixel bytes, print only tag/width/height/checksum/frame count, schedule exit, retain those neutral values and delete the script. |
| Files And ABI Surface | `docs/myraidenii/{states/CURRENT.md,etc/evidence/}` only. No source, test, manifest, API, asset, archive or executable changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy. The probe is black-box, bounded and deletes all transient output; BYOB PALs remain external/untracked. |
| Verification | Run the probe twice with identical current-MAME options and external paths; require same dimensions/checksum and a bounded clean exit each time. Confirm the Lua file/output are deleted; run documentation governance and `git diff --check`. |
| Expected Markers | A stable selected screen tag, dimensions and checksum at the exact declared frame; no retained pixel data and no repository asset changes. |
| Asset Needs | Existing owner archive plus S35's owner-approved external PAL files, all read-only. |
| Reporting Requirements | Record MAME version, command class, frame number, neutral metadata/checksum, repeatability, cleanup and limitations. Do not retain payload, pixels, screenshots or memory state. |
| Stop Conditions | Lua API cannot yield a stable visible frame, output differs between identical runs, probe needs protected content capture, or any proposed decoder/layout claim would exceed neutral black-box evidence. |
| Exit Criteria | A repeatable, cleaned-up neutral screen checkpoint or an exact documented failure with no code changes; any decoder work remains a separate reviewed S. |
| Original Owner Request | Continue MyRaidenII after PAL acquisition and connect it through compilation/runtime evidence. |
| Similar-Issue Sweep | Confirm no MAME config/NVRAM/snapshot/log or script remains in repository/assets; verify MAME reads both external roots only and no raw data enters task evidence. |

## Archived Packet — M1 T4 S35

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S35 follows accepted S34 P2 `bce13d2b8`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner explicitly authorizes downloading the two required PAL images as external BYOB inputs, placing them only under `O:\repos.hobby\nxvm-assets`, without Git/manifest/EXE inclusion. This is a recorded exception to the default MyRaidenII source-policy acquisition restriction. |
| Objective | Acquire, hash-verify and stage only the PAL images required by current MAME's Raiden II verifier, then prove the current black-box runner accepts the existing owner archive plus those external inputs. |
| Non-goals | No source import, decoder/renderer/frame implementation, ROM/archive commit, asset manifest inclusion, EXE embedding, modification of existing owner archive, screenshot/trace retention, or playable-game claim. |
| Reference Baseline | Current MAME 0.289 requests `jj4b02__ami18cv8-15.u0342` (341 bytes, SHA-1 `8b46f6673ddf11efbc3394ae423ec89d4a1283bf`) and `jj4b01__mmipal16l8bcn.u0341` (279 bytes, SHA-1 `95ce9cfbfb280dfc6a326e378684eff3c6f54701`). S34 established that historical MAME can execute without the first dump. |
| Candidate Proposal | Download a published split-set archive to a temporary external staging path, extract exactly the two named PAL files, verify their size/SHA-1, delete the temporary archive, then run current MAME verification and one bounded headless launch with the existing archive plus the staged PAL directory. |
| Files And ABI Surface | External BYOB assets under `O:\repos.hobby\nxvm-assets\media-myraidenii\raiden2\roms\raiden2`; repository documentation/evidence only. No source, test, manifest, API, asset archive or executable changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy, with the owner-approved external BYOB acquisition exception recorded above. Inputs remain external and untracked. |
| Verification | Verify exact filenames, sizes and SHA-1; confirm the staging archive is deleted; run current MAME `-verifyroms` and one bounded headless launch against combined external paths; run documentation governance and `git diff --check`. |
| Expected Markers | Both exact hashes match; current MAME no longer reports missing PALs; headless process terminates within budget; Git has no PAL/ROM additions. |
| Asset Needs | Owner-approved external PAL inputs only; the existing archive stays read-only and unmodified. |
| Reporting Requirements | Record source URL, exact hashes, external location, verifier/launch result and cleanup. Do not retain or report protected payload content. |
| Stop Conditions | Hash/size mismatch, extra extracted media, need to modify the owner archive, a request to commit/embed inputs, or evidence that current MAME cannot combine the staged files with the archive. |
| Exit Criteria | Current MAME accepts the two external PALs and completes its bounded black-box launch, or the exact combined-path limitation is documented without a repository workaround. |
| Original Owner Request | Download the PAL into nxvm-assets as BYOB, then compile/connect it. |
| Similar-Issue Sweep | Verify no temporary archive remains, no PAL/ROM is staged under the repository, no existing asset is overwritten and no protected input is added to Git. |

## Archived Packet — M1 T4 S34

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S34 follows accepted S33 P2 `3e708f2af`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner asked to source the missing PAL from MAME and continue. Source policy forbids downloading protected game/PAL data, so this packet uses only an official historical MAME binary as a transient black-box research tool. |
| Objective | Establish whether the existing owner archive can supply a lawful executable black-box baseline without obtaining either missing PAL dump. |
| Non-goals | No PAL/ROM download, archive mutation, source/table/handler import, graphics decoder, renderer/frame, shared change, screenshot/trace retention, playable-game claim or product artifact. |
| Reference Baseline | S33 used current MAME 0.289, whose strict verifier rejected two PAL blobs. The owner archive remains read-only at its recorded identity. |
| Candidate Proposal | Download the official MAME 0.182 Windows binary outside the repository; verify its identity, run `-verifyroms` and one bounded headless launch against the existing archive; retain only neutral status/speed observations. |
| Files And ABI Surface | `docs/myraidenii/{states/CURRENT.md,etc/evidence/}` only. No source, test, manifest, API, asset or executable changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy. MAME is research-only; protected inputs are read-only and no output payload is retained. |
| Verification | Verify the downloaded file is a PE, record its SHA-256, run official MAME `-verifyroms` and one ten-second headless launch, then remove the external tool directory after retaining neutral evidence. Run documentation governance and `git diff --check`. |
| Expected Markers | Historical verifier calls the set `best available` despite the no-good PAL; headless process terminates within its ten-second budget; no PAL is acquired. |
| Asset Needs | Existing owner-supplied external archive only; no new asset is accepted or stored. |
| Reporting Requirements | Record source, tool hash, commands, neutral outcome, cleanup and precise limit: executable behavior does not establish a decoder/layout contract. |
| Stop Conditions | Any need to download or preserve PAL/ROM data, inspect/copy third-party implementation, retain protected video/audio output, make decode claims from a source table, or modify production code without a separate contract. |
| Exit Criteria | A reproducible lawful black-box baseline or documented failure; archive S34 with the correction and transfer only the still-needed layout/behavior contract to later Video work. |
| Original Owner Request | Search/download missing PAL into external assets and compile/connect it. |
| Similar-Issue Sweep | Check that no tool, temporary configuration, archive output, screenshot, trace or downloaded protected media remains under the repository or external asset root. |

## Archived Packet — M1 T4 S33

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S33 follows accepted S32 P2 `fb7c3f5a4`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized L2 behavior modeling when L3 primary hardware detail is unavailable. This packet permits an external emulator only as a transient black-box reference; it does not authorize source/table/handler import. |
| Objective | Establish whether a lawful, reproducible behavioral-oracle workflow can qualify later graphics layout/decryption work without exposing protected game bytes or copying third-party implementation. |
| Non-goals | No MyRaidenII production/test change, graphics decode, decryption, renderer/frame, shared change, ROM commit, screenshot/trace retention or playable-game claim. |
| Candidate Proposal | Obtain one official upstream emulator binary outside the repository, pin its release identity/hash, run it only against the owner-supplied archive with a bounded controlled launch, and retain only neutral observations/checkpoints. If its behavior cannot produce an independent layout contract, record that exact stop rather than invent a decoder. |
| Files And ABI Surface | `docs/myraidenii/{states/CURRENT.md,etc/evidence/}` only. No source/API/manifest/asset/product artifact change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source policy. External emulator remains research-only, all protected media read-only, and neither bytes nor derived decode tables are retained. |
| Verification | Verify source identity/hash, bounded-process cleanup, no retained protected outputs, documentation governance and `git diff --check`. No claim that reference execution proves hardware accuracy. |
| Stop Conditions | Need to inspect/copy/provide third-party implementation or ROM bytes, make a decoder claim from a source table, commit the external tool/output, or change production code without a separately reviewed contract. |
| Exit Criteria | A recorded, reproducible black-box workflow with a clear next contract or a documented insufficiency that leaves production unchanged. |
| Original Owner Request | Continue MyRaidenII under the authorized L2 model boundary rather than require unavailable L3 proof. |
| Similar-Issue Sweep | Check output retention, archive write access, process/temporary cleanup, output paths, license/source identity and whether any proposed fact is actually independent behavior rather than a copied source assertion. |

## Archived Packet — M1 T4 S32

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S32 follows accepted S31 P2 `97361495e`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation and L2 models where primary hardware detail is unavailable. This packet changes only MyRaidenII Core/tests/documentation. |
| Objective | Give the existing 2048-word private Video palette one bounded RGB32 interpretation for a later native-frame owner. |
| Non-goals | No graphics ROM decode, tile/sprite layout, decryption, brightness, priority, scroll, frame publication, Machine/Product route, Shared change or playable-game claim. |
| Reference Baseline | S25 admits a complete 2048-word palette image without channel interpretation. Shared accepts 0x00RRGGBB frames, but MyRaidenII has no native frame yet. |
| Candidate Proposal | Add one Video-local checked palette lookup that interprets the stored 15 low bits as L2 RGB555, expands each 5-bit component to 8 bits and returns 0x00RRGGBB. Keep raw palette ownership and failed-load preservation unchanged. |
| Files And ABI Surface | `src/myraidenii/core/{video.c,video.h}`, existing Board smoke, CURRENT and one evidence record. No Shared/public component API, asset, ROM, Product or Machine change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. The mapping remains L2, one Video owner and no imported source/table/algorithm. |
| Verification | Focused x64/x86 Board smoke with synthetic palette vectors and bounds/argument failure; existing selected-set probe; documentation governance and `git diff --check`. |
| Expected Markers | Zero, individual primary extremes and a mixed synthetic RGB555 word produce exact RGB32 values; invalid index/pointer leaves caller output unchanged; no frame is published. |
| Asset Needs | None. Tests use synthetic palette words only; no external archive access, extraction or content observation. |
| Reporting Requirements | Record the L2 source/limits, exact bit/expansion rule, failed-input behavior, actual diff and verification; state that this does not establish selected-board palette hardware accuracy. |
| Stop Conditions | Need to import a reference layout/table/handler, infer brightness/alpha, touch Shared, create a renderer/frame path, inspect protected media or claim exact board colour. |
| Exit Criteria | One reviewed MyRaidenII P with bounded conversion proof, dual-width focused qualification, evidence and cleanup; otherwise revert the whole interpretation rather than add alternate color paths. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Check raw palette load/reset, all color extraction shifts, output alpha, index bounds, caller output preservation and existing RGB32 frame conventions so no duplicate palette converter or format appears. |

## Archived Packet — M1 T4 S31

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S31 follows accepted S30 P2 `0860cdeee`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continued MyRaidenII implementation and bounded L2 models without source import. This packet changes only MyRaidenII Core and its owned unit tests/documentation. |
| Objective | Establish the one Board-to-Video ingress for the selected set's immutable character, background and sprite image roles, with exact owner-supplied inventory sizes and lifetime rules. |
| Non-goals | No ROM extraction, protected media commit, decoder/decryption algorithm, tile/sprite semantics, frame publication, Machine/Product implementation, Shared change, renderer, or playable-game claim. |
| Reference Baseline | S30 reaches its containment budget with no remaining selected control-window fault. The audited inventory identifies one 128 KiB character image, two 2 MiB background images and four 2 MiB sprite images; Core currently accepts only program lanes. |
| Candidate Proposal | Extend the existing Board creation config with one fixed-role immutable image bundle. Validate a supplied bundle is complete; Video privately copies the roles so the caller may release staging data after creation, matching the existing program-lane lifetime. |
| Files And ABI Surface | `src/myraidenii/core/{board.c,board_interface.h,graphics_interface.h,video.c,video.h}`, existing Core Board smoke, CURRENT and one evidence record. This is an App-owned Core API extension only; no Shared API, asset, external archive or product artifact changes. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. Preserve Core's inward dependencies, one Video asset owner, copied/lifetime-safe public input and `lib_status` failures. |
| Verification | x64/x86 Board smoke for exact input validation and copy/lifetime; existing selected-set probe to prove no program/control regression; documentation governance and `git diff --check`. |
| Expected Markers | Missing, mismatched or partial image roles reject creation without a Board; accepted synthetic role images remain owned by Video after caller staging is changed/released; no frame, decoder or external media is retained. |
| Asset Needs | Existing inventory metadata only. Tests create synthetic in-memory role images and never open, extract, retain or inspect the owner-supplied archive. |
| Reporting Requirements | Record the role/size/lifetime contract, one-owner proof, model grade/limits, actual diff and verification; explicitly state that asset ingress is not graphics decoding or output. |
| Stop Conditions | Need to inspect/copy protected ROM content, infer graphics layout/decryption, add a generic asset registry, create a second state owner, touch Shared, or publish an incomplete frame. |
| Exit Criteria | One reviewed MyRaidenII P with exact role validation and copied-lifetime proof, dual-width focused qualification, evidence and cleanup; otherwise abandon the whole ingress change without placeholder compatibility. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Board creation rollback, program/image role validation, Video reset/destroy, caller lifetime, every role's exact size and test fixtures were checked; no raw external asset is retained or another owner is introduced. |

| S | Delivered scope | Receipt |
| --- | --- | --- |
| S1 | Finite Video/Sprite convergence ledger; no invented receiver admitted without a lawful flag-family consumer contract. | P1 `ac0872270`; coordinator review: documentation governance and `git diff --check` passed. |
| S2 | Lawful-source disposition: existing sources cannot establish the sprite-control consumer contract, so code remains correctly blocked. | P1 `f67876e8e`; coordinator review: documentation governance and `git diff --check` passed. |
| S3 | Public FPGA implementation provenance review; it is MAME-derived/GPL and supplies no independent Video/Sprite contract. | P1 `ec71c2227`; coordinator review: documentation governance and `git diff --check` passed. |
| S4 | Owner-authorized L2 sprite-flags latch from reference-observed behavior; no imported implementation or claimed decode/render effect. | P1 `2276bbe2c`; selected-set x64/x86 both advance past the prior flags stop; complete repository units pass 669/669 on x64 and x86. |
| S5 | Selected-set-observed `0x696--0x697` Board-local write-only L2 hole, independently bounded from Video/Sprite state. | P1 `bc67b7bbc`; x64/x86 Board and selected-set probes pass; post-change repository-only units pass 642/642 per width; [L2 evidence](../etc/evidence/t4-s5-selected-control-hole-l2.md). |
| S6 | Selected-set-observed `0x69c--0x69d` Board-local write-only L2 hole, independently bounded from Video/Sprite state. | P1 `e317a10b8` accepted by coordinator review; x64/x86 Board and selected-set probes pass; post-change repository-only units pass 642/642 per width; [L2 evidence](../etc/evidence/t4-s6-selected-control-hole-l2.md). |
| S7 | Selected-set-observed `0x692--0x693` Board-local write-only L2 hole, independently bounded from Video/Sprite state. | P1 `f4ebdcf4f` accepted by coordinator review; x64/x86 Board and selected-set probes pass; post-change repository-only units pass 642/642 per width; [L2 evidence](../etc/evidence/t4-s7-selected-control-hole-l2.md). |
| S8 | Exact selected-set-observed `0x69a--0x69b` Board-local write-only L2 hole. | P1 `fa34720df` accepted by coordinator review; x64/x86 focused Board and selected-set probes advance to the independent next stop `0x690`; [L2 evidence](../etc/evidence/t4-s8-selected-control-hole-l2.md). |
| S9 | Exact selected-set-observed `0x690--0x691` Board-local write-only L2 hole. | P1 `b576fcae5` accepted by coordinator review; x64/x86 focused Board and selected-set probes reach the separate COP-owned `INVALID_STATE` boundary; [L2 evidence](../etc/evidence/t4-s9-selected-control-hole-l2.md). |
| S10 | Bounded Board-owned COP failure attribution for the selected set. | P1 `6a79f1102`; x64/x86 probes both identify command `0x5205`, first failed DMA address `0x6a0`, and existing `INVALID_STATE`; complete repository-only units pass 642/642 on each width. [Evidence](../etc/evidence/t4-s10-cop-failure-attribution.md). |
| S11 | L2 sprite-protection upload aperture from independently observed reference address ownership. | P1 `a9c048fd9`; x64/x86 focused Board and selected-set probes reach the separate Video/CRTC receiver at `0x600`; complete repository units pass 642/642 per width. [Evidence](../etc/evidence/t4-s11-sprite-protection-upload-l2.md). |
| S12 | L2 Video-owned CRTC register aperture from independently observed reference address ownership. | P1 `9042cdd35`; x64/x86 Board and selected-set probes advance from `0x600` to `0x640`; complete repository units pass 642/642 per width. [Evidence](../etc/evidence/t4-s12-crtc-register-aperture-l2.md). |
| S13 | L2 CRTC write-only extension at the exact next selected-set stop. | P1 `22d47c4b0`; P2 `24546816b`; x64/x86 focused Board tests and selected-set probes advance from `0x640` to the next independent stop `0x658`; complete repository-only units pass 669/669 on each width. [Evidence](../etc/evidence/t4-s13-crtc-write-extension-l2.md). |
| S14 | Bounded attribution of the selected set's first unowned control-window access at `0x658`. | P1 `f8fc5f867` accepted by coordinator review: x64/x86 focused Board tests and selected-set probes identify the same one-byte write while preserving `INVALID_STATE`; all 642 repository unit cases pass per width when the known temporary-output-sensitive DAG negative case is executed separately from the other 641 cases. [Evidence](../etc/evidence/t4-s14-control-fallback-attribution.md). |
| S15 | Exact selected-set word-write receiver at `0x658--0x659`, separately owned from CRTC. | P1 `0392b97e2` accepted by coordinator review: x64/x86 focused Board tests and selected-set probes accept only the complete word span, then reach the same independent next byte-write stop at `0x65a`; all 642 repository unit cases pass per width when the temporary-output-sensitive DAG negative case is executed separately from the other 641 cases. [Evidence](../etc/evidence/t4-s15-object-write-sink-l2.md). |
| S16 | Exact selected-set word-write receiver at `0x65a--0x65b`, separately owned from CRTC and S15. | P1 `84f3023fb` accepted by coordinator review: x64/x86 focused Board tests and selected-set probes accept only either exact word span, reject the cross-pair without RAM fallback, then reach the same independent next byte-write stop at `0x65c`; all 642 repository unit cases pass per width when the temporary-output-sensitive DAG negative case is executed separately from the other 641 cases. [Evidence](../etc/evidence/t4-s16-object-write-sink-l2.md). |
| S17 | Exact selected-set word-write receiver at `0x65c--0x65d`, separately owned from CRTC and S15--S16. | P1 `a815a6a0a` accepted by coordinator review: x64/x86 focused Board tests and selected-set probes accept only the three exact word pairs, reject cross-pairs without RAM fallback, then reach the same independent next byte-write stop at `0x65e`; all 642 repository unit cases pass per width when the temporary-output-sensitive DAG negative case is executed separately from the other 641 cases. [Evidence](../etc/evidence/t4-s17-object-write-sink-l2.md). |
| S18 | Source-bounded L2 replacement of the incremental pairs with the complete unowned object write aperture `0x650--0x69f`. | P1 `cdd761ac0`; x64/x86 Board smoke and selected-set probes pass; complete repository unit suites pass 642/642 per width when the temporary-output-sensitive DAG negative case is executed separately. [Evidence](../etc/evidence/t4-s18-object-aperture-l2.md). |
| S19 | Selected-set-observed tile-bank-2 Board register at `0x470--0x471`. | P1 `7258833b8`; x64/x86 Board smoke passes, both selected-set probes advance to `0x6cc`, and the full 642-case unit qualification passes per width. [Evidence](../etc/evidence/t4-s19-tile-bank-2-l2.md). |
| S20 | Selected-set-observed tile-bank-01 latch at `0x6cc` plus adjacent `0x6cd` no-op. | P1 `229b564bb`; P3 `8ad61e876` corrects the overwide latch. x64/x86 Board smoke passes, both selected-set probes advance to `0x6c4`, and the full 642-case unit qualification passes per width. [Evidence](../etc/evidence/t4-s20-tile-bank-01-l2.md). |
| S21 | Selected-set-observed sprite-protection constant write span at `0x6c4--0x6c5`. | P1 `448691874`; x64/x86 Board smoke passes, both selected-set probes advance to `0x6c0`, and the full 642-case unit qualification passes per width. [Evidence](../etc/evidence/t4-s21-sprite-protection-constant-l2.md). |
| S22 | Bounded sprite-protection register group at `0x6c0--0x6c3` and `0x6c6--0x6c7`. | P1 `6d0246f46`; x64/x86 Board smokes and selected-set probes pass; complete repository unit suites pass 642/642 per width. [Evidence](../etc/evidence/t4-s22-sprite-protection-registers-l2.md). |
| S23 | Attribute the selected-set's rejected COP DMA trigger before considering any new DMA mode. | P1 `bcbaeeeac`; x64/x86 probes identify rejected raw mode `0x0015` at `0x6fc`; final complete units pass 642/642 per width. [Evidence](../etc/evidence/t4-s23-cop-dma-trigger-attribution.md). |
| S24 | Record the selected DMA context in the existing COP failure observation. | P1 `bf3e3f396`; x64/x86 probes identify source `0x07c0`, size `0x00ff` and destination `0x0000` for rejected mode `0x0015`; final complete units pass 642/642 per width. [Evidence](../etc/evidence/t4-s24-cop-dma-context-attribution.md). |
| S25 | L2 fixed mode-`0x0015` palette receiver from permitted research and the bounded owner-set descriptor. | P1 `f96557a77`; x64/x86 probes advance to separate mode `0x0014`; complete repository unit suites pass 642/642 per width. [Evidence](../etc/evidence/t4-s25-palette-dma-l2.md). |
| S26 | Capture the selected mode-`0x0014` relative-address setup in the existing COP failure observation. | P1 `0c692e3b5`; x64/x86 probes identify `relative=0`; complete repository unit suites pass 642/642 per width. [Evidence](../etc/evidence/t4-s26-tilemap-dma-context-attribution.md). |
| S27 | L2 fixed mode-`0x0014` tilemap receiver from its selected bounded descriptor. | P1 `63b7c68bc`; x64/x86 Board smokes and owner-set probes advance to an independent Board-control stop; complete repository unit suites pass 642/642 per width. [Evidence](../etc/evidence/t4-s27-tilemap-dma-l2.md). |
| S28 | L2 exact selected-set `0x6ca` write-only no-op. | P1 `d62e0deee`; P2 `7efca76c0`; x64/x86 Board smoke and selected-set probes advance to `0x6d8`; full 642-case unit qualification passes per width. [Evidence](../etc/evidence/t4-s28-control-noop-l2.md). |
| S29 | L2 Sprite-protection X/Y/max-X/source endpoint group. | P1 `6ebe6cd9c`; x64/x86 Board smoke and selected-set probes pass the former `0x6d8` stop and reach `0x762`; full 668-case qualification and the separately run dependency-DAG negative pass per width. [Evidence](../etc/evidence/t4-s29-sprite-protection-latches-l2.md). |
| S30 | L2 Sprite-protection destination read endpoint. | P1 `532ef5a8f`; x64/x86 Board smoke and selected-set probes pass the former `0x762` stop; probes end only at their existing containment budget, and full 668-case qualification plus the separately run dependency-DAG negative pass per width. [Evidence](../etc/evidence/t4-s30-sprite-protection-destination-output-l2.md). |
| S31 | Fixed-role graphics image ingress, lifetime and creation validation. | P1 `197ec9b3c`; x64/x86 Board smoke and selected-set startup probes pass. [Evidence](../etc/evidence/t4-s31-graphics-image-ingress.md). |
| S32 | Bounded Video-owned RGB555 to `0x00RRGGBB` palette lookup. | P1 `822f76ba5`; x64/x86 Board smoke and selected-set startup probes pass. [Evidence](../etc/evidence/t4-s32-palette-rgb555-l2.md). |
| S33 | Recorded the current-MAME verifier limitation without source import or retained media output. | P1 `9b179c83d`; current MAME rejects the supplied archive for PAL blobs. [Evidence](../etc/evidence/t4-s33-black-box-oracle-disposition.md). |
| S34 | Corrected the black-box baseline with historical official MAME; no PAL/ROM was acquired. | P1 `c895eaca0`; the bounded historical run executes the supplied archive with the absent PAL marked no-good-dump. [Evidence](../etc/evidence/t4-s34-historical-mame-oracle.md). |
| S35 | Connected owner-approved external PAL BYOB inputs to current-MAME verification. | P1 `2ea80ac66`; both hashes match and current MAME verifies/runs the combined inputs. [Evidence](../etc/evidence/t4-s35-external-pal-byob.md). |
| S36 | Established a repeatable, neutral current-MAME screen checkpoint. | P1 `ded2d0a81`; two bounded runs agree on 320×240 at frame 600 without retained pixel output. [Evidence](../etc/evidence/t4-s36-mame-screen-checkpoint.md). |
| S41 | Owner-authorized L2 character/background graphics decoder primitive. | P1 `b15bf1768`; x64/x86 focused and MyRaidenII unit groups pass. Both full 643-case repository unit selections complete; the controlled junction-only cleanup case requires the authorized execution context and passes separately on both widths. [Evidence](../etc/evidence/t4-s41-l2-graphics-layout.md). |

## Archived Packet — M1 T4 S30

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S30 follows accepted S29 P2 `6e1b1b5ee`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continuing MyRaidenII and L2 models derived from external emulator research without source import; this packet changes only MyRaidenII. |
| Objective | Receive exactly the selected program's read pair `0x762--0x763` as a Board-owned L2 Sprite-protection destination-output endpoint, so it no longer falls through the unmapped control window. |
| Non-goals | No Sprite-protection algorithm, decryption, object transfer, new output state, write access, timing claim, rendering/frame effect, Shared/public API, ROM inspection, asset change or playable-game claim. |
| Reference Baseline | S29's dual-width probes next stop at a one-word read `0x762`. Permitted L2 map research identifies the pair as a Sprite-protection destination output. Existing Board route `0x6c6--0x6c7` is the sole private destination latch in the same bounded mechanism. |
| Candidate Proposal | Add one exact read-only replacement route that returns the existing reset-zero destination latch; reuse its current byte/word lane callbacks, retain the `0x6c6` write-only ingress and add no storage or helper. This is a declared L2 mirror, not a claim that all protection semantics are modeled. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, existing selected-set startup probe, CURRENT and one L2 evidence record. No Shared/public header, media, asset or product artifact change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. The model is L2 only; one Board state owner, `lib_bool`/LIB_NULL/lib_status and inward dependencies remain required. |
| Verification | Focused x64/x86 Board smoke; x64/x86 selected-set probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | The exact pair reads the existing destination latch through both byte lanes; writes remain rejected; reset returns zero; both probes pass the former `0x762` boundary without a widened fallback. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient program-lane staging only, no content dump, raw trace or screenshot retention. |
| Reporting Requirements | Record L2 basis/limit, single-owner/no-second-state proof, exact access contract, verification result, diff size, next stop and remaining non-goals. |
| Stop Conditions | Any need to infer a protection algorithm, attach a Sprite/Video consumer, add new mutable state or Shared API, accept write access, inspect protected ROM content, diverge by width or retain media. |
| Exit Criteria | One reviewed MyRaidenII P with exact endpoint proof/evidence, dual-width qualification and cleanup; otherwise transfer/refuse the whole endpoint without widening a fallback. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Check all existing Sprite-protection queries and routes, byte/word splitting, read/write directions and reset so the new read endpoint neither adds state nor changes existing route ownership. |

## Archived Packet — M1 T4 S29

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S29 follows accepted S28 P3 `f871e1185`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner authorized continuing MyRaidenII and standing L2 models using external emulator research while source-policy restrictions remain in force; this packet changes only MyRaidenII. |
| Objective | Receive the complete selected Sprite-protection endpoint group `0x6d8--0x6df` with its map-established byte/word access directions, so the selected program can pass its current `0x6d8` write without a generic control fallback. |
| Non-goals | No sprite decryption, object transfer, frame/render effect, protection algorithm, register readback beyond the mapped max-X pair, timing claim, Shared/public API, ROM inspection, asset change or playable-game claim. |
| Reference Baseline | S28's dual-width selected-set probes stop at one-byte write `0x6d8`. Permitted L2 map research identifies pairs `0x6d8/0x6da/0x6dc/0x6de` as Sprite-protection X, Y, max-X and source respectively; only max-X is mapped readable. |
| Candidate Proposal | Extend the existing private Board Sprite-protection latch owner with four reset-zero `lib_u16` pairs. Preserve existing Core byte splitting and little-endian lanes; X, Y and source are write-only, max-X is readable/writeable. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, existing selected-set startup probe, CURRENT and one L2 evidence record. No Shared/public header, media, asset or product artifact change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. The model is L2 only; `lib_bool`/LIB_NULL/lib_status and inward dependencies remain required. |
| Verification | Focused x64/x86 Board smoke; x64/x86 selected-set probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | All four pairs accept contained byte/word writes; only max-X read/inspect succeeds; reset clears readable max-X; both probes advance beyond `0x6d8` with no retained protected payload. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient program-lane staging only, no content dump, raw trace or screenshot retention. |
| Reporting Requirements | Record source grade, exact access contract, local state/no-effect boundary, verification result, diff size, next stop and remaining non-goals. |
| Stop Conditions | Any need to infer protection/render/decryption semantics, add a generic register framework or Shared API, accept a different access contract, inspect protected ROM content, diverge by width or retain media. |
| Exit Criteria | One reviewed MyRaidenII P with exact endpoint proof/evidence, dual-width qualification and cleanup; otherwise transfer/refuse the whole group without widening a fallback. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Check existing Sprite-protection latch fields, byte/word lane handling, query/read/write directions, reset and nearby `0x6ce` flags/`0x6fc` DMA routes so no duplicate state owner or widened control path remains. |

## Archived Packet — M1 T4 S28

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S28 follows accepted S27 P2 `58a038ff4`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner's standing L2 authorization permits this bounded address-owner model; the source policy continues to forbid importing code, tables, algorithms or protected media. |
| Objective | Receive only the selected program's exact one-byte write at `0x6ca` as a write-only no-op. |
| Non-goals | No `0x6cb` ROM bank, readback, retained register state, generic control window, tile/sprite semantics, Shared change, ROM inspection or playable-game claim. |
| Reference Baseline | S27's x64/x86 probes agree on a byte write at `0x6ca`. Permitted L2 map research distinguishes that byte as a no-op from the adjacent `0x6cb` Raiden II program-ROM bank endpoint. |
| Candidate Proposal | Add one exact Board replacement route that reuses the existing selected-control no-op owner; read and inspect remain refused. A wider access is left to the existing Core byte splitter, whose adjacent `0x6cb` lane already has its independent bank owner. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, startup probe, CURRENT and one evidence record. No Shared/public API, media, asset or product artifact change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. The address model is L2 only. |
| Verification | Focused x64/x86 Board smoke; x64/x86 selected-set probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | `0x6ca` write succeeds without state/readback; adjacent `0x6cb` remains owned by its existing bank route; both probes advance to the next independent stop. |
| Stop Conditions | Any need to combine the byte with `0x6cb`, retain behavior, add a generic route, change Shared, inspect ROM payload or diverge by width. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer if the boundary cannot stay exact. |
| Original Owner Request | Continue MyRaidenII under permitted L2 evidence without fabricating a full hardware model. |
| Similar-Issue Sweep | Check existing no-op route boundaries, wider-write splitting, sprite-object overlap and reset so this byte cannot silently widen a neighboring owner. |

S28 is closed. The Board receives only the exact selected one-byte `0x6ca`
write as a state-free, write-only no-op. The existing Core byte splitter keeps
the adjacent `0x6cb` bank route independent. The old unsupported-DMA Board
smoke row now uses still-unimplemented `0x0016`: S27 made `0x0014` a legal
tilemap mode, so retaining it as the failure row would test stale behavior.
The dual-width focused Board smokes, selected-set probes and complete 642-case
unit qualifications pass; the dependency-DAG negative case is executed
separately because its probe creates an isolated temporary tree. No Shared
source/API, ROM/media payload or product artifact changed.

## Archived Packet — M1 T4 S23

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S23 follows accepted S22 P2 `c39d84c04`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's standing approval permits bounded diagnostic and L2 work under the MyRaidenII source policy. The source policy still forbids importing code, tables, algorithms or protected media. |
| Objective | Record the existing COP DMA trigger rejection through the existing bounded failure observation, including its raw mode, so the selected-set probe can attribute `0x6fc` without guessing a receiver. |
| Non-goals | No DMA mode acceptance, Video/Palette implementation, new public API, new failure type, generic trace system, Shared change, ROM inspection, or playable-game claim. |
| Reference Baseline | S22's x64/x86 probe reaches a terminal CPU fault at `0x6fc`; `cop.c` already identifies that exact pair as the DMA trigger and rejects unsupported raw modes. The existing failure summary only records failures after an accepted pending operation. |
| Candidate Proposal | Reuse the existing private COP failure observation: before returning the existing invalid-state result for an unsupported DMA mode, fill its existing operation/value/physical/status fields once. Remove Board's redundant snapshot so its existing getter reads the COP owner directly. Existing reset clears it; the probe already prints the existing status fields. |
| Files And ABI Surface | MyRaidenII `core/cop.c`, `core/board.c`, existing Board smoke, selected-set probe, CURRENT and one evidence record. No Shared component, public interface, product, ROM, asset or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. Attribution is not a DMA implementation or a hardware-accuracy claim. |
| Verification | Focused x64/x86 Board test; x64/x86 selected-set probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | Unsupported mode leaves no pending operation, yields existing invalid-state behavior, records only existing bounded fields, clears on reset and produces identical x64/x86 probe attribution. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient startup staging only, with no retained payload or raw trace. |
| Reporting Requirements | Record the raw mode, source boundary, unchanged refusal behavior, next ownership decision and remaining non-goals. |
| Stop Conditions | The selected trigger is not the documented DMA trigger, the diagnostic requires a new public/shared contract, host widths diverge, protected-data exposure, or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer because bounded attribution fails. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Check every existing early DMA-trigger refusal, accepted DMA failure, pending-state guard and reset path so attribution does not overwrite an earlier failure or change acceptance. |

S23 is closed. COP is the sole owner of its bounded failure observation, and
Board's existing getter now reads that owner directly. Both selected-set probes
report the same rejected DMA mode `0x0015` at `0x6fc`, while all accepted modes
and the unimplemented Video-DMA modes retain their pre-existing behavior. The
complete x64/x86 unit qualification passes 642/642 per width. No Shared
component, public API, ROM/media payload, product artifact or playable-game
claim changed.

## Archived Packet — M1 T4 S24

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S24 follows S23 P3 `282ba4a29`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's standing approval permits bounded diagnostic work under the MyRaidenII source policy. No Shared component, external code, protected payload or mode implementation is admitted. |
| Objective | Capture the already-selected DMA context's source, size and destination when the existing trigger rejection occurs, so the selected-set probe can establish a finite descriptor without violating the write-only context contract. |
| Non-goals | No mode acceptance, DMA transfer, Video/Palette implementation, register readback, generic trace, new function/callback, Shared API, ROM inspection, artifact or playable-game claim. |
| Reference Baseline | S23 identifies raw mode `0x0015` at `0x6fc`; its context registers `0x478--0x47d` are intentionally write-only and cannot lawfully be read back through the Board bus. |
| Candidate Proposal | Extend the existing bounded COP failure observation with the three reset-zero `lib_u16` values from the already-selected private DMA context. Populate them only with the first rejected DMA trigger alongside its existing fields; reset clears all fields. The existing Board getter and selected-set probe consume that observation without adding a second diagnostic route. |
| Files And ABI Surface | MyRaidenII `core/cop.h`, `core/cop.c`, existing Board smoke, existing selected-set probe, CURRENT and one evidence record. The existing diagnostic record gains three fields; no Shared component, new function, callback, platform code, ROM, asset or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. This is a bounded runtime observation, not a source of hardware timing or palette semantics. |
| Verification | Focused x64/x86 Board smoke; x64/x86 selected-set probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | Rejected mode preserves existing invalid-state behavior and no pending operation; observation contains the exact selected descriptor on both widths; reset clears it; the write-only bus reads remain refused. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient staging only, with no retained payload, raw trace or screenshot. |
| Reporting Requirements | Record descriptor values, source boundary, reset/failure behavior, dual-width probe result and remaining mode-15/Video non-goals. |
| Stop Conditions | Capturing the context requires exposing a write-only bus read, a new generic trace/API, host widths diverge, protected data exposure, or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer if bounded observation cannot be made. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Check each existing DMA-trigger refusal, reset, accepted DMA advance failure and Board diagnostic getter so one first-failure owner remains. |

S24 is closed. The existing COP-owned failure record now supplies the selected
DMA context at an immediate rejection without creating bus readback or a second
diagnostic path. Both owner-set probes agree on mode `0x0015`, source `0x07c0`,
size `0x00ff` and destination `0x0000`; those values do not establish palette
semantics or authorize DMA acceptance. The complete x64/x86 unit qualification
passes 642/642 per width. No Shared component, product artifact, ROM/media
payload or playable-game claim changed.

## Archived Packet — M1 T4 S25

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S25 follows S24 P2 `6e322a604`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner permits an L2 model informed by other emulators where L3 material is unavailable. The source policy still forbids importing code, tables, algorithms or protected media. |
| Objective | Admit only the selected mode-`0x0015` fixed palette DMA receiver, using the S24 descriptor as its exact eligibility gate. |
| Non-goals | No RGB conversion, renderer/frame, tile/sprite DMA, brightness mode, generic DMA framework, new Shared API, ROM inspection, artifact or playable-game claim. |
| Reference Baseline | S24 observes mode `0x0015`, source `0x07c0`, size `0x00ff`, destination `0`; permitted L2 research identifies the corresponding Raiden II palette aperture as 2048 16-bit entries at `0x1f000--0x1ffff`. |
| Candidate Proposal | Board constructs the existing private Video object before COP. COP accepts exactly that descriptor at its existing safe point, reads 2048 words through the existing checked Core-memory owner, then atomically passes those raw words to Video. Video retains reset-zero palette words only. Any descriptor or source-read failure retains the old palette. |
| Files And ABI Surface | MyRaidenII `core/cop.h`, `core/cop.c`, `core/video.h`, `core/video.c`, `core/board.c`, existing Board smoke, selected-set probe, CURRENT and one evidence record. No Shared component or external-code import. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. The palette receiver is L2 and does not claim original board timing or colour interpretation. |
| Verification | Focused x64/x86 Board smoke; x64/x86 selected-set probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | The exact descriptor accepts and publishes all 2048 words atomically; altered source/size/destination refuses without publication; source failure preserves the prior palette; reset clears it; both selected-set probes advance past the former rejection. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient startup staging only, with no retained payload, raw trace or screenshot. |
| Reporting Requirements | Record the precise L2 eligibility contract, the source-policy boundary, failure/reset semantics, next probe stop and dual-width proof. |
| Stop Conditions | The implementation requires a generic DMA/Video API, source readback, a Shared change, protected-data exposure, host-width divergence or an unbounded receiver. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer if the finite receiver cannot be made at the stated owners. |
| Similar-Issue Sweep | Check existing DMA source failure, pending clearing, reset, supported modes and every mode-`0x0015` descriptor field so no alternate path accepts the palette receiver. |

S25 is closed.  The precise selected descriptor now reaches a private,
reset-zero 2048-word Video palette through the existing COP safe point and
checked Core memory path.  It has no RGB decoder, renderer, public readback or
general DMA rule.  Altered descriptor fields and partial Video input leave the
previous palette intact.  The owner-set probes agree on the next separate
mode-`0x0014` rejection; it is not admitted by this receiver.  Complete
repository unit suites pass 642/642 on each width.  No Shared component,
product artifact, ROM/media payload or playable-game claim changed.

## Archived Packet — M1 T4 S26

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S26 follows S25 P2 `f6269721e`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner's standing approval permits bounded diagnostics and L2 work under the MyRaidenII source policy. No mode implementation, Shared change or protected-data capture is admitted. |
| Objective | Capture the selected rejected mode-`0x0014` DMA context's existing relative-address word alongside the S24 descriptor fields. |
| Non-goals | No tilemap transfer, destination interpretation, renderer, generic trace, new function/callback, Shared API, ROM inspection, artifact or playable-game claim. |
| Reference Baseline | S25 advances to mode `0x0014` with source `0x033f`, size `0x027b` and destination `0xfffe`; existing register `0x476` is part of the selected DMA configuration but has not been retained in the failure observation. |
| Candidate Proposal | Add one reset-zero `lib_u16` field to the existing COP-owned first-failure record. Populate it only at the existing immediate rejected-DMA trigger from the already-selected `0x476` configuration word. Existing Board getter and startup probe consume it. |
| Files And ABI Surface | MyRaidenII `core/cop.h`, `core/cop.c`, existing Board smoke, existing startup probe, CURRENT and one evidence record. The existing internal diagnostic record gains one field; no new function, callback, Shared component, ROM or asset change. |
| Verification | Focused x64/x86 Board smoke; x64/x86 selected-set probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | Rejected mode remains rejected/no-pending; the captured relative word agrees across widths and reset clears it; the existing mode-`0x0015` palette route remains unchanged. |
| Stop Conditions | Capturing it needs bus readback, a generic trace/API, a Shared change, protected-data exposure or host-width divergence. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer if a bounded observation cannot be made. |
| Similar-Issue Sweep | Check each immediate unsupported-DMA rejection, accepted-DMA failure and reset path so the first-failure record remains single-owner and no rejected request gains a pending operation. |

S26 is closed.  The existing COP-owned record now captures the reset-zero
relative-address word at rejected DMA admission without adding readback or a
second diagnostic route.  The selected descriptor has `relative=0` on both
host widths and remains rejected with no pending operation.  No mode behavior,
Shared component, product artifact, ROM/media payload or playable-game claim
changed.

## Archived Packet — M1 T4 S27

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S27 follows S26 P2 `5fbf826b9`; one session performs coordinator and executor roles. |
| Admission And Approval | The owner permits an L2 model based on bounded selected-set observation and permitted external-emulator research. The source policy still forbids importing code, tables, algorithms or protected media. |
| Objective | Admit only the selected mode-`0x0014` fixed private tilemap DMA receiver. |
| Non-goals | No tile format/decode, scroll/bank behavior, renderer/frame, destination generalization, generic DMA framework, new Shared API, ROM inspection, artifact or playable-game claim. |
| Reference Baseline | S26 fixes the descriptor at `source=0x033f`, `size=0x027b`, `destination=0xfffe`, `relative=0`; permitted L2 research identifies a private 0x2800-byte tilemap transfer for mode `0x0014`. |
| Candidate Proposal | COP accepts exactly that descriptor at its existing safe point, reads 0x1400 words at `0x0cfc0` through the existing checked Core-memory owner, then atomically passes them to Video. Video retains reset-zero raw tilemap words only. |
| Files And ABI Surface | MyRaidenII `core/cop.c`, `core/video.h`, `core/video.c`, existing Board smoke, startup probe, CURRENT and one evidence record. No Shared component, new generic interface, ROM or asset change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. This is L2 and does not claim original tile/pixel semantics or timing. |
| Verification | Focused x64/x86 Board smoke; x64/x86 selected-set probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | The exact descriptor atomically publishes 0x1400 words; altered fields and partial Video input retain prior data; reset clears it; both probes advance past the prior mode-`0x0014` refusal. |
| Stop Conditions | The implementation needs a generic DMA/Video API, source readback, Shared change, protected-data exposure, host-width divergence or an unbounded receiver. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer if the finite receiver cannot be made at the stated owners. |
| Similar-Issue Sweep | Check the existing palette path, mode selection, source failure, reset and pending clearing so neither exact receiver becomes a generic DMA fallback. |

S27 is closed. Its exact raw receiver retains one trigger-time relative value
so a later register write cannot alter an accepted pending transfer, and uses
the existing checked memory route for all source words before one Video commit.
Both widths advance through mode `0x0014` to a new independent Board-control
write at `0x6ca`; complete repository unit qualification passes 642/642 on
each width, documentation governance passes, and transient probe staging was
removed. No decode, frame or generic DMA behavior was admitted.

## Archived Packet — M1 T4 S22

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S22 follows S21 P2 `e007e826d`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's standing approval permits bounded L2 behavior from external address-map evidence where physical L3 material is unavailable; source policy forbids importing code, tables, algorithms, or protected media. |
| Objective | Establish complete Board ownership for the adjacent sprite-protection register group: reset-zero read/write word latches at `0x6c0--0x6c1` and `0x6c2--0x6c3`, plus a reset-zero write-only word latch at `0x6c6--0x6c7`. |
| Non-goals | No protection algorithm, sprite decryption, destination interpretation, frame effect, generic register framework, public API, Shared change, reference implementation translation, ROM inspection, or playable-game claim. |
| Reference Baseline | S21's x64/x86 probes stop on a byte write at `0x6c0`. The selected Raiden II inherited map gives named read/write ownership to `0x6c0--0x6c3`, write-only ownership to `0x6c6--0x6c7`, and independently assigns the intervening `0x6c4--0x6c5` no-op to S21. |
| Candidate Proposal | Add three exact Board routes and three `lib_u16` reset-zero latches. Byte and contained word lanes use explicit little-endian handling. Readable latches expose stored bytes; the destination latch rejects read/inspect. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, selected-set probe, CURRENT and one evidence record. No public interface, Shared component, product, ROM, asset, or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. Address ownership and local latching are L2 behavior, not a hardware-accuracy claim. |
| Verification | Focused x64/x86 Board test; x64/x86 selected-set startup probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | Read/write latch lane round-trips and reset are verified; destination writes and reads fail as mapped; S21 no-op remains independent; a wider access keeps Core's established byte-route splitting; both probes report the same next terminal. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient startup staging only, with no retained payload or raw trace. |
| Reporting Requirements | Record the endpoint group, L2 limits, lane/reset behavior, next probe stop, dual-width result and remaining non-goals. |
| Stop Conditions | Required protection behavior beyond latching, conflicting endpoint evidence, Shared/public API change, divergent host widths, protected-data exposure, or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer because bounded assumptions fail. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Test every group endpoint, byte/word lanes, readable versus write-only distinction, reset, adjacent S21 no-op, wider accesses through Core's byte-route split and duplicate owner paths. |

## Retained Packet — M1 T4 S21

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S21 follows S20 P4 `91c97c436`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's standing approval permits bounded L2 behavior from external address-map evidence where L3 material is unavailable; source policy forbids importing code, tables, algorithms, or protected media. |
| Objective | Model the selected-set-observed `0x6c4--0x6c5` sprite-protection constant write span as a stateless Board-owned no-op. |
| Non-goals | No readback, constant interpretation, sprite-protection implementation, generic register framework, public API, Shared change, reference implementation translation, ROM inspection, or playable-game claim. |
| Reference Baseline | S20's x64/x86 probes stop on a one-byte write at `0x6c4`. The selected Raiden II inherited map marks `0x6c4--0x6c5` write-only and states that a constant is written alongside the separate `0x6c0` receiver. |
| Candidate Proposal | Add the exact two-byte span to the existing Board no-op owner. It accepts contained writes only, retains no state and leaves reads/inspection on the existing refusal path. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, selected-set probe, CURRENT and one evidence record. No public interface, Shared component, product, ROM, asset, or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. Address ownership is L2 behavior, not a hardware-accuracy claim. |
| Verification | Focused x64/x86 Board test; x64/x86 selected-set startup probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | Contained byte and word writes are accepted, reads/inspection remain refused, a crossing write is rejected, and both probes report the same next terminal. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient startup staging only, with no retained payload or raw trace. |
| Reporting Requirements | Record L2 source boundary, stateless behavior, next probe stop, dual-width result and remaining non-goals. |
| Stop Conditions | Required protection behavior, conflicting endpoint evidence, Shared/public API change, divergent host widths, protected-data exposure, or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer because bounded assumptions fail. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Check only the exact pair, byte/word containment, read/inspect refusal, cross-pair behavior and duplicate owner paths. |

S21 is closed.  The stateless constant sink preserves the explicit boundary
between it and the `0x6c0--0x6c3` sprite-protection read/write group.  Both
probes now stop at the same `0x6c0` write; that stateful group remains a
separate ownership obligation.  No Shared component, public API, ROM/media
payload, desktop/RDP validation, or playable-game claim changed.

## Retained Packet — M1 T4 S20

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S20 follows S19 P2 `ee5a5c514`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's standing approval permits bounded L2 behavior from external address-map evidence where L3 material is unavailable; source policy forbids importing code, tables, algorithms, or protected media. |
| Objective | Model the selected-set-observed two-byte tile-bank-01 write endpoint at `0x6cc--0x6cd` as reset-zero Board state. |
| Non-goals | No readback, renderer, layer selection, palette, generic register framework, public API, Shared change, reference implementation translation, ROM inspection, or playable-game claim. |
| Reference Baseline | S19's x64/x86 probes first stop on a one-byte write at `0x6cc`; the temporary bounded receiver advances both to a one-byte `0x6cd` write. The selected Raiden II reference map assigns the write-only tile-bank-01 endpoint over `0x6cc--0x6cd`; S28 already records this range as a distinct established owner. |
| Candidate Proposal | Add one Board-owned two-byte replacement route, one `lib_u16` reset-zero latch and no read route. The latch retains both admitted byte lanes for a later evidenced Video consumer but has no current frame effect. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, selected-set probe, CURRENT and one evidence record. No public interface, Shared component, product, ROM, asset, or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. Address ownership and retention are L2 behavior, not a hardware-accuracy claim. |
| Verification | Focused x64/x86 Board test; x64/x86 selected-set startup probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | Byte writes at both lanes and a complete word write succeed, reads/inspection remain refused, nearby `0x6ca` and `0x6ce` retain their existing refusal, and both probes report the same next terminal. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient startup staging only, with no retained payload or raw trace. |
| Reporting Requirements | Record L2 source boundary, reset/write-only behavior, next probe stop, dual-width result and remaining non-goals. |
| Stop Conditions | Need for tile/render semantics, conflicting endpoint evidence, Shared/public API change, divergent host widths, protected-data exposure, or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer because bounded assumptions fail. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Test the exact byte ownership, read/inspect refusal, adjacent fallback ownership and reset lifecycle; verify no second tile-bank-01 or generic register path exists. |

S20 P2's combined-latch conclusion was reopened by the map recheck.  S20 P3
narrows `0x6cc` to its actual tile-bank latch and retains `0x6cd` as the
separate mapped no-op; the repeated complete dual-width qualification passes.
S20 is closed.  Neither endpoint has readback or a frame effect.  The next
stop remains the unowned `0x6c4` write.  No Shared component, public API,
ROM/media payload, desktop/RDP validation, or playable-game claim changed.

## Retained Packet — M1 T4 S19

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S19 follows coordinator-accepted S18 P1 `cdd761ac0`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's standing approval permits bounded L2 behavior from external emulator evidence where physical L3 material is unavailable; source policy forbids importing code, tables, algorithms, or protected media. |
| Objective | Model the selected-set-observed Board tile-bank-2 endpoint at `0x470--0x471` as one reset-zero, byte-addressable 16-bit local register. |
| Non-goals | No tile renderer, layer selection, palette, CRTC change, generic register framework, public API, Shared change, reference implementation translation, ROM inspection, or playable-game claim. |
| Reference Baseline | S18 probes reach a one-byte Board read at `0x470` on both widths. The selected Raiden II reference map declares a read/write `0x470--0x471` tile-bank endpoint; earlier internal B07 inventory assigns tile-bank behavior to Board/Video, not COP. |
| Candidate Proposal | Add one Board-owned two-byte replacement route and one `lib_u16` reset-zero field. Reads, inspection and byte/word writes use explicit little-endian lane handling; it retains values locally only for this endpoint. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, selected-set probe, CURRENT and one evidence record. No public interface, Shared component, product, ROM, asset, or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. L2 address/behavior evidence is not a hardware-accuracy claim. |
| Verification | Focused x64/x86 Board test; x64/x86 selected-set startup probe; complete repository dual-width unit suites; documentation governance and `git diff --check`. |
| Expected Markers | Initial read returns zero; byte lanes and complete word round-trip; reset clears value; neighbouring access remains refused; both probes pass `0x470` and report the same next terminal. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; transient startup staging only, with no retained payload or raw trace. |
| Reporting Requirements | Record L2 source boundary, exact lane/reset behavior, next probe stop, dual-width result and remaining non-goals. |
| Stop Conditions | Need for tile/render semantics, conflicting endpoint evidence, Shared/public API change, divergent host widths, protected-data exposure, or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer because bounded assumptions fail. |
| Original Owner Request | Continue implementing MyRaidenII under the repository governance and permitted L2 source boundary. |
| Similar-Issue Sweep | Test full/byte lanes, initial/reset state, read/inspect, neighbours and control-failure ownership; verify no duplicate tile-bank or generic register path exists. |

S19 is closed.  The local L2 register accepts only `0x470--0x471`, preserves
its two byte lanes, and resets to zero without claiming a tile-rendering
effect.  Both selected-set probes advance to the identical next unowned Board
write at `0x6cc`; that endpoint remains a separate ownership obligation.
No Shared component, public API, ROM/media payload, desktop/RDP validation, or
playable-game claim changed.

## Retained Packet — M1 T4 S18

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S18 follows coordinator-accepted S17 P1 `a815a6a0a`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner authorizes behavioral L2 models from external emulator behavior when L3 is unavailable and explicitly asks to avoid inefficient one-address-at-a-time work. The source-policy boundary remains: no implementation, table, algorithm or ROM bytes are imported. |
| Objective | Replace S15--S17's incremental adjacent pairs with one stateless, write-only Board aperture at the complete currently unowned portion of the externally documented OBJ range: `0x650--0x69f`. |
| Reference Baseline | `42b5e6a54`; both widths reach the next byte write at `0x65e`. MAME's address map identifies `0x640--0x6bf` as an OBJ interface but leaves it commented; this repository already has CRTC ownership through `0x64f` and protection-upload ownership from `0x6a0` through `0x6bf`. Thus `0x650--0x69f` is the exact remaining contiguous aperture. |
| Candidate Proposal | One existing Board route covers `0x650--0x69f`; contained writes are accepted as stateless L2 ownership except mixed-width accesses that straddle an existing selected-control receiver. Reads and inspection remain refused, source bytes are not retained, and no object/decryption/rendering semantics are added. Existing CRTC, protection and selected-control receivers retain their ranges and Core's existing byte-splitting behavior. |
| Non-goals | No generic RAM, object register meanings, readback, renderer, decryption, palette behavior, physical claim, Shared change, external source translation, protected-ROM inspection, raw trace retention, desktop qualification or playable-game claim. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board/CRTC/protection tests, selected-set integration probe, CURRENT and one evidence record. No public interface, Shared component, product, ROM, asset or external-code change. |
| Verification | Focused x64/x86 Board route test; x64/x86 selected-set startup probe; complete repository dual-width unit suites after production change; documentation-governance and `git diff --check`. |
| Expected Markers | Writes at both aperture bounds and representative former gaps are accepted; reads/inspection remain refused; CRTC/protection boundary tests continue to own their ranges; both probes pass the previous `0x65e` stop and report one identical next stop. |
| Stop Conditions | Required object behavior beyond write acceptance, evidence contradicting aperture ownership, Shared change, divergent host widths, protected-data exposure or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer because bounded assumptions fail. |
| Similar-Issue Sweep | Removed stale “unmodelled” expectations in the aperture, retained CRTC/protection tests as their own owners, tested lower/upper bounds/read/inspect/reset, and proved no object data persists. |

S18 is closed.  The source-bounded aperture advances both selected-set probes
past the prior `0x65e` stop to the same next unmodeled Board write at `0x470`.
That address remains a separate T4 ownership/evidence obligation.  No
playable-game, desktop/RDP, renderer, sound, or physical-hardware claim is
implied.

## Retained Packet — M1 T4 S17

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S17 follows coordinator-accepted S16 P1 `84f3023fb`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner authorizes a bounded behavioral L2 model from external emulator behavior when L3 material is unavailable. The exact two-byte span is inferred only from existing Core byte/word routing and the first post-S16 selected-set byte write; no external code, table or algorithm is imported. |
| Objective | Establish the smallest write-only receiver for the selected set's adjacent word span at `0x65c--0x65d`, separate from Video CRTC and prior object pairs. |
| Non-goals | No object register semantics, readback, generic RAM, rendering, decryption, palette behavior, physical-hardware claim, Shared change, source translation, protected-ROM inspection, raw trace retention, desktop qualification or playable-game claim. |
| Reference Baseline | `84f3023fb`; both widths accept the two prior word pairs and then report first unowned access as a one-byte write at `0x65c`. FBNeo's CRTC path ends at `0x64f`; MAME's commented OBJ aperture surrounds the area without defining contents or readback. |
| Candidate Proposal | Extend the existing Board-owned object write route over exactly the new adjacent pair and permit that pair only through the existing stateless callback. The route continues to prevent unsupported within-window accesses from falling through to ordinary RAM. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, selected-set integration probe, CURRENT and one evidence record. No public interface, Shared component, product, ROM, asset or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. Address ownership is L2 behavioral context only. |
| Verification | Focused x64/x86 Board route test; x64/x86 selected-set startup probe with transient staging/cleanup; complete repository dual-width unit suites after production change; documentation-governance and `git diff --check`. |
| Expected Markers | Each exact byte lane and word pair are accepted; reads, inspection, cross-pair writes and immediate neighbours remain refused; both probes advance past `0x65d` to the same independent next stop. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; probe stages only transient program lanes and retains no payload, screenshot or raw trace. |
| Reporting Requirements | State L2 limitation; report exact accepted/rejected boundaries, dual-width result, next stop and no playable-game claim. |
| Stop Conditions | Need for access outside the observed span, readback, algorithmic behavior, Shared change, contradictory runtime evidence, divergent host widths, protected-data exposure or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer because bounded assumptions fail. |
| Similar-Issue Sweep | Check `0x65c--0x65d`, immediate neighbours, read/inspect, widths, reset and no overlap with CRTC or prior object pairs; no fallback widening or duplicate Video state. |

S17 is closed. The bounded L2 receiver owns only the three proven pairs and
the selected-set probe's next independent unowned access is a one-byte write
at `0x65e`. M1 T4 remains open; further ownership needs a separately admitted
packet or a new bounded diagnostic strategy.

## Retained Packet — M1 T4 S16

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S16 follows coordinator-accepted S15 P1 `0392b97e2`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner authorizes a bounded behavioral L2 model from external emulator behavior when L3 material is unavailable. The exact two-byte span is inferred only from the existing Core byte-split word route and the first post-S15 selected-set byte write; no external code, table or algorithm is imported. |
| Objective | Establish the smallest write-only receiver for the selected set's next adjacent word span at `0x65a--0x65b`, separate from Video CRTC and S15 ownership. |
| Non-goals | No object register semantics, readback, generic RAM, rendering, decryption, palette behavior, physical-hardware claim, Shared change, source translation, protected-ROM inspection, raw trace retention, desktop qualification or playable-game claim. |
| Reference Baseline | `0392b97e2`; both widths accept `0x658--0x659` and then report the first unowned access as a one-byte write at `0x65a`. FBNeo's CRTC path ends at `0x64f`; MAME's commented OBJ aperture surrounds this region, without defining contents or readback. |
| Candidate Proposal | One stateless Board-owned two-byte write-only L2 sink at exact `0x65a--0x65b`. One Board route owns the four-byte evidence window so an unsupported cross-pair write cannot fall back to ordinary RAM; its write callback accepts only contained byte lanes and the complete word for either exact pair. Reads, inspection, cross-pair writes and neighbours remain refused; no getter or frame effect exists. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, selected-set integration probe, CURRENT and one evidence record. No public interface, Shared component, product, ROM, asset or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. Address ownership is L2 behavioral context only. |
| Verification | Focused x64/x86 Board route test; x64/x86 selected-set startup probe with transient staging/cleanup; complete repository dual-width unit suites after production change; documentation-governance and `git diff --check`. |
| Expected Markers | Exact byte lanes and complete word are accepted; read/inspect, cross-pair writes and immediate neighbours remain refused; both probes advance past `0x65b` to the same independent next stop. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; the probe stages only transient program lanes and retains no payload, screenshot or raw trace. |
| Reporting Requirements | State L2 limitation; report exact accepted/rejected boundaries, dual-width result, next stop and no playable-game claim. |
| Stop Conditions | Need for access outside the observed span, readback, algorithmic behavior, Shared change, contradictory runtime evidence, divergent host widths, protected-data exposure or cleanup failure. |
| Exit Criteria | Focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or refusal/transfer because bounded assumptions fail. |
| Similar-Issue Sweep | Check `0x65a--0x65b`, immediate neighbours, read/inspect, widths, reset and no overlap with CRTC or S15; no fallback widening or duplicate Video state. |

S16 is closed. The bounded L2 receiver owns only the proven adjacent pair and
the selected-set probe's next independent unowned access is a one-byte write
at `0x65c`. M1 T4 remains open; any receiver for that new stop requires a
separately admitted packet.

## Retained Packet — M1 T4 S15

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S15 follows coordinator-accepted S14 P1 `f8fc5f867`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner authorizes an external-emulator behavioral L2 model when physical L3 material is unavailable. This model uses only independently stated address ownership and the selected-set's bounded runtime access; no implementation/source/table import is permitted. |
| Objective | Establish the smallest write-only receiver for the exact selected-set word write at `0x658--0x659`, separate from Video CRTC ownership. |
| Non-goals | No full object/sprite interface, readback, generic RAM, rendering/decryption/palette behavior, physical-hardware claim, Shared change, source translation, protected-ROM inspection, raw trace retention, desktop qualification or playable-game claim. |
| Reference Baseline | `f8fc5f867`; both widths report first fallback write `0x658`, one byte. FBNeo routes only `0x600--0x64f` writes to its CRTC helper; MAME documents a commented OBJ aperture `0x640--0x6bf`. Neither source establishes object contents or readback. |
| Candidate Proposal | One stateless Board-owned two-byte, write-only L2 object sink at exact `0x658--0x659`. It accepts either contained byte lane or the contained word through the existing Core route, refuses reads/inspection/mixed widths/neighbours, exposes no getter and has no frame effect. |
| Files And ABI Surface | MyRaidenII `core/board.c`, existing Board smoke, selected-set integration probe, CURRENT and one evidence record. No public interface, Shared component, product, ROM, asset or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. The address ownership is L2 behavioral context only. |
| Verification | Focused x64/x86 Board test through the real Core route; x64/x86 selected-set startup probe with transient staging/cleanup; complete repository dual-width unit suites after production change; documentation-governance and `git diff --check`. |
| Expected Markers | The exact byte lanes and contained word are accepted; read/inspect, mixed accesses and immediate neighbours remain refused; both probes advance past `0x659` to the same independent next stop. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; the probe stages only transient program lanes and retains no payload, screenshot or raw trace. |
| Reporting Requirements | Record runtime write fact and external ownership separately; state the L2 limitation; report exact accepted/rejected boundaries, dual-width results, next stop and no playable-game claim. |
| Stop Conditions | Need for access beyond the observed two-byte word span, readback, algorithmic behavior, Shared change, contradictory runtime evidence, divergent host-width result, protected-data exposure or cleanup failure. |
| Exit Criteria | The exact receiver has focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or it is refused/transferred because the bounded assumptions fail. |
| Original Owner Request | Do not require physical-level material; use other emulator observable behavior as clearly labeled L2 where L3 is unavailable. |
| Similar-Issue Sweep | Check both `0x658--0x659` lanes, immediate neighbours, read/inspect, widths, reset and no overlap with CRTC; ensure no fallback widening or duplicate Video state. |

S15 is closed. The bounded L2 receiver accepts only the observed word span and
the selected-set probe's next independent unowned access is a one-byte write
at `0x65a`. M1 T4 remains open; that next stop requires a separately admitted
packet rather than widening this receiver.

## Retained Packet — M1 T4 S14

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S14 follows coordinator-accepted S13 P2 `24546816b`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner permits a bounded L2 model from external behavior when physical L3 material is unavailable, but requires it to be labeled L2 and not derived from external source implementation. This S admitted only neutral runtime attribution, not a receiver model. |
| Objective | Determine whether the selected set's exact next stop at `0x658` reaches the Board fallback as a read or write and with what byte width, without accepting or altering that access. |
| Non-goals | No receiver, physical control-hardware claim, fallback widening, generic RAM, new executor, Shared change, source translation, protected-ROM inspection, PC/register/payload capture, raw trace retention, desktop qualification or playable-game claim. |
| Candidate Proposal | Board keeps one reset-cleared first-failure observation containing only valid, physical address, byte width and Core access direction. Existing fallback callbacks record it once then return their unchanged `LIB_STATUS_INVALID_STATE`; they do not inspect source/destination data. |
| Verification | Focused x64/x86 Board test through the real Core memory route; x64/x86 selected-set startup probe with transient staging/cleanup; complete repository dual-width unit suites after production change; documentation-governance and `git diff --check`. |
| Exit Criteria | The bounded observation has focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or the access does not reach a lawful Board fallback and is transferred. |

## Retained Packet — M1 T4 S13

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S13 follows accepted S12 P1 `9042cdd35`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's 2026-10-19 authorization permits an external-emulator behavioral L2 model when physical L3 material is absent. The owner additionally directs use of other emulator behavior as clearly labeled L2 when L3 is unavailable. It permits behavior only; no source, table, ROM, trace or algorithm import. |
| Objective | Establish the smallest Video-owned receiver for the selected set's exact next stop at `0x640`, preserving the existing CRTC state owner without treating the Video area as generic Board RAM. |
| Non-goals | No physical CRTC timing claim, rendering/decryption/palette implementation, generic control RAM, unproven extension readback, new executor, Shared/API change, source translation, protected-ROM inspection, trace retention, desktop qualification or playable-game claim. |
| Reference Baseline | `9042cdd35`; both selected-set probes advance through the S12 CRTC read/write aperture then fault at `0x640`. MAME establishes read/write ownership only through `0x63f`; an independent FBNeo driver routes CRTC writes through `0x64f`. The two sources do not establish extension read behavior. |
| Candidate Proposal | Extend the reset-cleared Video CRTC storage from 64 to 80 bytes. Board retains `0x600--0x63f` read/write behavior and accepts only writes at `0x640--0x64f`; reads/inspection in the extension and all accesses at immediate neighbours remain refused. |
| Files And ABI Surface | MyRaidenII `core/video.[ch]`, `core/board.c`, existing Board smoke, CURRENT and one evidence record. No Shared component, public cross-component ABI, product, ROM, asset or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. The address/ownership fact is L2 behavioral context only. |
| Verification | Focused x64/x86 Board test; x64/x86 selected-set startup probe with transient staging/cleanup; complete repository dual-width unit suites after production change; manifest, documentation-governance and `git diff --check`. |
| Expected Markers | The original aperture preserves read/write/reset behavior; the exact extension preserves byte write order/reset, refuses read/inspect and immediate neighbours, and both widths advance past the prior `0x640` stop to one same next independently owned boundary. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; probe stages only transient program lanes and retains no payload, screenshot or raw trace. |
| Reporting Requirements | Record local stop and external ownership separately; state the L2 limitation; report exact accepted/rejected range, dual-width results, next stop and no playable-game claim. |
| Stop Conditions | Required algorithmic behavior, non-byte width semantics that Core cannot lawfully split, contradictory reference/runtime evidence, Shared change, protected-data exposure, divergent host-width result or cleanup failure. |
| Exit Criteria | The bounded Video receiver has focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or a conflicting contract is refused and transferred. |
| Original Owner Request | Do not require physical-level material; use other emulator observable behavior as clearly labeled L2 where L3 is unavailable. |
| Similar-Issue Sweep | Check all `0x600--0x64f` bytes, surrounding `0x5ff`/`0x650`, original versus extension read ownership, reset, and ensure Board has no duplicate Video state or generic fallback acceptance. |

## Retained Packet — M1 T4 S12

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S12 follows accepted S11 P1 `a9c048fd9`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's 2026-10-19 authorization permits an external-emulator behavioral L2 model when physical L3 material is absent. It permits behavior only; no source, table, ROM, trace or algorithm import. |
| Objective | Establish the smallest Video-owned receiver for the selected set's next exact stop at `0x600`, and prove bounded forward progress without treating the Video area as generic Board RAM. |
| Non-goals | No physical CRTC timing claim, rendering/decryption/palette implementation, generic control RAM, new executor, Shared/API change, source translation, protected-ROM inspection, trace retention, desktop qualification or playable-game claim. |
| Reference Baseline | `a9c048fd9`; both selected-set probes advance through the S11 COP upload aperture and fault at `0x600`. The pinned external reference map assigns `0x600--0x63f` as read/write CRTC ownership. |
| Candidate Proposal | One reset-cleared 64-byte Video CRTC register aperture. It preserves byte reads/writes only within `0x600--0x63f`; Board translates physical addresses to existing Video ownership and retains all neighbouring refusal. |
| Files And ABI Surface | MyRaidenII `core/video.[ch]`, `core/board.c`, existing Board smoke, CURRENT and one evidence record. No Shared component, public cross-component ABI, product, ROM, asset or external-code change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. The address/ownership fact is L2 behavioral context only. |
| Verification | Focused x64/x86 Board test; x64/x86 selected-set startup probe with transient staging/cleanup; complete repository dual-width unit suites after production change; manifest, documentation-governance and `git diff --check`. |
| Expected Markers | The aperture preserves byte order and reset, accepts only `0x600--0x63f`, rejects immediate neighbours, and both widths advance past the prior `0x600` stop to one same next independently owned boundary. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; probe stages only transient program lanes and retains no payload, screenshot or raw trace. |
| Reporting Requirements | Record local stop and external ownership separately; state the L2 limitation; report exact accepted/rejected range, dual-width results, next stop and no playable-game claim. |
| Stop Conditions | Required algorithmic behavior, non-byte width semantics that Core cannot lawfully split, contradictory reference/runtime evidence, Shared change, protected-data exposure, divergent host-width result or cleanup failure. |
| Exit Criteria | The bounded Video receiver has focused/full dual-width proof, evidence and one reviewed MyRaidenII P, or a conflicting contract is refused and transferred. |
| Original Owner Request | Do not require physical-level material; use other emulator observable behavior as clearly labeled L2 where L3 is unavailable. |
| Similar-Issue Sweep | Check all `0x600--0x63f` bytes, surrounding `0x5ff`/`0x640`, reset/readback ownership, and ensure Board has no duplicate Video state or generic fallback acceptance. |

## Retained Packet — M1 T4 S11

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S11 follows accepted S10 P1 `6a79f1102`; one session performs coordinator and executor roles. |
| Objective | Admit the smallest L2 Board receiver for the selected set's COP `0x5205` destination `0x6a0`, based on independently observed emulator address ownership, and prove bounded forward progress without importing external implementation. |
| Non-goals | No emulation of external sprite-protection algorithms, CRTC/Video behavior, generic control RAM, Shared/API change, protected ROM inspection, trace capture, playable-game claim, or physical-hardware-accuracy claim. |
| Candidate | One reset-cleared, write-only, Board-owned `0x6a0--0x6bf` sprite-protection upload aperture. It accepts only contained writes, rejects reads and inspection, and preserves no public readback contract. |
| Source Policy | MAME address ownership is behavioral L2 context only. No source code, tables, ROM content, payload, PC/register data or external algorithm is imported. |
| Verification | Focused x64/x86 Board smoke; x64/x86 selected-set startup probe with transient staged program lanes; complete repository dual-width unit suites after production change; documentation governance and `git diff --check`. |
| Exit Criteria | The aperture's contained-write/read-refusal contract is covered; both widths advance beyond the prior COP stop to the same independent next receiver; reviewed evidence and one MyRaidenII P are committed/pushed. |
| Stop Conditions | The aperture needs readback, algorithmic behavior, an external source translation, a Shared change, ambiguous width semantics, divergent host-width result, protected-data exposure or staging cleanup failure. |

## Retained Packet — M1 T4 S10

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S10 follows accepted S9 P1 `b576fcae5`; one session performs coordinator and executor roles. |
| Objective | Attribute the selected-set COP `INVALID_STATE` to the existing pending operation and first failing Core DMA address without logging protected payload or inventing a receiver. |
| Non-goals | No COP algorithm/mapping acceptance, generic trace recorder, second execution path, Shared/Core API, ROM dump, full instruction trace, Board fallback route, or playable-game claim. |
| Candidate | One reset-cleared, Board-owned copy of the immediate COP failure observation; a read-only MyRaidenII Board getter for the existing bounded integration probe. COP records only operation discriminator, command/mode value, first failed bus address and existing status. |
| Files And ABI Surface | MyRaidenII Core private COP header/source, Board interface/source, existing Board unit and selected-set integration probe only. No Shared ABI change. |
| Source Policy | The observation is neutral runtime metadata under the existing owner-supplied opt-in probe. It must not print or retain ROM bytes, PCs, register dumps or raw trace. |
| Verification | Focused x64/x86 Core Board smoke and selected-set probe; complete dual-width repository unit suites after production change; documentation governance and `git diff --check`. |
| Exit Criteria | The probe emits a bounded, stable fault attribution on both widths, synthetic failure/reset coverage proves no stale diagnostic state, and one reviewed MyRaidenII P is committed/pushed. |
| Stop Conditions | Observation would require protected payload, ambiguous multiple failures, a Shared change, a new execution path, or contradictory dual-width result. |

## Retained Packet — M1 T4 S9

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S9 follows accepted S8 P1 `fa34720df`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's 2026-10-19 authorization permits bounded L2 behavioral models from other emulators when L3 material is unavailable. No external code, tables, ROM content or protected trace may be imported. |
| Objective | Use the exact selected-set stop at `0x690`, current reference-map-gap context and actual forward-progress replay to admit only the smallest stateless Board operation that advances the existing selected program. |
| Non-goals | No blanket `0x690--0x69f` acceptance, Video/Sprite/COP state, generic RAM, Shared/Core API change, source translation, ROM retention, physical-hardware claim or playable-game claim. |
| Reference Baseline | `fa34720df`; after exact routes at `0x692`, `0x696`, `0x69a` and `0x69c`, both widths fault at `0x690`. The current reference map leaves the local `0x690--0x69f` interval unassigned between named receivers. |
| Candidate Proposal | Extend the existing selected-control write-only no-state callback only by the exact smallest route if replay advances and local reads, inspection, mixed widths and neighbours remain rejected; otherwise retain/refine refusal. |
| Files And ABI Surface | `src/myraidenii/core/board.c`, its existing Board smoke, CURRENT and S9 evidence only if accepted. No public API or ABI change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. External behavior is L2 context only. |
| Verification | x64/x86 focused Board test and selected-set probe with existing transient staging/cleanup; complete repository-only dual-width unit suites after production change; documentation governance and `git diff --check`. |
| Expected Markers | Exact two-byte route accepts only byte lanes or contained word writes, rejects reads/inspection/mixed widths/neighbours, and advances both selected-set probes beyond `0x690`; otherwise report retained stop. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; existing probe stages only program lanes transiently and retains no payload, trace or screenshots. |
| Reporting Requirements | Record local stop and reference-map facts separately, L2 limitation, exact accepted/rejected boundaries, dual-width results, next stop and no playable-game claim. |
| Stop Conditions | Contradictory replay, stateful/read access, inaccessible exact width, required new owner/API, protected-data exposure or probe cleanup failure. |
| Exit Criteria | A bounded L2 disposition is complete: accepted Board-only route has focused/full dual-width proof and evidence, or refusal is retained/transferred. One reviewed MyRaidenII P is committed/pushed. |
| Original Owner Request | Do not require the owner to supply physical-level detail when a bounded other-emulator L2 model can make correct progress. |
| Similar-Issue Sweep | Recheck existing selected write-only routes and every immediately adjacent byte for accidental widening, duplicate ownership, readback or generic-RAM fallback. |

## Retained Packet — M1 T4 S8

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S8 follows accepted S7 P1 `f4ebdcf4f`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's 2026-10-19 authorization permits bounded L2 behavioral models from other emulators when L3 material is unavailable. No external code, tables, ROM content or protected trace may be imported. |
| Objective | Use the exact selected-set stop at `0x69a`, current reference-map-gap context and actual forward-progress replay to admit only the smallest stateless Board operation that advances the existing selected program. |
| Non-goals | No blanket `0x690--0x69f` acceptance, Video/Sprite/COP state, generic RAM, Shared/Core API change, source translation, ROM retention, physical-hardware claim or playable-game claim. |
| Reference Baseline | `f4ebdcf4f`; after exact routes at `0x692`, `0x696` and `0x69c`, both widths fault at `0x69a`. The current reference map leaves the local `0x690--0x69f` interval unassigned between named receivers. |
| Candidate Proposal | Extend the existing selected-control write-only no-state callback only by the exact smallest route if replay advances and local reads, inspection, mixed widths and neighbours remain rejected; otherwise retain/refine refusal. |
| Files And ABI Surface | `src/myraidenii/core/board.c`, its existing Board smoke, CURRENT and S8 evidence only if accepted. No public API or ABI change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. External behavior is L2 context only. |
| Verification | x64/x86 focused Board test and selected-set probe with existing transient staging/cleanup; complete repository-only dual-width unit suites after production change; documentation governance and `git diff --check`. |
| Expected Markers | Exact two-byte route accepts only byte lanes or contained word writes, rejects reads/inspection/mixed widths/neighbours, and advances both selected-set probes beyond `0x69a`; otherwise report retained stop. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; existing probe stages only program lanes transiently and retains no payload, trace or screenshots. |
| Reporting Requirements | Record local stop and reference-map facts separately, L2 limitation, exact accepted/rejected boundaries, dual-width results, next stop and no playable-game claim. |
| Stop Conditions | Contradictory replay, stateful/read access, inaccessible exact width, required new owner/API, protected-data exposure or probe cleanup failure. |
| Exit Criteria | A bounded L2 disposition is complete: accepted Board-only route has focused/full dual-width proof and evidence, or refusal is retained/transferred. One reviewed MyRaidenII P is committed/pushed. |
| Original Owner Request | Do not require the owner to supply physical-level detail when a bounded other-emulator L2 model can make correct progress. |
| Similar-Issue Sweep | Recheck existing selected write-only routes and every immediately adjacent byte for accidental widening, duplicate ownership, readback or generic-RAM fallback. |

## Retained Packet — M1 T4 S7

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S7 follows accepted S6 P1 `e317a10b8`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's 2026-10-19 authorization permits bounded L2 behavioral models from other emulators when L3 material is unavailable. No external code, tables, ROM content or protected trace may be imported. |
| Objective | Use the exact selected-set stop at `0x692`, the current reference-map gap and actual forward-progress replay to admit only the smallest stateless Board operation that advances the existing selected program. |
| Non-goals | No blanket `0x690--0x69f` acceptance, Video/Sprite/COP state, generic RAM, Shared/Core API change, source translation, ROM retention, physical-hardware claim or playable-game claim. |
| Reference Baseline | `e317a10b8`; after the exact `0x69c--0x69d` route, both widths fault at `0x692`. The current reference map leaves its local `0x690--0x69f` interval unassigned between named receivers. |
| Candidate Proposal | Extend the existing selected-control write-only no-state callback only by the exact smallest route if the replay advances and local reads, inspection, mixed widths and neighbours remain rejected; otherwise retain/refine the refusal. |
| Files And ABI Surface | `src/myraidenii/core/board.c`, its existing Board smoke, CURRENT and S7 evidence. No public API or ABI change. |
| Applicable Rules | MyRaidenII guide; execution, architecture, coding, documentation and source-policy rules. External behavior is L2 context only. |
| Verification | x64/x86 focused Board test and selected-set probe with existing transient staging/cleanup; complete repository-only dual-width unit suites after a production change; documentation governance and `git diff --check`. |
| Expected Markers | Exact two-byte route accepts only byte lanes or contained word writes, rejects reads/inspection/mixed widths/neighbours, and advances both selected-set probes beyond `0x692`; otherwise report the retained stop. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; existing probe stages only program lanes transiently and retains no payload, trace or screenshots. |
| Reporting Requirements | Record local stop and reference-map facts separately, L2 limitation, exact accepted/rejected boundaries, dual-width results, next stop and no playable-game claim. |
| Stop Conditions | Contradictory replay, stateful/read access, inaccessible exact width, required new owner/API, protected-data exposure or probe cleanup failure. |
| Exit Criteria | A bounded L2 disposition is complete: accepted Board-only route has focused/full dual-width proof and evidence, or refusal is retained/transferred. One reviewed MyRaidenII P is committed/pushed. |
| Original Owner Request | Do not require the owner to supply physical-level detail when a bounded other-emulator L2 model can make correct progress. |
| Similar-Issue Sweep | Recheck existing selected write-only routes and every immediately adjacent byte for accidental widening, duplicate ownership, readback or generic-RAM fallback. |

## Retained Packet — M1 T4 S6

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S6 follows accepted S5 P1 `bc67b7bbc`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner's 2026-10-19 authorization permits a bounded L2 model from other emulators where L3 material is unavailable. It permits behavioral facts only, not source/code/table/ROM import. |
| Objective | Use the exact selected-set fault point at `0x69c`, the current reference-map gap and actual forward-progress replay to admit only the smallest state-free Board operation that makes the existing program advance. |
| Non-goals | No blanket `0x690--0x69f` acceptance, Video/Sprite/COP state, generic RAM, reference implementation translation, Shared/Core API change, ROM retention, or physical-hardware-accuracy claim. |
| Reference Baseline | `bc67b7bbc`; dual-width bounded probe passes `0x696` then faults at `0x69c`. Current MAME RAIDEN II map has a gap between its sprite-buffer trigger at `0x68e--0x68f` and next receiver at `0x6a0`, providing L2 map-disposition context only. |
| Candidate Proposal | Extend the existing selected-control write-only no-state callback by one exact two-byte route only if the selected-set replay advances and all local read/inspection/neighbour/boundary tests retain refusal; otherwise retain refusal and record/transfer the result. |
| Files And ABI Surface | `test/myraidenii/integration/selected_set_startup_probe.c` for bounded diagnostic evidence; if proven, `src/myraidenii/core/board.c`, its existing Board smoke, CURRENT and S6 evidence. No public API or ABI change. |
| Applicable Rules | MyRaidenII guide, execution, architecture, coding, documentation and source-policy rules. The precise reference fact is L2; local program behavior is a bounded external integration observation. |
| Verification | x64/x86 selected-set probe with existing transient staging/cleanup; focused Board x64/x86 test; complete repository-only unit suites per width after production change; documentation governance and `git diff --check`. |
| Expected Markers | Both widths stop at the same named address before the change; a state-free exact route accepts only its two byte lanes and retains reads, inspection, mixed widths and neighbours as errors; the probe advances beyond `0x69c` or the refusal is retained with a justified record. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only; existing probe stages only program lanes transiently and retains no payload, trace or screenshots. |
| Reporting Requirements | Record the selected-set fault fact separately from the reference-map fact, L2 limitation, exact accepted/rejected range, dual-width results, next stop and no playable-game claim. |
| Stop Conditions | Read/stateful access, access width not representable by existing callback contract, reference contradiction, required new owner/API, protected-data exposure, or failed staging cleanup. |
| Exit Criteria | A bounded L2 disposition resolves the operation; any accepted Board-only route has focused and full dual-width proof/evidence, or an incompatible operation is explicitly retained/refused and transferred. One reviewed MyRaidenII P is committed/pushed. |
| Original Owner Request | Do not require physical-level details from the owner; use other emulator observable behavior as an L2 reference when L3 material is absent. |
| Similar-Issue Sweep | Review each existing selected write-only route and the immediate `0x690--0x69f` neighbours for accidental widening, duplicate ownership, readback or generic-RAM fallback. |

## Retained Packet — M1 T4 S5

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M1 T4 S5 follows accepted S4 P1 `2276bbe2c`; one session performs coordinator and executor roles. |
| Admission And Approval | Owner authorized L2 behavioral models from other emulators when L3 material is unavailable on 2026-10-19; no external source import, translation, algorithm/table reuse or protected ROM retention is authorized. |
| Objective | Establish the exact selected-set-observed `0x696--0x697` V30 control write as a Board-local, write-only, no-state L2 hole, then prove that the real program advances past it on both host widths. |
| Non-goals | No Video/Sprite register, RAM, decoder, decryption, palette, renderer, Shared API, Core CPU change, generic control-window acceptance, or claim of original-hardware accuracy. |
| Reference Baseline | `2276bbe2c`; the bounded selected-set probe reaches a terminal fault with code `0x696` only after the completed `0x6ce--0x6cf` sprite-flags route. Current MAME RAIDEN II map is an L2 behavioral reference and does not assign this span a device receiver. |
| Candidate Proposal | Add one two-byte replacement route to the existing selected-control write-only hole owner; retain explicit rejection for all reads, inspection, adjacent bytes and wider mixed accesses. |
| Files And ABI Surface | `src/myraidenii/core/board.c`, its existing Board unit smoke, S5 evidence and CURRENT only. No public API or ABI changes. Expected production +5--10/-0--3; test +12--24/-0--4; refine after actual change review. |
| Applicable Rules | MyRaidenII guide, architecture/coding/source policy, execution and documentation rules; source policy permits L2 behavioral contracts but prohibits external implementation import. |
| Verification | Focused x64/x86 Board smoke; bounded selected-set probe on x64/x86 with transient staged lanes and cleanup; documentation governance, manifest if applicable and `git diff --check`; complete repository units per width before S closure. |
| Expected Markers | Synthetic actual Board writes accept only the exact two bytes and preserve no readback; selected set advances beyond `0x696`; all unrelated control addresses still reject. |
| Asset Needs | Existing owner-supplied `O:\assets\raidenii\raiden2.zip`, read-only and staged transiently by the existing probe; no bytes, screenshots or traces retained. |
| Reporting Requirements | Record exact route, L2 limitation, reference distinction, actual diff, synthetic/selected-set results, cleanup and any next stop without claiming playable output. |
| Stop Conditions | A read, stateful consumer, width other than the bounded word, contradictory reference behavior, required Shared/API change, protected-source exposure or probe cleanup failure. |
| Exit Criteria | Exact Board-only route, tests and evidence are complete; dual-width complete units pass; actual change review and one MyRaidenII P are committed/pushed. |
| Original Owner Request | When no physical-level evidence is available, use other simulators as L2 references rather than blocking progress; do not require the owner to supply more detailed materials. |
| Similar-Issue Sweep | Recheck the complete `0x400--0x7ff` control route table for accidental widening, duplicate device ownership, readback or generic-RAM fallback; classify every hit. |

M1 T3 remains open after accepted S1--S25:

| S | Delivered scope | Receipt |
| --- | --- | --- |
| S1 | B01--B09 board/COP contract and source-grade ledger | `e83f186a8`, `86c634958` |
| S2 | V30 construction, static program lanes, dynamic bank and board RAM/control routes | `dd2611e1b`, `9f941ae69`, `f2c30a1e6` |
| S3 | Main IRQ acknowledgement, active-low inputs and main/sound latches | `4d340ce41`, `d7b2c32b1` |
| S4 | Bounded owner-ROM COP/DMA address observation and receiving ledger | `da6d9d3a5`, `77110cf04` |
| S5 | Local COP configuration/register boundary and explicit unmodelled command failure | `e284fb386`, `5079476c4` |
| S6 | Bounded command/result/DMA receiver ledger and cleanup | `38e778ea8`, `e84ce8020` |
| S7 | COP evidence-grade decision and Video-owner transfer | `4cb7776f1` |
| S8 | Video-owned L2 raster/VBlank receiver, actual IRQ/reset proof and test build wiring | `34e22a100` |
| S9 | Finite initial COP upload/trigger inventory and first strict rejection | `456cde1fb` |
| S10 | Uploaded transfer family and approved Shared callback-fault publication repair; eight receiving releases | `f2ca9ae01`, `990ff6eda`, `af1649f60` |
| S11 | L2 position/velocity updates and common COP memory transport; explicit 2a05 non-eligible disposition | `b977bfa48` |
| S12 | Complete nine-ID geometry contract, result/config gaps and minimal Types review request; no code changes | `87a1ac547` |
| S13 | Complete four-ID L2 collision/result receiver, bus/failure/latch/reset proof and S12 status-prefix correction | `b3098766d` |
| S14 | Complete decimal register family, byte/mode/reset/guest proof, exact old failure-stage preservation and safe pointer offsets | `c28a162d5` |
| S15 | Complete COP-owned register inventory, explicit unmodelled routes and shared stored DMA-mode readback | `fb5e14f7b` |
| S16 | Complete low-control operational refusal, preserved valid/mixed routes and isolated actual-COP failure matrices | `acc9cc10c` |
| S17 | Independent L2 angle-approach memory effect, target/step configuration and true-byte Core DMA transport | `b3a7cc0a6` |
| S18 | Approved optional Types math declaration vocabulary, existing runtime contract and unchanged product linkage | `9b41a82ca` |
| S19 | Complete nine-ID L2 numeric/result chain, common dispatch status, bounded arithmetic and failure-prefix proof | `02a72979a` |
| S20 | Whole residual COP/RNG/DMA contract, existing live timeline capability and cohesive implementation receivers | `d20d65ee0` |
| S21 | Complete nominal L2 RNG aliases, existing timeline observation and actual Board/guest/reset proof | `bede72c2a` |
| S22 | Complete mode-banked DMA/copy/fill/sort receiver, one pending owner, and actual Board proof | `52fc45e98` |
| S23 | Complete Video-DMA/palette/brightness receiving-evidence gate; no invented implementation | `c48f9e02c` |
| S24 | Complete COP 2a05 offset-add receiver and bounded actual-bus proof | `7d37760f7` |
| S25 | Bounded selected-set startup diagnostic and explicit Board/COP-owner transfer | P1 `c75a016d0`; P2 state receipt; P3 owner correction |
| S26 | Selected-set `0x43e` write-only Board hole and bounded next-stop transfer | P1 `42845208d` |
| S27 | Exact `0x6c8--0x6c9` selected write-only span and bounded Sprite/Video transfer | P1 `f792feffa` |
| S28 | Sprite-flags receiver boundary and transfer to queued Video work | P1 `b2a2d00d5`; P2 closure receipt |
| S29 | Complete refusal/evidence boundary for `1905`, `9100` and `9900` | P1 `a5904833b`; P2 closure receipt |

The owner approved advancing Video's prerequisite inside T3 and delegates
routine same-T S planning. B04 now has an actual modeled periodic receiver;
full Video rendering and DMA qualification remain queued work. The next S
receives B07/B08 COP operation contracts/evidence and real-set startup proof.
It may not copy reference code, fabricate results or silently close unresolved
COP obligations. No further approval is needed for ordinary same-T ordering.

S26 admits the selected-set-observed `0x43e--0x43f` write-only hole as a
Board-local L2 route. The previous CPU fault is a correct V30 16-bit
`MOV moffs, AX` write, while the pinned reference map assigns no receiver to
that word. The route stores no state and has no readback; all other unknown
control addresses remain explicitly refused. The same two-width probe now
passes that point and reaches a new `0x6c8` write. That later address is not
absorbed by S26 and remains the next Board/Video map-evidence receiver.

Sequential coordinator actual-change review
accepts S10's Shared P1 f2ca9ae01, NXVM receiving P2 990ff6eda and MyRaidenII
P3 af1649f60. Both full unit suites pass687/687; selected PC receiving
integrations pass14/14 per width. Eight current0564 PC EXEs are rebuilt,
deployed and hash/PE verified; MyNES and protected inputs remain unchanged.
The [S10 review](../etc/evidence/t3-s10-cop-transfer-review.md) archives its
packet, code delta, incomplete first x64 attempt, final proof and cleanup;
[results](../etc/evidence/t3-s10-results.json) retain exact release identities.
Build now contains only the persistent .ccache/.ninja caches.

The complete S10 batch is upload/register admission plus the explicit L2
5205/5a05/f205 transfer family, not a generic programmable COP. Other B07/B08
numeric/geometry/collision/unresolved-trigger/DMA-sort operations and genuine
selected-set startup remain T3 obligations. S9's initialization observation
is not a new S10 ROM run. No complete external suite, desktop/RDP, physical
timing or playable game is claimed. T3 and M1 remain open; ordinary same-T S
planning remains owner-delegated.

Sequential coordinator actual-change review accepts S11 P1 b977bfa48.
0205/0905 now have explicit L2 macro effects and41 new actual guest/failure
cases in the existing executable;2a05 still rejects because its write width
and neighbouring-word effects are not established. Its same-T B07 semantic
reconciliation receiver is mandatory before T3 can close. The original
three-ID batch is not misreported as wholly implemented.

Both final full suites pass687/687 with no failures/skips (x64 106.12s,
x86 126.27s). Ten EXEs and protected inputs remain unchanged; only local
COP source/test and MyRaidenII records changed. Build contains only caches,
with no owned temporary output left. The [S11 record](../etc/evidence/t3-s11-cop-state-update.md)
retains the complete packet, source identities, actual delta, qualification
and explicit unverified boundaries. S11 is closed; its execution qualification remains unchanged by S12.
Other B07/B08 numeric/geometric/collision/DMA/result and real-set startup
obligations remain open. S9's22 uploaded IDs are not the full game's universe.

S12 research/design is accepted after coordinator actual-change review of
P1 87a1ac547. The [complete geometric receiver](../etc/evidence/t3-s12-cop-geometry-contract.md)
archives all nine forms, shared result/configuration dependencies, L2
limitations, independent oracles, exact future file/API estimate and packet.
No production/test/build/manifest or artifact changes occurred. Ten release
identities and protected inputs remain unchanged; document checks pass and
build contains only persistent caches. No new unit or game run is claimed.

The S12 proposal requested explicit owner approval for four optional Lib Types
mathematical names across six Shared files. That specific approval has now
been received and is being executed by S18; general product approval was not
used as a substitute. No workaround, raw CRT consumer access or private FPU
dependency is introduced. The next numerical receiver must consume this complete
numeric/result ledger and its evidence choices, not one first-failing opcode.
T3 and the full playable MyRaidenII goal remain open;
2a05, numeric/unresolved/DMA/result and genuine startup retain their original
required receivers. S12 is a complete contract audit, not implemented geometry.

Sequential coordinator actual-change review accepts S13 P1 b3098766d.
The complete four-ID collision batch now has explicit L2 position/bounds
capture and copied read-only results through the existing Core bus/service
path. The [S13 record](../etc/evidence/t3-s13-cop-collision.md) retains the
original packet, containment revision, actual delta, independent test matrix,
source/test/log hashes and qualification limits. It also corrects the S12
numeric entry-status contract without implementing geometry.

Final complete units pass687/687 per width (x64 146.13s; x86 148.06s);
the earlier503/687 deadline attempt is not counted as passing. Shared, all
other Apps, ten releases and protected inputs remain unchanged. All owned
processes are terminal and build contains only persistent caches. S13 is
closed; T3 and playable MyRaidenII remain open.
The remaining numeric/2a05/unresolved/DMA/result/startup batches keep their
mandatory receiving requirements; the accepted S14 decimal receipt follows.

Sequential coordinator actual-change review accepts S14 P1 c28a162d5.
The full decimal input/mode/result family now has an explicit original L2
implementation, independent literal oracles and actual V30/provider proof.
The [S14 record](../etc/evidence/t3-s14-cop-decimal.md) retains its packet,
failure-stage reconciliation, pointer review, actual delta and exact hashes.

Final frozen-source full units pass687/687 per width (x64 109.49s,
x86 129.18s). Shared, other products, ten release identities and protected
inputs remain unchanged. Owned processes are terminal and no disposable
task root exists; build contains only persistent caches. S14 is closed with
no active S packet at its acceptance. T3 and the complete playable MyRaidenII goal remain open;
numeric/math authorization,2a05, unresolved operations, remaining COP/DMA
decode and selected-set startup retain their required receivers.

Sequential coordinator actual-change review accepts S15 P1 fb5e14f7b.
The [S15 record](../etc/evidence/t3-s15-cop-register-inventory.md) archives the
complete map ownership inventory, packet, failure-stage reconciliation,
source/test/log hashes, actual delta and verification limits. Five missing
COP groups no longer succeed as RAM; unimplemented algorithms still fail
explicitly. The existing DMA mode shares stored GPR readback, with no new
state, public API or execution path.

Both final complete unit suites pass687/687 (x64 119.11s; x86 126.84s).
Shared, other Apps, ten releases and protected inputs remain unchanged.
Owned processes are terminal and build contains only persistent caches.
S15 is closed with no active packet. T3, M1 and playable MyRaidenII remain
open; the full low-control window, numeric/2a05/DMA/unresolved operations
and genuine startup retain their mandatory receivers. The independent
Shared complete-span query discrepancy is recorded in TODO, not repaired.

Sequential coordinator actual-change review accepts S16 P1 acc9cc10c.
The [S16 record](../etc/evidence/t3-s16-board-control-window.md) archives its
packet, one fallback-route design, exact retained13/25/14-row COP matrices,
actual Board CPU transfer/fault proof, frozen identities and qualification.
Every400h--7ffh byte has a device disposition; unknown data accesses no
longer succeed as hidden RAM. Existing valid multiword devices and real
boundary prefixes retain their original Core-owned transfer behavior.

Final strict cached builds and full units pass687/687 per width (x64
122.30s; x86 133.90s). Shared, other Apps, ten releases and protected inputs
remain unchanged. Owned processes are terminal; build contains only caches.
S16 is closed with no active packet. T3/M1 remain open: the Shared wide-query
classification debt, numeric/math authorization,2a05, remaining algorithms
and real-set startup retain their original receiving obligations. No desktop,
RDP, integration-suite or playable-game qualification is inferred.

Sequential coordinator actual-change review accepts S17 P1 b3a7cc0a6.
The [S17 record](../etc/evidence/t3-s17-cop-angle-approach.md) archives the
whole nine-ID dependency disposition, packet, independent L2 circular model,
actual53 command cases, byte/failure-prefix proof and exact run identities.
6200's memory effect and target/step capability now use the existing COP
store, admission and single Core DMA/safe-point path without new state/API.

Strict cached builds pass both widths. Full units pass687/687: x64 117.73s
before one final fixture row, followed by the final whole affected-unit
1/1 pass; x86 final687/687,129.64s includes that row. Evidence does not claim
the earlier x64 full run included it; unchanged686 binaries retain their
full proof. Shared, ten releases and protected inputs remain unchanged.
Owned work is terminal and build contains only persistent caches.
S17 is closed with no active packet; T3/M1 remain open. Common arithmetic
status/results, eight other numeric IDs, the explicit Shared math approval,
2a05/RNG/DMA/unresolved forms and genuine startup retain their full receivers.
There is still no playable MyRaidenII or desktop/RDP qualification.

Sequential coordinator actual-change review accepts S18 Shared P1 9b41a82ca.
The [S18 record](../etc/evidence/t3-s18-types-math.md) retains explicit owner
approval, the six-file scope, archived packet, exact aliases/link ownership,
actual delta and dual-width log identities. The additive optional header
provides no algorithm/state and leaves every existing interface unchanged.

Final full repository units pass687/687 per width, zero failures/skips
(x64 113.60s; x86 126.35s). Strict cached builds and subsequent no-work
incremental builds pass. Ten existing releases,33 tracked asset guards and
six media-role hashes remain unchanged; no existing product includes this
header and no release rebuild is required. Owned runs have terminated and
build contains only persistent caches. S18 is closed with no active packet.
The complete nine-ID numerical/result receiver is now unblocked by the math
vocabulary prerequisite, but remains unimplemented/unqualified as recorded
in S12/S17. T3/M1,2a05/RNG/DMA/unresolved forms and genuine startup remain
open; no desktop/RDP, external integration or playable-game pass is claimed.

S19 executor delivery completes the full nine-ID L2 numeric/result receiver.
The [S19 record](../etc/evidence/t3-s19-cop-numeric.md) retains all dispositions,
actual-bus/failure proof, the x87 truncation correction, frozen identities and
actual production+136/-3, test+333/-2 delta. Final complete units pass687/687
per width (x64 116.99s; x86 130.43s), zero failures/skips. Shared, ten release
identities and protected inputs remain unchanged. Sequential coordinator
actual-change review accepts P1 02a72979a against the complete nine-member
ledger and packet. The common register/dispatch/DMA path, all old literal
matrices and exact frozen source/test identities remain intact. S19 is closed
with no active packet and no owned temporary work left. T3/M1 remain open:
2a05, remaining unidentified/unresolved forms, RNG, sorting/DMA and genuine
selected-set startup retain their mandatory receivers. No rendering, sound,
external integration, desktop/RDP or playable-game qualification is claimed.

S20 executor delivery reconciles the complete residual COP/RNG/DMA batch in
the [residual contract](../etc/evidence/t3-s20-residual-contract.md). Existing
Core timeline observation removes the suspected RNG Shared-interface gap;
mode-banked DMA, Video latches, both2a05 outputs and unknown macro semantics
remain distinct required receivers. No source/test/artifact changes or new
dynamic qualification occurred. Sequential coordinator actual git show
review accepts d20d65ee0's four-file209-line record against the complete
residual ledger. Source/test delta remains zero and S19's exact687/687 dual
qualification is retained, not rerun or relabelled. Ten releases and all
protected guards are unchanged; no temporary work exists. S20 is closed with
no active packet. Ordinary local RNG implementation is unblocked without a
Shared edit; DMA, Video and residual/startup obligations keep T3/M1 open.

S21 executor delivery completes the mapped RNG family using existing Core
timeline observation, with no new state/API or Shared changes. The
[S21 record](../etc/evidence/t3-s21-cop-rng.md) archives the packet, explicit
L2 limit, actual production+18/-1 and test+121/-4 delta, independent raster
oracles and runtime guest MMIO. Final full units pass687/687 per width,
zero failures/skips (x64 387.69s; x86 171.12s). Strict cached and no-work
incremental builds pass. Ten existing releases and all protected guards are
unchanged; no affected existing EXE requires rebuilding. Owned runs are
terminal and build contains only persistent caches. Sequential coordinator
actual git show review accepts bede72c2a's six-file+298/-6 delivery against
the full RNG contract, archived packet and frozen qualification identities.
S21 is closed with no active packet. DMA, Video latches, remaining macros
and real selected-set startup keep T3/M1 open.

Sequential coordinator actual-change review accepts S22 P1 `52fc45e98`.
The COP has one raw-mode-selected 512-bank setup owner and replaces its prior
single pending-command fields with one discriminated pending operation; no
second queue, Core DMA route, public interface, Shared component, ROM, or
artifact path was added. The existing Board executable proves byte lanes,
bank isolation, invalid admission, copy/fill units, overlap, stable signed
sort, unknown sort ordering and reset. Final complete cached units pass
687/687 per width, and protected release/media hashes match after restoring
two unrelated MyNES EXEs rewritten by an aggregate build. The S22 evidence
archives exact hashes, L2 limits and remaining receiver boundaries. S22 is
closed with no active packet; T3/M1 remain open for Video-owned DMA, residual
macros and real selected-set startup.

Sequential coordinator actual-change review accepts S23 P1 `c48f9e02c`.
The receiver-3 evidence gate covers all ten modes (`14`, `15`, `80`--`87`),
their common registers and their private Video ownership without source import,
ROM inspection, special-case address, API or code change.  It correctly blocks
implementation until selected-set descriptor and palette/brightness oracles
exist; no unqualified mode is reported as a no-op or a RAM copy.  Documentation
governance and `git diff --check` pass.  S23 is closed with no active packet;
T3/M1 remain open for residual macros and genuine selected-set startup, while
the queued Video task owns later rendering/DMA qualification.

Sequential coordinator actual-change review accepts S24 after the final frozen
two-width qualification.  `2a05` now uses the one existing uploaded-command,
pending-operation and checked Core DMA route: for each slot it reads the
unsigned delta at `B1+1e+4i`, then writes widened sums at `B0+6+4i` and
`B0+1e+4i` in that order.  The existing Board executable proves all three
slots, carry, input/output ordering, pending/reset, source failure and late
DMA-lane prefix behavior.  Final full repository-only units pass687/687 per
width (x64 106.24s; x86 125.78s).  No Shared/public ABI, external source,
ROM/media, artifact, integration, desktop/RDP or playable-game claim changed.
The [S24 record](../etc/evidence/t3-s24-cop-offset-add.md) retains the
complete bounded model and frozen hashes.  S24 is closed.  T3/M1 remains open
for unresolved `1905`/`9100`/`9900`, Video qualification and genuine
selected-set startup.

S25's [bounded selected-set diagnostic](../etc/evidence/t3-s25-selected-set-startup-diagnostic.md)
uses the verified external program lanes without retaining protected payload.
It stops identically on x64 and x86 at a CPU-internal fault caused by a write
to `0x43e`, before a COP command checkpoint. A bounded Debug stack observation
confirms V30's existing 16-bit `MOV moffs, AX` branch, not a 32-bit CPU path.
This address is not established as a Board/COP register, so S25 does not widen
a route or weaken the explicit control window. Its owner is an open
MyRaidenII Board/COP mapping prerequisite; T3 remains open for that and its
existing COP/Video/startup receivers.

S26 accepts only the narrow selected-set `0x43e--0x43f` write-only Board
route. The existing Board executable proves that it does not supply readback
or weaken any other control-window rejection. The two-width selected-set probe
then advances from the prior stop by two instructions to the same new `0x6c8`
write on both widths. That later address is explicitly not absorbed: its
Board/Video receiver remains open, along with the existing COP, Video, and
startup requirements. See the [S26 record](../etc/evidence/t3-s26-control-write-hole.md).

S27 accepts only the independently evidenced `0x6c8--0x6c9` write-only span;
the real V30 word store reaches its two byte lanes and retains no state or
readback. Both selected-set probes next stop at the named `0x6ce--0x6cf`
Sprite/Video flags receiver. The [S27 record](../etc/evidence/t3-s27-selected-control-noop.md)
retains its exact boundary, cleanup and final 687/687 dual-width qualification.
S27 is closed; T3/M1 remain open for the receiver and genuine selected-set
startup, without any playable-game claim.

Sequential coordinator review accepts S28's source-policy-bounded disposition:
the selected write at `0x6ce--0x6cf` has a named Sprite/Video owner but no
independently qualified state, reset, decryption or frame contract. The
existing `0x6cb` program-bank receiver remains correct despite the older
reference-file comment naming `0x6c9`: the same fixed Raiden II map explicitly
maps the bank byte at `0x6cb` and leaves `0x6c8--0x6c9` unassigned. S28
therefore leaves S27's narrow no-op intact, imports no reference algorithm,
and transfers the flags receiver to the queued Video task. Documentation-only
checks pass; no source, test, ABI, ROM/media or executable changed. S28 is
closed with no active packet. T3/M1 remains open for Video, sound, Product and
genuine selected-set startup qualification.

Sequential coordinator review accepts S29's complete three-form disposition.
The local classifier remains the only command admission/advance path; all three
forms still reject before creating a pending operation or result side effect.
No original hardware evidence was found to establish their operand/output,
reset or failure contracts, and source-policy rules prohibit deriving those
contracts from reference comments. The blockers remain T3-owned and are not
misrepresented as aliases, no-ops, Video or Sound work. Documentation-only
checks pass; no source, test, ABI, ROM/media or executable changed. S29 is
closed with no active packet. T3/M1 remains open for the three forms, Video,
sound, Product and genuine selected-set startup qualification.
