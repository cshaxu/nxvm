# M1 candidates — bounded MMIO, board timing, I/O and display

[Queue](../states/QUEUE.md#m1-candidates-after-t12) owns admission.
Qualify stock Windows 2000 SP2 OEM Standard PC graphical startup through
linear login and desktop, then shutdown through the safe power-off screen.
Preserve DOS, Setup VGA and the [T11 display](../history/M1-T11-display.md).
Keep XP qualification, APIC, ACPI and general timer redesign with their
own candidates. No guest patch, replacement animation or shadow CPU.

## Starting evidence

The [T12 release](../history/M1-T12-ide.md#s7-acceptance) is 0.1.0018.
Record the actual preview, firmware and Overlay base digests at entry.
The earlier 0.1.0017 Overlay console diagnostic selected the graphical entry.
SeaVGABIOS reported mode 12h at about 9 s. Of 41 ten-second pause samples,
39 EIPs matched offsets consistent with BOOTVID drawing code, including
31 at F741118F after a byte store. At requested exit, 420.134 active host
seconds, 378.034 guest seconds and 98% of one logical CPU were reported.
The separate window login check timed out. Neither observation measures
completed boot time. Sampling can favor exits. Confirm module identity,
operands, thread progress and interrupt delivery before attributing cause.
The user reported Machine error and slow final shutdown. The console run
exited normally on request. Reproduce both independently.

Use [T8](../history/M1-T8-sp2.md) and [T9](../history/M1-T9-execution.md)
as historical leads. [T596 S3](../../nxvm/etc/evidence/t596-s3.md)
demonstrates lost latch effects on plain mappings. Keep routed planar VGA
as the reference. Preserve the installed acceptance image and its digest.
Compare matched Overlay boots differing only in the selected boot switch.
Use /NOGUIBOOT solely as a control. Keep private media outside Git.

The [pre-admission evidence](../etc/m1-vga-access.md) separates the T8
exit counts and pixel motion from the T9 string workload. Test a split
four-plane drawing model on new traces. Establish kernel progress
independently. Combine measured improvements across layers where their
benefits survive joint trials. Count each operation and cost only once.

## General VGA acceptance

Keep boot-specific observations in diagnostics and tests only. Production
eligibility must follow architectural instruction semantics, actual VGA
registers, current addressing and observable device effects. Never select
a path by OS, module, instruction site, fixed page, pixel position, band
height, animation phase, repeated values, trace signature or boot stage.
Never suppress a read, replay a cached device response, skip a write or
delay a frame merely because a familiar drawing pattern recurs.

Require R2 through R11 to use the independent [workload matrix](../etc/m1-vga-access.md#independent-vga-workloads).
Predeclare held-out cases before tuning. A production optimization needs
a matching non-boot workload with measured benefit, full reference
equivalence and no unexplained regression elsewhere. Retain correct
routed handling outside the proved domain. Report graphics, text and
linear paths separately. A faster logo alone cannot qualify a change.

## Experiment decisions

The [installed Overlay and component probes](../etc/m1-vga-access.md#whp-and-vga-decision-experiments)
make routed byte MOV the first reference for bounded completion. In 30 s of
graphical startup, VP calls occupied 13.754 s and SDK MMIO 11.976 s
including 8.814 s in translation. Device writes occupied 0.096 s.
A known-operand fixture cut mode 0 time from 4.55 to 2.71 ms at the
same 168 memory exits. Measure exit reduction separately. Reconfirm on
the admitted baseline before using these priorities for production.

Direct planar or Chain-4 read/write access remains ineligible whenever
a missed latch can affect a subsequent operation. On the sampled host
WHP rejected write-only mapping. Mismatched planes exposed wrong bytes.
Dirty pages could not recover read order. Restrict temporary grants to
experiments with a proven access contract. Prefer routed strings with
known direction, length and restart semantics for bulk evaluation.

## Board timing checks

In T14 use the accepted T13 MMIO path as the A control. Preserve
the original SDK and failed runs separately. Audit inherited timing by following each configured device
to its observable state, side effects, deadline and actual consumers.
Start with [PIT1 and refresh](../etc/m1-vga-access.md#refresh-wiring-and-evidence-inventory).
Include PIT0/2, Port B, PIC, DMA, RTC, VGA retrace, bus holds and the
host wait path. Record owner, trigger, rates, exclusive cost and required
observer for each. Keep unrelated device work in the responsible batch.

1. RunOS selects the hardware policy. In x86-nxvm separate Port B and
   speaker wiring from bus refresh. Implement B for RunOS without
   refresh requests, grants or refresh-only bus invalidation. Prove all
   consumers of that invalidation first. Keep historical wiring as the
   default, including AT, DMA-based and profile-owned refresh. Never
   select policy by CPU backend. Verify cold start, rebind and reset.
2. Measure B before changing deadlines. Implement C only for unobserved
   intermediate OUT1 edges. Advance PIT state to the observation tick
   with the programmed mode, phase and fractional remainder intact.
   Keep all observable deadlines and simultaneous effects ordered.
   Invalidate projections on programming, gating, binding and reset.
   If a consumer requires individual edges, retain them and document
   the exact dependency. Do not substitute a fixed toggle or IRQ rate.
3. Differentially replay against A at equal guest ticks. Cover PIT
   count and status latches, read-back, reload, mode changes, Port 61h
   bits 4/5, speaker, IRQ0, DMA contention, NMI, external cycles, reset,
   idle wake and stop. Compare visible effects including ordering near
   coincident edges. Require zero synthetic refresh transactions in B
   and C, no PIT1-only wakeups on eligible intervals in C and unchanged
   historical refresh traces on the original profiles.
4. Pair A/B and B/C on DOS, SeaBIOS and installed SP2 Overlay through
   graphical boot, login, desktop idle, interaction and shutdown.
   Report deadlines by owner, grants, VP entries and exits, host CPU,
   wall time, clock lag and control tails separately. Retain failed
   samples. Require equivalent visible state, repeatable net benefit
   and no unexplained regression before promotion. If unsafe or
   ineffective, keep the reference and record a blocker for resolution
   before advancing to T15. A diagnosis alone cannot close T14.

Measure requested versus elapsed wait and wake-to-service tails on the same
clock. Include lost signals, early wakes, concurrent control, reset, pause,
destroy and delayed callbacks. Compare the current bounded wait with a
precise interruptible deadline on matching workloads. Do not busy-spin,
change system-wide timer policy or relax device ordering. The previous
settlement crossover cannot be added to the A/B/C gain.

## Earlier experiment ranking

Use the [bounded execution results](../etc/m1-vga-access.md#bounded-completion-on-installed-windows-2000)
and [follow-up trials](../etc/m1-vga-access.md#short-access-and-joint-io-trials).
This table records earlier evidence. The [new sequence](#candidate-sequence) governs order.
Earlier diagnostics predate the shared refresh. See the c39211727
[deadline, translation and desktop probes](../etc/m1-vga-access.md#pit-deadlines-register-costs-and-live-scanout).
Rebaseline on the admitted
pin. No row has demonstrated a release-level end-to-end speedup.

| Priority | Work and owner | What is established | Decision |
| --- | --- | --- | --- |
| 1 | Bounded MMIO, WHP | The selected 6640-run interval fell from 7.079 to 3.075 s. The wider interval gained 2.17×. The complete trace diverged. | First MMIO candidate after S1 and S2. Block promotion until event and partial-effect proofs pass. |
| 2 | Deadline and idle handling, RunOS and Core | 542755 of 544349 Machine calls did not enter the VP. Those calls took 0.124 s, not 99.7% of wall time. A second probe connected zero-progress waits to overdue deadlines. | PIT1 and refresh dominate login deadlines. Recheck bounded settlement with identical eligibility. One crossover fell from 23.69% to 16.54% of a core. Retain Machine checks and historical arbitration. |
| 3 | Translation and register reuse, WHP | Translation took 8.814 s inside 11.976 s of SDK MMIO. Translating every store slowed the joint fixture. | Prioritize code, source and destination translation proofs within a batch. Repeated checks added 1.46–1.72 s each over the matched span. Narrow register writes remain optional. |
| 4 | Short MMIO, WHP | Explicit translations fell about 40% in c3. Window timing reversed on repeat. A c7 load trial diverged at run 10828. | Keep stores and loads independent. Block the divergent load path. |
| 5 | REP transfers, WHP and device | Paged planar REP 8192 took 753.57 versus 104.17 µs with staging. Small REP 80 favored SDK. | Prove routed bulk semantics and real coverage. Staging does not qualify a general mapping. |
| 6 | Capture and incremental conversion, RunOS and video | Complete-copy fixture fell from 809.53 to 592.37 µs. Active s1 predicted only seven skips in 154 captures. | Separate planar conversion from linear capture. Page replay regressed on dense updates. Adaptive capture saved 43 µs on average but slowed moves 23% and scrolling 5%. Test adaptive clean suppression with complete copies, query costs and publication included. |
| 7 | Local GPA changes, WHP | The two-page experiment avoids full reconciliation. No new map occurred in the measured live windows. | Require a real consumer and equal duties before claiming a gain. |
| 8 | Chain-4 access, video and WHP | 873.35 to 113.86 µs in write-only staging. A later mode 1 copy exposed missing latch effects. | Keep routed unless all read effects are guaranteed. |
| 9 | Mixed port and memory batches, WHP | 48 to 20 exits in an adjacent synthetic stream. No directly eligible transfer in 57512 sampled guest port probes under the tested decoder. | No mixed path for this guest without new evidence. |
| 10 | Scalar port completion, WHP | Lower local port time in c15. Same takeover second as c1. | Retain SDK absent repeatable incremental benefit. |
| 11 | Plane arithmetic and layout, video | Conflicting layout results and only 0.096 s in VGA writes over 30 s. | Require inclusive benefit on held-out cases. |
| 12 | Larger VP service budget, Core and RunOS | The 4 ms outer budget reduced cancellations but did not improve takeover. | Retain 1 ms. Revisit only after fresh attribution. |
| 13 | Plain planar mapping, video and WHP | Write-only permission rejected. Dirty tracking lost read order. Real device latch counterexamples remain. | Closed negative unless a new mechanism preserves the missing effects. |

Keep the old rank for traceability. Event safety and address proofs
precede MMIO promotion. Revisit the VP budget only after new attribution.

For the historical 7.079 s window only, record 3.075 s observed and
2.0 / 1.4 / 1.0 / 0.7 s exploratory milestones after scheduling, access
work, combination and stretch respectively. Require matching work and
rebase the comparison on T13 S1. Do not multiply ratios or treat milestones
as predictions. The [product challenges](../design/PERFORMANCE.md#vga-access-trials)
remain separate, including 5× / 10× correct operand throughput and
the paired login, logo overhead and shutdown checks.

## Candidate sequence

The [22-run comparison](../etc/m1-vga-access.md#abcd-priority-study)
places bounded MMIO before timing changes. Hold the existing board
policy fixed for the first task. The next task owns refresh policy,
PIT projection and wake latency together. Rebaseline on each accepted
predecessor and also preserve the original controls for interaction tests.
T13–T16 are planning labels only. Admit each under the M1 authorization
after its predecessor closes. Allocate actual identifiers at entry.
No APIC, ACPI, XP qualification or general timer replacement here.

Each line below is one candidate S. Arrows separate candidate commit
groups. Keep target ownership separate and allocate actual P at delivery.
Brief each S and apply [verification scope](../states/QUEUE.md). Verify
a hand-testable preview at every S exit, preserving the verified hash
when inputs are unchanged. Each T owns its functional evidence, affected
receivers, paired measurements, seven-gate audit and delivery. Do not
postpone those obligations to the last task.

### T13 bounded MMIO and graphical boot

- S1. RunOS SDK baseline → failure capture → matched graphical and non-boot traces (R1). Count PIT and wake effects without changing them.
- S2. Independent VGA vectors → paged reference replay → access equivalence (R2).
- S3. WHP single-store reference → bounded continuation → differential replay and feasibility (R3). Keep all speculative forms out of production.
- S4. Event injection → partial effects and restart → stop and IRQ replay (R4). Prove the exact first cut including the displaced interrupt case before promotion.
- S5. Code, data and destination translation proofs → bounded integration → same-object consumer checks (R5). Retain SDK handling before unsupported effects. Resolve every divergence inside the admitted domain.
- S6. Paired boot and held-out throughput → desktop and shutdown → release and timing handoff (R11). Block on missing progress, Machine error, unsafe continuation or failed guest checks.

### T14 board timing and host wake latency

- S1. Accepted T13 control → inherited device audit → event and wait attribution (R1, R4). Reproduce the A/C wait regression and identify the responsible wake sources.
- S2. Shared Board policy → historical profile tests → RunOS B selection. Preserve external-cycle correctness and test cold and rebound configurations.
- S3. PIT projection eligibility → C implementation → tick-by-tick differential tests. Preserve PIT state at all observers and fallback where any edge remains visible.
- S4. Attribute requested delay versus overshoot → compare precise event-driven waits → bounded cancellation and wake tests. Retain existing interfaces unless a measured gap requires change. Compare C/D only for residual backlog.
- S5. A/B/C and selected wait policy → recheck MMIO interaction → release and cost handoff (R4, R11). Require the [board timing checks](#board-timing-checks). Block unexplained active slowdowns even if idle improves.

### T15 short accesses and device I/O

- S1. Trace short loads and stores → isolate first divergence → compare guarded paths against SDK and T13 (R5). Reject a path that penalizes common misses.
- S2. REP and string inventory → routed replay → restart tests (R6). Preserve serial device effects and exact partial progress.
- S3. Port and mixed-exit coverage → indexed and scalar tests → conditional WHP trial (R9). Keep SDK when real coverage or gain is absent.
- S4. Plane operation costs → representative device trials → joint remeasurement and delivery (R10, R11). Pass residual scrolling, conversion and publication costs to T16.

### T16 display and interactive workloads

- S1. Separate guest drawing, conversion, copies, publication and paint → repeat interactive and idle baselines → identify the dominant scrolling cost (R7).
- S2. Invalidation and retained-slot trials → full-copy crossover → complete publication and repaint tests (R7). Reject aggregate gains masking movement or scrolling regressions.
- S3. Reconcile Chain-4 and planar mapping negatives → test a new eligible consumer only if justified → record the routing decision (R8).
- S4. Joint ablation → complete guest, historical and display regressions → delivery and interrupt-task handoff (R11). Preserve final paint and distinguish linear takeover from login.

### Migration of earlier checks

R1–R11 retain the former S1–S11 acceptance rows below. Former S1
baseline stays in T13 and its board change moves to T14. Former S4
event safety remains a T13 prerequisite while scheduling changes move
to T14. Former S5 separates translation safety from short-access trials.
R11 applies at each exit and cumulatively in T16. A measured negative
may close an optional trial. It cannot waive mandatory correctness,
guest, performance evidence or delivery requirements.

| Check | Original work groups | Required evidence and decision |
| --- | --- | --- |
| R1 | Baseline and failure capture → paired traces and attribution | Record console and window separately through boot, linear takeover, shutdown dialog, reset and final paint. Capture first failing operation, status, VP exit, CS:EIP, device, time and last good frame. Correlate animation, IRQ delivery and kernel progress from the start. Distinguish Machine error, guest halt, slow progress and harness timeout. Keep bounded diagnostics for an unreproduced report. |
| R2 | Access inventory → reference vectors → layered replay → equivalence review | Cover DOS text, chain-4 and mode 12h. Compare read modes 0/1, write modes 0–3, plane select, masks, set/reset, rotation, logic, latches, boundaries, dirty generation and pixels. Include aligned, half-byte and wraparound spans. Include read-to-mode-1 after matching-plane and Chain-4 reads, mode 2 partial masks and cross-page spans. Rank by exclusive cost on matching paged workloads. |
| R3 | Single-store reference → bounded continuation prototype → differential replay → feasibility decision | Compare SDK, one store and bounded batches. Include backward branches, stack sources, code boundaries, unsupported forms, aliases and changed pages. Require an architecture decision before interpreting non-MMIO instructions. No general interpreter or shadow CPU. Reproduce the write-19 versus write-48 event negative. Hand R4 and R5 the remaining proof obligations. |
| R4 | Recount remaining deadlines after R1 → idle and backlog attribution → event-cut replay → bounded scheduling decision | Compare SDK and R3 at matching progress under the same board policy. Separate time inside VP, no-entry time, settlement, waiting, CPU, lag and cancellation tails. Identify refresh, timer and other device edges before coalescing. Preserve a chance to acknowledge each visible IRQ. Test starvation independently of drawing, plus NMI, DMA, debug, reset, stop, cancellation, clock publication and failure after partial effects. Replay the PIT1 and refresh sequence against a one-edge reference. Bound IDE and host callbacks as well as inner count and elapsed time. Reject unproved draining. Keep general timer redesign separate. |
| R5 | Translation proof → register reuse → short store and load trials → gated MMIO decision → consumer checks | Compare independent removals with R3 and R4. Recheck all three page proofs independently, including nonidentity mappings and code invalidation. Admit cheap stores before code fetch. Isolate first differing read or write in c7. Require independent address proof when GvaValid is clear. Test segments, aliases, page permissions, A/D, register widths, flags, exceptions and restart. No stale grants across VP re-entry. Fall back before side effects only. Resume at the committed boundary after each accepted effect. Release only the proved subset. |
| R6 | REP inventory → direction and size sweep → partial completion tests → measured decision | Separate STOSB, wider stores and strings. Compare short and large routed operations including DF, count zero, page crossing, interruption, overlap where applicable and faults after partial progress. Check indices, residual count, byte order, dirty state, latches and exactly-once completion. Include DOS, Setup and a non-boot workload. Keep SDK outside the proved domain. |
| R7 | Invalidation audit → capture experiment → publication checks | Reuse board generation observation before conversion where reliable. Separate access state from visible changes. Compare unchanged, sparse and full frames with complete output copies. Test retained RGB rows only after generation reuse. Verify palette, scrolling, mode changes, reset, partial updates and complete snapshots on both consumers. Include idle CPU, forced refresh, reliable acknowledgement after publication, stale slots, linear takeover and lost output. Pair window moves and text scrolling on installed Windows with idle and dense updates. Reject regressions hidden by the overall mean. Invalidate on host writes and mapping changes. Keep frozen frame exchange unchanged. |
| R8 | Permission probe → mapping transitions → cost and safety decision | Record the negative permission and latch probes. Reopen direct mapping only for a legal consumer with provable read semantics. Compare local and whole-revision costs before changing any common mapping API. Separate Chain-4 from planar and test full invalidation on unknown changes, rollback, A20 and management windows. Verify masks, latches, watchpoints, CPU/DMA coherence, generation, alias removal and revocation before re-entry on register changes and reset. Include remap costs. Reject unsafe or slower candidates and retain the routed path. A measured negative result closes this experiment. |
| R9 | Mixed adjacency and barrier inventory → scalar port inventory → indexed transaction tests → conditional WHP experiment | Verify every accepted operand completes once using its own port, width and direction. Do not bypass private completion state or extend across RET to force coverage. Check IN and OUT widths 8/16/32 and indexed word writes including ordering and completion. Repeat after R3 against SDK. Keep SDK unless paired gains survive combined trials and regressions are explained. Preserve flags, register widths and string behavior. Keep device decoding in the device. |
| R10 | Device state derivation → plane operations → paired checks | In x86-nxvm compare mode 0 single-plane writes and mode 2 four-plane expansion against R2. Include partial masks and routed bulk strings. Require meaningful inclusive benefit before changing layout or adding dispatch. Keep latch effects and dirty state exact. Verify register transitions, reset and historical Soft behavior. |
| R11 | Combined trials → affected consumer checks → seven-gate review → release and handoff | Isolate interactions by removing each improvement from the combined build. Verify original graphics and animation, linear login and desktop, shutdown, restart, pause, resume, reset and exit. Check DOS graphics, Setup VGA on disposable media, affected historical products and manual preview. Repeat paired serial tests at final pin. Verify actual login separately from display takeover and preserve failures and noncomparable runs. Report failures and residual costs. |

## Ownership and completion

RunOS owns policy, fixtures and lifecycle observations. x86-core-whp
owns VP, port and MMIO mechanics. x86-nxvm owns Board wiring, PIT projection and VGA behavior. Change
x86-core-base only for a demonstrated common requirement. Keep the
Machine API and ABI identical across Soft and WHP and verify the same
consumer object against both. Preserve the frozen eight and verify their
pin at each shared change. Keep source and test ownership paired.
No shared implementation is admitted by this proposal.

At each T entry map R1–R11 to its S rows in the history ledger.
Link prior evidence and record downstream owners for later checks.
Use one row per named checkpoint or access form and transition, with
profile, owner, evidence, regression and disposition. Record the affected rows before and after each S. Reuse valid evidence
for unchanged rows and retain their original measurement boundaries. Accept by direct proof, explain exclusions,
name the receiving task for optional experiments or mark blockers.
Reopen affected rows if inputs change. Require all mandatory checkpoints,
no Machine error in acceptance, no unexplained regression and disposition
of every row. An observed unresolved failure blocks closure. Preserve
unreproduced reports with diagnostic limits. Apply the
[measurement protocol](../design/PERFORMANCE.md#vga-access-trials).
