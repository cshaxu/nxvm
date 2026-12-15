# M5 T594: Shared x86 execution architecture and latency

Admitted on 2026-12-04 from queue position 5. This task receives the open performance work from
[T593 stage closure](../history/M5-T593-ob300-performance.md).
[Queue](../states/QUEUE.md) owns order. Start with the P46 qualification
recorded in the [T593 evidence](../etc/evidence/t593-s6-decoded-execution.md).

Compare fixed guest instruction counts, ticks and outcomes while
separating host thread CPU time from wall time. Measure CPU execution,
routed memory and event scheduling through the existing execution
path. Protect device event order, fetches, faults and timing grades.
Use short equivalent probes to isolate and rank shared changes before
running the full guest workload on each selected batch.

From S109 onward, every whole-machine performance comparison uses
standard speed only. Confirm the active speed before start and exclude
unconfirmed runs. Keep the same setting on both sides. Instruction-only
probes without a Machine clock must be reported separately.

From the S152 owner revision, default performance comparisons cover
NXVM, My5160, My5170, MyDeskPro386, MyOB300 and MyPC110 together on x64.
Run serially on the same host, pairing each product with its own prior
build and stable guest endpoint. Separate unprofiled mechanism evidence
from release experience. Keep cached build, publication and unit tests
on both widths. Run integration on x64 only for this performance work.

## Owner extension from S164

The original six-PC request for independently linked hardware versions
and comparisons is preserved in the [WHP review](../etc/evidence/t594-s164-whp.md).
The [revised scope](#three-pc-whp-delivery) supersedes earlier hardware
targets. This supersedes the exclusion of a parallel backend
below for this explicitly selected variant only. Keep a single executor
per product build. Review complexity at each extraction. Collapse duplicate
fault, wait and stop paths at their owner, remove redundant internal checks
and retain validation at actual trust and lifetime boundaries. Measure
decision sites, returns and duplicated work before and after. Do not trade
a smaller function for more aggregate branches or change event priority.
Preserve the software reference and all earlier
timing qualifications. Do not silently substitute a different CPU.

## Six PC WHP delivery

Historical scope through S171 P1. The initial six-PC comparison and
Core-wide release rule also required a MyRaidenII V30 hardware port.
The following owner decision replaces both requirements.

## Three PC WHP delivery

On 2026-12-14 the owner limited WHP to NXVM default AT, MyOB300 and
MyPC110. Only these rows require hardware delivery and comparison.
Retain the [software pairs](../../rules/EXECUTION.md#required-release-variants)
for all eight products, including the original six-PC software baselines.
My5160, My5170 and MyDeskPro386 still require DOS Setup to respond to
Enter on software. MyRaidenII keeps its software V30 configuration.
No hardware port, native feasibility study or paired run remains for
these four. Preserve prior findings without claiming compatibility.

For each selected row publish a separate x64 WHP executable alongside
its software releases. Keep each current software stem and replace only its terminal
architecture token with `whp` for the additional x64 hardware executable.
For example, keep MyOB300's versioned `_x86.exe` and `_x64.exe` and add
`myob300_0_5_0594_whp.exe` at version 0.5.0594. Derive the version from
the same release owner. Qualify MyOB300 first after the default PC.
Each row needs its path, commit and SHA-256, evidence of actual VP execution,
functional acceptance and paired measurements. S165's private DOS probe
does not qualify any row. Record any missing prerequisite or incompatible
guest behavior as open. Never substitute software results or drop a row.

| App | Stable guest endpoint | Delivery and test owner |
| --- | --- | --- |
| NXVM | DOS A prompt | S170 and S172 |
| MyOB300 | Windows Program Manager, separately time complete Main group icons | S171 and S172 |
| MyPC110 | Digitizer prompt, separately time Starting PC DOS | S171 and S172 |

Use the [six-machine checkpoints](../etc/evidence/t594-s160-display.md)
with fresh software baselines. Run each pair serially on the same host
at confirmed `speed=standard` with matching firmware, media, initial
state and display settings. Verify input, pause, resume, reset and exit.
Capture start-to-endpoint wall time, host CPU cost, input response,
WHP exits and change relative to software. Report each pair separately,
including regressions. Compare without PGO first, then retest the
published binaries. Mark unavailable counters explicitly. Never equate
native VP execution with verified historical CPU or FPU accuracy.

## S169 backend interchangeability

The owner approved this revision on 2026-12-14 after P74 (f2073e7b1).
At P74 the production Board constructed the Soft Machine. P80 establishes
the common Machine links. Production Apps still select Soft. The preview
does not establish interchangeability.

Base declares one public Machine API and one contract for link-selected
implementations. Each backend must satisfy the entire same contract. Keep
common operations and private route storage under one owner. No parallel
registries, forwarding aliases, backend-specific consumer headers, conditional
consumer code or dependencies between Soft and WHP. A build selects exactly
one implementation. Machine owns guest time. Keep host service budgets
separate from guest ticks and preserve software retirement and timing.

Use the same signatures, calling conventions, public types, status meanings,
lifetime and concurrency rules on each shared host ABI. Specify cancellation,
join, reset, partial construction and retryable destruction before moving
ownership. Keep borrowed backing live until the last user releases it.
Audit all callers of the current void Machine destroy operation against
fallible executor teardown, including consumers outside the PC family.

Track CPU and FPU profiles, timing requirements and observation capabilities
independently of backend choice. Inventory every declared profile including
default resolution, V30 and absent FPU. Record supported combinations, explicit
limits and pending evidence separately for each backend. Validate requests
through the common contract. Reject unsupported requirements explicitly with
LIB_STATUS_UNSUPPORTED before execution. Never silently substitute a profile,
simulate success, downgrade timing or create a shadow software processor.
Preserve existing mandatory product checkpoints even when a capability is missing.

### Delivered order after P74

The original candidates were consolidated by actual ownership. P75 Shared
delivered the Base contract, shared private runtime, Soft and WHP bindings
and their tests. P76 NXVM integrated the Board proof and PC lifetime fixes.
P77 NXVM, P78 MyNES and P79 MyRaidenII refreshed software releases. P80
NXVM recorded results and open qualifications. Keep the following gates.

On Windows x64 compile a consumer fixture once against Base, taking typed
references to every public operation. Link those same objects separately
with Soft and WHP. Check the contract symbol set and actual link dependencies
for each binary. Reject missing or backend-only public operations, cross-links,
private includes and fallback. Run the same lifecycle and failure cases with
both implementations and compare observable behavior for shared capabilities.
Retain x86 software coverage. A link pass alone cannot qualify guest execution.

Keep the eight P57 trees frozen. Retain all six PC software receivers and
MyRaidenII as Core consumers. Pair only the three selected PCs with WHP. Include MyNES in full release regression.
Retain S170 through S173 for product qualification, comparisons and publication
audit. No new App, CPU model or speed setting is introduced by this revision.

## Post-P80 architecture review

Owner revision on 2026-12-14, audited at 24be0a7de. The [Machine
receipts](../etc/evidence/t594-s169-contract.md) cover the interface and
selected native operations. The [architecture](../design/ARCHITECTURE.md#machine-execution-contract)
governs all receivers. S169 retains the common prerequisites below. Do not
start production integration until the owner has the review and the next
brief is admitted. Keep S170 through S173 as numbered. Split work within
them by the candidate sequences below. Letters denote review order only.

### What actually links and runs

- Root CMakeLists.txt builds optional Windows x64 tests with
  REPOSITORY_BUILD_WHP. It removes x86-core-machine from the Board test link
  and passes the same archive and object to the native link. The fixture
  in test/x86-nxvm/board-base/backend_contract_smoke.c supplies a synthetic
  25 MHz axis, far jump, CLI and HLT. It changes the request between cases.
  This proves a shared consumer and explicit rejection. It never exercises
  a production AT descriptor, PC session or release firmware.
- src/x86-nxvm/CMakeLists.txt still pulls the Soft target into Board and
  session. src/x86-core-soft/CMakeLists.txt owns x86-core-machine and the
  observable variant. The native target is x86-core-whp. BuildProducts and
  PublishProducts have no corresponding production WHP path. Keep test-only
  observability separate from production links.
- In src/x86-nxvm/board-base/machine_board.c, prepare_executor derives
  required_capabilities from retirement mode alone, defaults modeled CPU
  to 80386 and forwards instruction costs and waits. Board creation chooses
  the high alias for host service. The model helper selects 00FF0000h for
  286, FFFF0000h for 386 and 486SX and zero for XT. The native reset CS
  base in src/x86-core-whp/machine.c is FFFF0000h. Prove the actual reset
  fetch and alias lifetime for each machine. Keep its visible decode intact.
- src/x86-core-base/machine/configuration.c requires HOST_SERVICE to use
  the host capability, zero unused profiles, no retirement qualification
  and a positive macro rate. WHP supports_service additionally requires
  the exact host bit, a 32-bit rate, strict reload and zero instruction
  costs, CPU gate, prefetch reservation, external page cost configuration
  and waits. Soft offers instruction budgets and observations. Today no
  production historical request is also a native request. Zero FPU in
  host mode still exposes the host FPU.
- Under src/x86-nxvm/machine, runner.c always sends an instruction quantum
  (256 Standard or 4,096 Turbo) before debug limiting. Turbo can also
  have zero ticks. Native run rejects
  nonzero instructions and needs positive ticks. machine_info.c propagates
  get_cpu_profile failure, which Base runtime.c requires for host service.
  control.c skips refresh when instruction observation fails. debug_adapter.c
  requests snapshots, register updates and watchpoints. A successful boot
  alone would miss these failures. Preserve explicit debug requirements.
- In src/x86-core-whp/executor.c, the counter spans mapping refresh, IRQ
  preparation, VP entry, timer drain, parity synchronization and exit work.
  A sleeping VP can return zero. machine.c requests at most 1 ms per kick,
  with possible overrun, then publishes service ticks. These are neither
  retired cycles nor exclusive VP time. Check device advancement before
  pacing. Never count one interval twice or manufacture ticks on idle HLT.

### S169 common prerequisites

Scope stays with Shared Core and tests, plus NXVM consumer proofs. No App
selection or product acceptance. Retain P75 through P80 evidence and the
eight frozen P57 trees. Review the following before production admission.

1. Shared candidate A. Extend the common admission tests beyond the three
   broad capability bits in machine_interface.h. Describe model, FPU
   visibility, reset, time, bus, power, state access and debug requirements
   independently. Test all modeled pairs in the [inventory](../etc/evidence/t594-s169-contract.md),
   unresolved defaults, unknown flags, absent host support and conflicting
   inputs. Compare identical invalid requests, output validity and lifecycle
   transitions including nested run/reset, callback stop and failed teardown.
   For example, x86_core_cpu_set_nmi in src/x86-core-soft/cpu/cpu.c only
   accepts the modeled 80486SX level input and checks stop, clock and mask.
   WHP machine.c latches a native edge and checks the mask. Test the level
   input separately from signal_nmi. Specify applicability per admitted
   profile. Do not generalize a native edge into clock or SMM support.
   Keep one validation path for shared rules and one private implementation
   check per runtime. Do not make the host bit a product selector.
2. Shared candidate B. Exercise REP INS as well as OUTS on a real VP.
   whp_port leaves a successful operand open. whp_memory completes a prior
   operand before reads only. P82 reproduced the conflict between an
   accepted port read and a second transaction for destination writeback.
   Keep the original read owner through writeback and terminal failure.
   Test byte and word input, RAM, routed and split
   destinations, failed writeback, partial REP, pending DMA and cancellation.
   Count data consumption, completion, destination writes, index/count,
   restart and first fault. Check the unconditional final whp_complete after
   emulation failure. Preserve exactly one accepted effect without replay
   or premature DMA. Do not bypass the map or relax the ownership guard.
   See the [native regression](../etc/evidence/t594-s169-writeback.md).
3. Shared candidate C. Test native timer overrun across PIT, DMA and IRQ
   deadlines, simultaneous host cancel and NMI, masked halt, reset during
   I/O, failed state capture and failed quiescence. Verify fault detail,
   valid output fields, no stale snapshots, no callbacks after join and
   exactly one release. Require matching status for equivalent failures.
   Distinguish a native service failure from a guest fault. Leave unrelated
   unsupported operations explicit. Repeat both link probes and the frozen
   tree comparison. Add negative controls for missing symbols, drifted
   types, leaked dependencies and wrong imports.
4. NXVM candidate D. Link one unchanged Board and session test consumer
   both ways. Exercise supported Board requests through reset, halt, stop
   and retry. Require deterministic pre-execution rejection of unsupported
   production inputs. Capture the session information and budget mismatches
   as negative cases. Positive production session execution belongs to S170.
   A failed common gate blocks S170. No extra adapter or App switch.

These are engineering prerequisites. The release rule applies throughout.
The dependency order is common proof, AT, two receivers, matched pairs,
then the final audit. Track missing variants from the first affected change.
On 2026-12-14 the owner approved technical acceptance of S169 through
S172 against their own gates and final publication acceptance at S173.
This T594 sequencing exception defers only the aggregate closure check.
Build, verify and publish affected available variants throughout. Retain
every missing qualification and all 19 release obligations. Never certify
an incomplete set or promote a preview.

### S170 default NXVM AT

**Entry and target.** Require the S169 common gates, reviewed default
descriptor, actual Windows x64 VP, release firmware and matching software
baseline. Build the first deployable hardware AT through one reusable
selection and publication mechanism. No other model port or speed change.

**Blocking mismatch.** src/app-nxvm/product_binding.c and machine_config.c
request an 80386 without FPU, one base tick and an unqualified zero-rate
axis. The descriptor validates that axis. The PIT ratio 596591/4000000
does not certify processor frequency. Changing the enum alone is invalid.
Do not copy the probe's 25 MHz. Preserve the exact descriptor. Require
separate reviewed compatibility data for host ISA and FPU exposure,
reset, nominal service rate, PIT/RTC/controller ratios and timing limits.
Validate the rate against device traces and a measured standard-speed
reference. Exact requests still require exact execution.

**Owner decision, 2026-12-14.** Allow a distinct, explicitly labelled host
ISA and host x87 compatibility configuration for the PCs in the current WHP matrix. Validate
and disclose each difference per model. Preserve software configurations,
device timing and every functional checkpoint. Do not infer V30 approval.
A single x64 object linked twice at S170 P1 started AX at 5A5A, executed
FNINIT, FNSTSW AX and FNSTCW to zeroed RAM, then halted. The default
80386 without FPU left 5A5A and 0000. Host service returned 0000 and
037F on the Windows VP. Both inverse requests failed creation with
UNSUPPORTED. This establishes a visible difference, not timing or boot
qualification. Reject any unapproved requirement mismatch.

**Candidate P order.**

- A, Shared. Move the production Machine dependency to a common interface
  target with exactly one selected provider in each final link graph.
  Build provider-free consumer objects once per identical host ABI and
  compile policy. Bind the provider at final link through the build graph.
  Keep separate output directories and inspect transitive link inputs. Keep host libraries
  private. Extend selected and all-product build, clean deployment and
  suffix verification. Prevent Soft PGO, CPU, FPU and observable helpers
  entering the WHP link. Preserve standalone packages and software PGO.
- B, NXVM. Resolve one immutable machine description plus explicit
  execution requirements at composition. Keep the same descriptor and
  option parser. Select reviewed policy data explicitly, independent of
  which provider happens to be available. Never use the filename, a host
  capability bit or a failed construction to relax requirements. Test the
  same request against both links, including incompatible combinations.
  Feed the admitted budget policy
  to one runner. Keep instruction stepping precise when requested. Use a
  positive tick quantum and existing output deadlines for service. Preserve
  HLT advancement, pause rendezvous before pacing and input/display service.
  Report configured identity separately from actual execution. Reject
  unavailable mandatory observations at admission and optional operations
  at request. No fake instruction count, debug success or backend test.
- C, NXVM. Exercise default AT with production ROM and media through DOS
  A prompt, keyboard echo, display, pause/resume, warm and cold reset,
  stop/restart, normal exit and injected resource failures. Test bad host,
  wrong link, missing requirement and configuration persistence. Compare
  port order, A20, PIC, DMA, PIT, FPU discovery and guest-visible faults.
- D, by release owner, then NXVM evidence. Verify selected and full build,
  real VP progress, identity, hash, adjacent INI and lifecycle on the
  deployed executable. Require the software pair and qualified WHP row.
  Block on any silent substitution, stale artefact, changed software
  behavior or unmet common gate. A probe or preview cannot exit this step.

[Accepted AT evidence](../etc/evidence/t594-s170-at.md) covers the
distinct service configuration. The host exposes x87. Preserve the
recorded floppy traffic difference for S172.

### S171 two PC receivers

**Entry and boundary.** Require S170's reusable build, admission, runner,
release verification and default AT checkpoints. Retain each original
machine definition. Both request no modeled FPU. Test for visible
differences before any compatibility decision. No per-App WHP adaptation,
private CPU access, new platform or shared device fork. Each candidate
is an NXVM integration and evidence unit. Split any reusable Core change
into a preceding Shared P with all receivers rechecked.

| Candidate and source under src | Configuration and required tests | Functional exit |
| --- | --- | --- |
| A MyOB300, app-myob300/ob300_board.c and ob300_card.c | Am386SXLV, 20 MHz macro, instruction cost, PIT/RTC, panel vsync, card remaps and SMI pulse. Base debug.c rejects absent SMI operations. Prove assertion, handling and return with actual firmware. | Windows Program Manager and separately all eleven Main icons. Repeat input and lifecycle on the release. |
| B MyPC110, app-mypc110/pc110_plan.c and pc110_config.c | 80486SX, 33 MHz macro, visible-cache or real-address reload policy, VL82C420 SMI, stop clock, wake/reset, remap, FDC, display and audio deadlines. Test cold boot and resume. | Digitizer prompt and separately Starting PC DOS. |

**PC110 owner decision, 2026-12-14.** Only the separate PC110 host
configuration may explicitly request strict protected data segment
reload. The exact Soft configuration retains visible-cache or real-address
reload. Reject the original policy on a host provider unable to implement
it. Disclose the possible fault on an all-zero descriptor.

**PC110 display revision, 2026-12-14.** The owner retired display
selection and retained only DSTN on both execution profiles. Keep
[the previous receiver](../history/M5-T581-pc110-vdisplay.md) as history.
Verify a single BIOS and font, no captured CMOS seed, independent
configuration files and no display selector. Transfer the
real firmware tests to DSTN. Preserve startup, timing, FDC, power,
wake and lifecycle gates, the three comparisons and all 19 artifacts. Require independent SX external SMI and
STOP_CLOCK capabilities before admitting this service configuration.
**WHP compatibility delegation, 2026-12-14.** The owner authorizes
compatibility changes within the three WHP profiles without individual
approval. Document each visible difference, verify it on the affected
receiver and retain all release checkpoints. Preserve mandated timing
for every Soft configuration. An exact request remains exact.

**Polling decision, 2026-12-14.** Under this delegation, apply bounded
polling only in the separate PC110 service profile. Use the board's refresh
period for repeated scalar reads, defer at most three milliseconds and
settle measured time in full. Disclose the changed event visibility.
Require conservation, reset, lifecycle, POST and device timing checks.
Keep immediate settlement on AT, MyOB300 and all original Soft paths.
See [controls](../etc/evidence/t594-s171-receivers.md#pc110-bounded-polling-decision).

Keep the [DeskPro timing decision](../etc/evidence/t594-s171-receivers.md#deskpro-timing-decision)
as history. Preserve the original Soft timing, waits, prefetch and bus gates.

Candidate C records two deployment receipts after product-scoped
binary commits. Each row needs original firmware and media, software
reference, real admission and cleanup checks, VP evidence and
the S170 lifecycle matrix. Reuse the same consumer objects within an ABI
and compare machine-specific traces. An early screen, preview CRC,
ignored SMI, missing alias, unproved required behavior or skipped row
blocks that receiver and aggregate exit. Record independent evidence
for other rows without declaring the blocked one qualified.

### S172 three paired comparisons

**Entry and boundary.** Require all three qualified S170/S171 rows. NXVM
owns the paired runs and report. Shared owns any separately admitted
neutral instrumentation. No product tuning, x86 performance run or change
to device fidelity in this comparison. Keep the [original checkpoints](#three-pc-whp-delivery)
and prior-build comparisons. Include the inherited DIR budget separately.

On 2026-12-15 the [paired device trace](../etc/evidence/t594-s172-order.md)
identified a correctness failure at final AT PIO completion. Under the
owner's WHP compatibility authorization, correct both read and write in
the common project AT firmware and prove both links against known data.
Keep the original controller and all timing rules. Repeat affected
release gates, deployment and comparisons before exit. Keep earlier
results as pre-correction evidence. No performance tuning is admitted.

- A, NXVM. Freeze serial x64 pairs on the same host with confirmed
  speed=standard. Record revisions, hashes, firmware, media, overlay
  reset, power conditions, display path, settings and initial state.
  Predeclare repetitions, warm-up and outlier handling. Alternate order
  between repeats. Measure without PGO first and repeat on published
  binaries. Keep Console, Window and remote observations distinct.
- B, Shared if needed, then NXVM. Correlate host wall and thread CPU,
  endpoint and input latency with disjoint timed spans. Separate software
  instruction execution or time inside VP calls, exit counts by reason,
  emulation and writeback, device work, address mapping and parity,
  scheduling, timer drain, idle and pacing, frame conversion/presentation,
  input and host I/O. Distinguish nested work and residual time. Measure
  counter overhead against uninstrumented runs. A VP call can include
  host scheduling. Record unavailable counters and resolution. Never
  derive instruction counts or pure CPU cost from service ticks.
- C, NXVM. For every pair record raw samples, median, spread, absolute
  and relative differences, regressions and confidence limits on causal
  claims. Compare guest checkpoints, display and input, IRQ and DMA order,
  faults, timing grade and full lifecycle before interpreting speed.
  Rank bottlenecks with matched workload controls, including compute-only,
  I/O-heavy and display work. Keep fixed instruction probes separate when
  the native count is unavailable. No aggregate speedup can replace a row.

**Exit.** Require three complete reports in both configurations, unchanged
software checkpoints and a disposition for each divergence. Block on
mismatched work, missing pairs, unconfirmed speed or unexplained behavior.
Carry regressions and the one-second DIR decision to T closure.

### S173 lifecycle and publication

**Entry and boundary.** Require the three accepted S172 reports and all
earlier release receipts. Inventory production links again. Keep all
software regressions. No V30 hardware execution or additional product
port is in scope. Shared owns common mechanisms, each product owns its
drivers and release checks, and NXVM owns the T ledger.

- A, MyRaidenII. Check software Machine failure propagation through
  src/app-myraidenii/core/board.c and machine/driver.c. Retain the board,
  audio, devices and backing across failed destruction. Cancel and join
  before release. Verify retry, single finalization, partial acquisition,
  reset, audio wake and restart. Preserve the software startup digest
  db1f73fa40511ae0 at 2,000,000 instructions and isolated Console
  checks on both widths.
- B, Shared and NXVM by ownership. Repeat partial acquisition, failed
  release, retry, reset and restart on the three hardware products.
  Verify a real VP and no fallback. Check all software-only products
  for unwanted WHP links, imports, targets and published files.
- C, each product owner separately, then NXVM audit. Reconcile selected
  and full build outputs with the [release matrix](../../rules/EXECUTION.md#required-release-variants).
  Require three triples and five pairs, 19 files. Record source commit,
  path, SHA-256, PE width, product kind, banner, revision, adjacent INI,
  backend imports, checkpoints and lifecycle for each. Preserve media
  and settings. Repeat the six software PC checkpoints, the two game
  regressions and all three paired checks.

**Exit.** Block on any unresolved lifetime failure, unexplained behavior,
missing, stale, renamed, duplicate, extra, skipped, unqualified or preview
variant. Require all 19 verified releases, three accepted comparisons,
the full common gates and inherited T closure criteria.

### Verification common to the sequence

Apply the execution rules on every change. Retain package manifests,
standalone builds, strict and negative gates, the identical-object and
PE checks, cached all-product Windows releases, x86 and x64 units and x64
integration including native tests, without skips. Compare the eight
P57 trees to 0a3df3fc1. Keep causal measurements separate from release
qualification. Follow each Shared change through every receiver including
MyNES. Split changes, binary receipts and governance by actual owner.
No candidate numbering reserves a P or approves implementation.

## Design objective

Reduce work required to execute the same guest program, without removing guest
semantics. CPU owns architectural execution and instruction timing; neutral
Machine owns physical routing and guest time; Board owns peripheral composition;
the Emulator adapter owns host pacing and publication. Simplify mechanisms at
these owners rather than merging packages or adding a parallel fast executor.

The owner explicitly values lower algorithmic time/space complexity and simpler
code even when short elapsed-time measurements cannot resolve a gain, provided
other properties do not materially regress. Keep correctness evidence separate
from throughput evidence. A repeatable slowdown requires explanation, not silent
rejection or silent acceptance based only on asymptotic notation.

The [architecture ledger](../etc/evidence/t594-s1-execution-architecture.md) freezes
the research universe and owns candidate dispositions. S1 is research-only,
including isolated current-source experiments, not production implementation.
The owner rejected P1's preliminary inventory. The corrected
[research design](../etc/evidence/t594-s1-research-design.md) fixes owners,
invalidators, preserved paths, counterexamples, test obligations and measured
scratch diffs before implementation. S1 was accepted and closed on 2026-12-04;
S2 delivered its approved Core designs and was accepted on 2026-12-04.

## Proposed S sequence

| S | Bounded objective | Exit |
| --- | --- | --- |
| S1 | Complete source/lifetime research and dual-width experiments | Decide A1-A11 now; explicit positive/negative evidence, concrete designs and file/test deltas. No unresolved design passed to implementation. No production changes. |
| S2 | Four fixed X86 Core reductions | Reuse timing prefix boundary and plain RAM write proof; skip unconsumed provider conversion; share pre-arbitration refresh sample while retaining post-DMA query. Preserve all stated contracts, update existing tests/manifests, perform required full dual-width delivery and sixteen releases. |
| S3 | Two fixed X86 NXVM chip reductions | Implement 8042 stage-local endpoint reuse and RTC arithmetic; retain callback mutation boundaries, BAT/response priority and full-width overflow fallback. Existing fixture extensions and complete required receiving delivery. |
| S4 | Receiving and architecture review | Reconcile prior qualification without rerunning unchanged results needlessly; fixed-work and actual guest results, sixteen coherent releases, current source-quality review and honest latency-budget disposition. No speculative new mechanism. |
| S5 | Reuse decoded route geometry | Validate instance-local candidate indexing, live provider dispositions and relocation. Release dual-width and reconcile actual guest latency. |
| S6 | Aggregate the nearest PIT output deadline at the chip | Preserve all visible timer edges, callback order and both PIT owners. Qualify dual-width and verify full receiving with sixteen EXEs. |
| S7 | Register exact dynamic System Card route coverage | Preserve provider precedence, wide accesses and CPU prefetch. Complete dual-width qualification, sixteen deployments and paired DOS receiving. |
| S8 | Deliver the combined guest-time, DMA, PIC and CPU preview reductions | Preserve fixed guest trace, IRQ and DMA ordering, exception restart and MyRaidenII COP clock. Complete one dual-width release qualification and sixteen deployments. |
| S9 | Consolidate comparison-string instruction definitions | Preserve each width, REP condition and restart contract. Reuse the verified CMPS/SCAS draft without reopening MOVS/STOS/LODS semantics. |
| S10 | Reassess integrated execution architecture and remaining latency | Refresh real guest and fixed-work profiles, review remaining candidates against the published sources and state the next bounded improvements. |
| S11 | Qualify the screened Core and Board reductions together | Preserve the fixed-work and cross-profile contracts, run full dual-width qualification, and verify sixteen coherent EXEs and actual receiving. |
| S12 | Qualify provider-opted-in live fetch spans | Keep route and device ownership, batch only certified spans, and validate guest equivalence, excluded paths, first-DIR evidence and the complete release. |
| S13 | Eliminate unnecessary RTC alarm searches | Preserve exact deadline and flag semantics; reject impossible alarms only for valid calendar time, skip dominated searches, verify both widths and sixteen published receivers. |
| S14 | Attribute protected-mode and desktop execution cost | Reconcile current released hotspots, exact-code sampling and bounded no-PGO experiments; select generic reductions with owners, invalidators and regression obligations before implementation. |
| S15 | Replace FIFO page proofs with direct indexing | Preserve proof/query and invalidation semantics, cover collisions and all slots, verify fixed work and icon receiving, then publish and qualify sixteen current EXEs. |
| S16 | Attribute remaining desktop execution after direct-index proofs | Account for all product threads, rank current memory/CPU/video costs, and establish concrete generic designs and no-PGO equivalent-work proof before implementation. |
| S17 | Flatten primary timing classification | Preserve early IMUL/MOV checks and all form/failure semantics; switch the remaining mutually exclusive encoding families, reuse timing regressions and qualify the sixteen-artifact release. |
| S18 | Resolve remaining memory/device calculation costs | Decide RTC periodic arithmetic, KBC observation and page geometry/proof candidates using current code, dual-width finite proof and no-PGO fixed work; no speculative production change. |
| S19 | Replace periodic-rate division with the proven shift representation | Preserve all RTC rate/phase/IRQ behavior, reuse existing regressions, qualify both widths and all sixteen releases; no keyboard or memory-cache redesign. |
| S20 | Resolve protected operand range-check duplication | Prove current segment admission/error semantics, screen one narrow-bound representation without PGO on both widths, and decide it against actual generated work. No production or artifact change during research. |
| S21 | Attribute desktop operand and video-memory transaction cost | Follow actual CPU-to-Core-to-device reads/writes, prove any repeated-work reduction on fixed no-PGO workloads, preserve lanes/observation/ordering; use the icon phase as receiving evidence, not DIR alone. Bounded research before production selection. |
| S22 | Consolidate CT-VGA planar write arithmetic | Install S21 V2 exactly, retain all chip and bus semantics, qualify dual-width complete tests and sixteen artifacts, audit and push cleanly. |
| S23 | Resolve plain-RAM prefetch and parity arithmetic cost | Reuse the existing span mechanism with proven side-effect guards, exhaust byte parity alternatives, verify actual component/CPU paths without PGO on both widths and decide the bounded implementation batch. Research only. |
| S24 | Qualify ordinary RAM prefetch and byte parity simplification | Install the S23 combined patch at its existing owner, extend existing regressions, qualify Windows icon receiving and full cached dual-width tests, publish all sixteen EXEs, audit and push cleanly. |
| S25 | Resolve remaining CPU checkpoint and timing-selection work | Inventory live consumers and side effects, prove bounded generic reductions without PGO on both widths before selecting implementation; preserve exception restart, repeat, observation and guest timing. Research only; current release remains unchanged. |
| S26 | Remove unused legacy timing preparation from the 386 path | Install S25's combined prefix/primary-transfer simplification, preserve every ledger and failure/repeat boundary, qualify dual-width tests and sixteen artifacts with actual desktop receiving. |
| S27 | Refresh integrated Windows desktop execution attribution | Profile the exact S26 receiver by semantic phase, reconcile thread CPU and sampling disturbance, investigate release versus fixed-work evidence and design a bounded generic reduction with concrete owner, preserved contracts, diff and proof. Research only; no artifact or production change. |
| S28 | Complete 386-family translation reuse | Reuse CPU-owned TLB with correct permissions, first-write, task/test-register and invalidation semantics; qualify finite/no-PGO and real desktop receiving, full cached dual-width tests and all sixteen EXEs. |
| S29 | Audit manual-defined reuse across the supported opcode matrix | Research shared mechanisms first (translation, descriptor state, fetch, memory, repetition and exception/task boundaries), then reconcile supported opcode/profile/mode/width/addressing coverage. Separate specified architectural state from optional microarchitecture and host implementation choices; produce a complete bounded ledger, evidence, minimal designs and verification before implementation batches. |
| S30 | Implement audited bit-scan and descriptor reuse | Receive S29's combined two-file design, retain fault/commit boundaries, verify corrected cold-bus timing and no-PGO fixed work, then cached full double-width tests and sixteen-EXE publication. |
| S31 | Reconcile desktop receiving and current execution hotspots after opcode reuse | Use matched no-PGO source receiving and separate unchanged release observations, then phase-specific exact-code attribution. Resolve at most two evidence-ranked generic designs with preserved boundaries and bounded experiments; no production or artifact change. |
| S32 | Reuse the existing live-page proof during device writes | Apply S31's one-function design; retain every dynamic write query and existing failure/side-effect path. Extend existing registration tests, run cached full dual-width qualification and publish sixteen artifacts with updated release PGO. |
| S33 | Deepen the opcode/manual audit against the integrated implementation | Continue S29's 512-slot inventory rather than recreating it. Resolve form-specific repeated work and missing evidence, distinguish architectural obligations from host implementation choices, and deliver concrete minimal designs and preservation proofs before implementation. Admit only after S32 acceptance. |
| S34 | Integrate five screened instruction reductions | Reuse scalar PUSH checks and BA decode, narrow IDIV host arithmetic, remove identical branches and implement the documented 486 permission window; qualify dual-width full tests and sixteen artifacts. Accepted at 1049378a4. |
| S35 | Reassess accumulated Windows desktop work with retained measurement | Retain the small native measurement source rather than lose it with scratch cleanup; observe current release and matched no-PGO work separately, rank actual remaining CPU/Machine cost and resolve at most two bounded generic designs. Research/tooling only. |
| S36 | Reuse the admitted DMA request inside one wait slice | Received S35's private HOLD-support predicate, preserving service boundaries. Existing fixture includes AMD and reduced call counts. Both widths pass full qualification; sixteen artifacts published. Accepted delivery 95b9c07d3; no new state or public interface. |
| S37 | Resolve per-instruction preparation and retirement work | Accepted research delivery 00d44bd5c: scalar Debug-value copies and private retirement formula reuse selected with both-width evidence; unsafe outer timing filter rejected. No production/artifact changes. |
| S38 | Integrate the two screened handoff reductions | Accepted delivery 5d6e9d0f1: designs applied (+15/-8), both widths pass full builds, 716 unit and 48 integration tests; sixteen final publications verified. Final copy lock resolved without rebuilding. No new API, state or fixture framework. |
| S39 | Investigate remaining Windows execution throughput | Owner clarification prioritizes generic execution, not mouse sensitivity calibration. Desktop and Word-launch observations identify CPU/memory/scheduler work. A checked private TLB-way reuse design passes both-width semantic and fixed-work screens; research delivery and review precede implementation. |
| S40 | Reuse the prepared TLB hit at commit | Accepted delivery 6d452c5a9 integrates S39's +12/-8 CPU-only design and minimal existing-fixture invalidation case. Both widths pass 716 unit and 48 integration tests; all sixteen publications and owner-input hashes are verified. See [delivery evidence](../etc/evidence/t594-s40-prepared-tlb-way.md). Generic Windows throughput remains open. |
| S41 | Resolve remaining non-paged memory execution work | Research selects one crossing-transfer helper with the existing non-paging bypass applied before translation preparation: +59/-71 production design, no applied source change. Initial extraction-only design is superseded. Both-width fixtures and state/tick-matched no-PGO probes pass; ordinary results are small/mixed, protected crossing improves in the bounded screen. See [research and exact limits](../etc/evidence/t594-s41-nonpaged-transfer-research.md). All sixteen S40 publications remain unchanged. |
| S42 | Integrate the researched crossing-transfer reduction | S41's exact refined CPU source is integrated (+57/-69), with one existing-fixture regression (net +19) and two manifest hashes. Both widths pass all 716 unit and 48 integration tests; sixteen publications pass PE/version/hash checks and eleven owner inputs remain unchanged. See [delivery and limitations](../etc/evidence/t594-s42-crosspage-transfer.md). No measured Windows responsiveness claim. |
| S43 | Audit instruction scratch initialization lifetime | Select the four redundant entry clears (-4 source design), retain local producers and observation contracts. 132 fixture executions and 124 fixed-work executions pass; layout-controlled evidence explains the synthetic slowdown without production padding. [Research and receiving conditions](../etc/evidence/t594-s43-scratch-lifetime.md). No production/publication change. |
| S44 | Integrate instruction-local scratch ownership | S43 four-clear design integrated (source -4, existing tests +8). Both widths pass 716 unit and 48 integration cases; sixteen publications verified. Paired no-PGO desktop receiving preserves outcomes, with no x64 gain claim. [Delivery evidence](../etc/evidence/t594-s44-scratch-receiving.md); coordinator-accepted at pushed delivery `f32a310a1`. |
| S45 | Reduce MyPC110 boot-to-pen-calibration latency | Coordinator-accepted research at d3bbb9f2e: actual prompt established; no-PGO x64 pair 95.350 to 87.594 seconds, same checkpoint and lifecycle; eight focused dual-width regressions pass. Selected lazy asynchronous access-timing isolation in CPU, prototype +29/-16; no production/artifact change. [Research and exact receiver](../etc/evidence/t594-s45-pc110-design.md). Implementation and full publication remain the proposed S46. |
| S46 | Integrate lazy asynchronous access-timing isolation | Delivered: one production file +28/-15, existing test code net +38, no public ABI/state. Both widths pass 716 unit and 48 integration cases; sixteen EXEs published and verified. Actual released PC110 prompt at 75.168s x64 / 98.920s x86, both lifecycle checks pass. [Evidence](../etc/evidence/t594-s46-event-access.md). Coordinator-accepted at pushed delivery b69b2df4b; T594 remains open. |
| S47 | Attribute remaining PC110 execution-chain cost | Coordinator-accepted at 5fd0e1c94: measured idle device/query repetition; paired Core/Board DMA prototype retains secondary-reset continuation and passes six dual-width owner tests plus equal-work/state/tick probes. Unprofiled x64 prompt observation 87.012 to 80.274 seconds, single-run limits explicit. [Evidence and S48 receiver](../etc/evidence/t594-s47-execution-chain.md). No permanent source/artifact change. |
| S48 | Integrate idle DMA service and FDC empty-work reduction | Implemented paired Board/Core DMA observation/service reduction and empty FDC scan guard; production net +8, existing tests net +8. Both widths pass 716 unit and 48 integration cases; all sixteen publications verified. Released PC110 receiving passes; bounded follow-up old/new x64 73.219/72.625s, old/new x86 98.297/92.019s, with initial x64 variation and failed old x86 probe retained. [Evidence and limits](../etc/evidence/t594-s48-idle-device-service.md). Coordinator-accepted at pushed delivery d36e36993; T594 remains open. |
| S49 | Resolve dormant FDC advancement and deadline work | Selected exact FDC two-site +5/-1 patch; 16 existing fixture executions and dual-width 25,600-case state/callback matrices pass. No-PGO 200-million pairs x64 2.755/2.187s and x86 2.650/2.004s, local single-run limits explicit. [Research and S50 receiver](../etc/evidence/t594-s49-fdc-idle-research.md). Production/artifacts unchanged; coordinator-accepted at 3fce9114c. |
| S50 | Integrate dormant FDC owner-local reduction | Exact S49 patch plus existing-test output sentinel and two manifests. Both widths pass 716 unit/48 integration cases; sixteen publications verified. Released PC110 prompt 81.218s/86.776s and lifecycle/input checks pass; no stable whole-boot speedup claim. [Delivery evidence](../etc/evidence/t594-s50-fdc-idle-delivery.md). Coordinator-accepted after pushed a73ab1a4e; T594 and remaining startup latency stay open. |
| S51 | Reassess integrated PC110 execution hot paths | Native phase sampling and unchanged-source compiler/training experiments complete. Nine-case state/tick agreement; actual x64 current 67.671s versus expanded training 71.454s. Reject expanded training; retain complete checkpoints and current owner boundaries. [Evidence and bounded retirement-handoff research receiver](../etc/evidence/t594-s51-integrated-startup.md). Production/assets unchanged; coordinator-accepted after pushed 925f4137c. |
| S52 | Resolve Core retirement handoff and repeated timing captures | Selected +6/-2 local timing reuse; 40 existing-fixture executions and dual-width nine-case state/tick agreement. Captures 23,236,575 to 13,941,945; no-PGO x86 9.293/8.638s, x64 6.818/6.780s. Actual x64 pen prompt 78.659/78.256s is not a stable whole-boot gain. [Proof and exact S53 receiver](../etc/evidence/t594-s52-retirement-handoff.md); coordinator-accepted after pushed a02ae0d62; S53 implementation receiver fixed. |
| S53 | Integrate local retirement timing reuse | Coordinator-accepted after pushed b6e97ff34: exact S52 patch, 1,528 tests passed, sixteen published EXEs, released PC110 pen prompt x64 65.397s/x86 85.621s. Original inputs/profiles retained; no whole-startup speedup claim. [Delivery](../etc/evidence/t594-s53-timing-reuse-delivery.md). |
| S54 | Correct PC110 DOR readback to remove redundant motor-start waits | Actual no-PGO research reaches the same pen prompt in 52.262s versus 75.794s; roughly 46.38M fewer execution rounds. Retain a Board capability and actual PC110 wiring, preserve legacy defaults, complete cached dual-width tests and sixteen-EXE publication. [Research](../etc/evidence/t594-s54-pc110-startup-research.md) and [delivery](../etc/evidence/t594-s54-dor-readback-delivery.md). Full dual-width 1,528-case qualification and sixteen EXEs pass; actual release endpoint x64 41.586s/x86 55.841s. Coordinator-accepted after pushed 279cc5c33; S54 closed; its deferred enhanced-command receiver is now S59 after intervening S55-S58 work. |
| S55 | Consolidate build and test tooling | Completed; [delivery](../etc/evidence/t594-s55-tooling-migration.md). The former planned FDC receiver was deferred, not executed here. |
| S56 | Consolidate native test/tool ownership | Closed; [evidence](../etc/evidence/t594-s56-native-tooling.md). |
| S57 | Simplify PC110 FM execution | Closed at 76305bc6e; [evidence](../etc/evidence/t594-s57-pc110-fm.md). |
| S58 | Flatten MyOB300 indexed registers | Closed at 2280b4f23; [evidence](../etc/evidence/t594-s58-ob300-registers.md). |
| S59 | Correct the PC110 enhanced FDC command handshake | Closed after pushed 6b92ad572/a8881a2b4/503084ad4/a5a6cd965 and coordinator review. Model-gated 12h/14h contract, preserved Intel grammar, non-PGO startup 50.955 to 45.078 s x64 and 63.527 to 59.282 s x86. All 1,531 unit/integration cases and sixteen releases pass. [Delivery and limits](../etc/evidence/t594-s59-fdc-delivery.md); no full-SMC/FIFO claim. |
| S60 | Screen scheduler simplifications | Compare the actual deadline selector with relative reduction, audit dormant-device short circuits and prove which work can safely disappear. Dual-width no-PGO differential and compiled output before shared implementation. Closed after [differential review](../etc/evidence/t594-s60-scheduler.md) at da4483bd0. |
| S61 | Apply the selected direct delay reduction | Accepted and closed after 73b490ae8. Removed 19 net lines, preserved S60 candidate bytes, passed [full qualification](../etc/evidence/t594-s61-scheduler.json) and deployed sixteen EXEs. |
| S62 | Short-circuit 486 address dependency work | Accepted after e7bc1926c. [Evidence](../etc/evidence/t594-s62-agi.md) confirms reduced classification work and equivalent guest results. Host timing is mixed. Full publication and tests passed. |
| S63 | Reprofile PC110 boot to pen calibration | Accepted after 11921f766. [Eight observations](../etc/evidence/t594-s63-boot.md) identify a longer DOS-to-pen interval and repeated CPU work. No source change. |
| S64 | Separate pre-PGO source cost and first-byte reuse | Accepted after 3e8850fb2. [Matched checkpoints and differential results](../etc/evidence/t594-s64-fetch.md) select the first-byte guard. |
| S65 | Consume the initial opcode from the delivered prefetch | Accepted 04eda887f and all sixteen releases. [Qualification and timing limits](../etc/evidence/t594-s65-opcode.md). |
| S66 | Separate PC110 worker and elapsed boot costs | Accepted ccb72d7a2. [Measurements and review](../etc/evidence/t594-s66-worker.md) select decoder locality. |
| S67 | Group active decode fields and simplify lexical preview | Accepted 41eadfb5c and [all sixteen releases](../etc/evidence/t594-s67-layout.md). [Pre-DOS attribution](../etc/evidence/t594-s67-post.md) retains the SMC fidelity gap. |
| S68 | Attribute pre-DOS CPU work on MyPC110 | Accepted [operation counts](../etc/evidence/t594-s68-post.md). Select empty cache sets and unbuffered completion. |
| S69 | Simplify 486 cache validity and bus write completion | Accepted 26fdb040b [cache changes](../etc/evidence/t594-s69-cache.md) and all sixteen releases. |
| S70 | Diagnose first-row mismatch in PC110 capture | Accepted [native capture controls](../etc/evidence/t594-s70-capture.md). Full CRC gates unchanged. |
| S71 | Attribute repeated CPU work before DOS | Accepted [fixed phase attribution](../etc/evidence/t594-s71-dispatch.md). Prioritize instruction byte reuse and range invalidation. |
| S72 | Prove instruction record reuse | Accepted [dual-width comparison](../etc/evidence/t594-s72-record.md). Select A for S75 with matched omission control. |
| S73 | Reduce range invalidation work | Accepted [range comparison](../etc/evidence/t594-s73-range.md). Select skip for S75. |
| S74 | Audit repeated decode reuse | Accepted [prefix comparison](../etc/evidence/t594-s74-prefix.md). Select split for S75. |
| S75 | Integrate proven CPU reductions | Accepted [joint reduction and full qualification](../etc/evidence/t594-s75-joint.md). |
| S76 | Attribute pre-DOS polling cost | Accepted [fixed-interval comparison](../etc/evidence/t594-s76-polling.md). Select read-only geometry reuse for S77. |
| S77 | Reduce repeated route searches on fetch | Accepted [read-only mask comparison](../etc/evidence/t594-s77-routing.md). S80 receives guard with live provider and partial-claim checks. |
| S78 | Review SMM state transfers | Accepted [raw registration mask](../etc/evidence/t594-s78-raw.md) for S80. Preserve ordered transfers. |
| S79 | Review per-round Machine costs | Accepted [RTC arithmetic](../etc/evidence/t594-s79-periodic.md) for S80. Preserve scheduling order. |
| S80 | Integrate and qualify selected changes | Closed with [joint evidence](../etc/evidence/t594-s80-joint.md) and sixteen verified releases. |
| S81 | Attribute small-route overhead before PC110 DOS | Closed with [dual-width counts and isolated comparisons](../etc/evidence/t594-s81-routes.md). |
| S82 | Reduce the work before device cache rejection | Closed with [raw overlap evidence](../etc/evidence/t594-s82-raw.md), both widths and sixteen releases. |
| S83 | Attribute polling cost after S82 | Closed with [dual-width phase and bus counts](../etc/evidence/t594-s83-polling.md). |
| S84 | Reduce idle CPU bus work | Closed with [idle bus selection](../etc/evidence/t594-s84-idle.md). Carry the exact +3/-2 patch into S86. |
| S85 | Reduce branch preview copies | Closed with [paired measurements and read-set audit](../etc/evidence/t594-s85-preview.md). Select the narrow copy for S86. |
| S86 | Qualify joint CPU reductions | Closed with [joint evidence](../etc/evidence/t594-s86-joint.md). Sixteen releases and both complete suites verified after one integration rerun. |
| S87 | Attribute 486SX retirement and PC110 variance | Closed with [measurement and selection](../etc/evidence/t594-s87-retirement.md). Keep boundary checks and select the idle wait clear for combined verification. |
| S88 | Inspect elapsed time and board callbacks | Closed with [PC110 attribution](../etc/evidence/t594-s88-scheduler.md). Select the controller reduction with S87 wait. |
| S89 | Qualify wait and controller reductions | Closed with [release qualification](../etc/evidence/t594-s89-controller.md). |
| S90 | MyOB300 Windows 3.1 mouse | Closed with [motion measurements](../etc/evidence/t594-s90-pointer.md). Preserve trails and calibrate at the App. |
| S91 | MyOB300 OEM motion | Closed with [calibration and dual-width measurements](../etc/evidence/t594-s91-motion.md). Original trails retained. |
| S92 | MyOB300 input to presentation | Closed with [timings and same-part travel evidence](../etc/evidence/t594-s92-input.md). Host calibration remains open. |
| S93 | MyOB300 mechanical range | Check the reference travel against OEM calibration, endpoints and packet grouping before replacing S91. |
| S94 | MyOB300 original mouse inputs | Determine what the supplied driver reads at mechanical limits and how this constrains calibration. |
| S95 | MyOB300 virtual arm | Validate bounded projection into OEM counters and replace ad hoc gain on qualification. |
| S96 | Idle board costs | Quantify profile callback frequency and common scheduler work in the current Windows workload before choosing further optimizations. |
| S97 | Disk service demand | Measure pending, due and idle controller work and qualify a common fast path against actual service semantics in private probes. |
| S98 | Disk dispatch comparison | Cross-check service order and measure the S97 split before PGO on both widths, then select the production form. |
| S99 | Disk dispatch delivery | Adopt S98 chip service extraction and verify cached full builds, all sixteen receivers and both complete test suites. |
| S100 | Published DOS latency | Remeasure both S99 executables and identify the delay by visible guest progress before choosing the next execution change. |
| S101 | DOS scan attribution | Bound the two guest free-space calls, compare CPU work, storage and scheduler demand, and locate the next common hot path. |
| S102 | Conditional execution | Check all short and near conditions and SETcc, reduce duplicate decode plumbing and verify equivalent execution against S101. |
| S103 | Conditional decode delivery | Integrate S102 by digest and qualify both widths and every deployed product. |
| S104 | Sequential advance | Measure direct immediate consumption and preserve EIP, bus and exception boundaries. |
| S105 | Sequential advance delivery | Integrate E and qualify shared CPU consumption across all receivers. |
| S106 | DOS installer startup | Measure three BIOS-to-setup paths and locate shared work before optimizing. |
| S107 | PIT latch study | Measure preserving chip and Board deadlines on observational commands across both widths. |
| S108 | PIT observation delivery | Preserve valid latch deadlines, test both personalities and publish all receivers. |
| S109 | Stable installer comparison | Pair standard-speed IBM and DeskPro releases through stable screens and check input separately. |
| S110 | Width-specific attribution | Split standard boot cycles and inspect linked hot code before assigning causes. |
| S111 | PIT placement experiment | Cross old and retained latch behavior with controlled advance placement and sparse clocks. |
| S112 | Early firmware cost | Compare matched DeskPro CPU and Machine checkpoints against PIT activity and linked controls. |
| S113 | External access cost | Implement the S112 per-space rejection and aligned page tag, preserve wait order and verify all receivers. |
| S114 | Wait service cost | Attribute per-tick work in the S112 firmware prefix. Preserve READY, refresh, DMA, prefetch, stop, budget and device boundaries. |
| S115 | Idle arbitration | Simplify private scheduler checks, avoid inactive bus service and qualify reuse of idle observations under the S114 boundaries. |
| S116 | Setup readiness | Separate stable output from keyboard readiness on 5170 and DeskPro, trace the first Enter through the real standard-speed path and attribute remaining guest delay. |
| S117 | AT keyboard identification | Resolve My5170 interrupt reply timing and DeskPro stale special reads. Verify one Enter reaches defaults on both widths at standard speed. |
| S118 | Inhibited input | Check release during keyboard inhibition and prevent unintended repeats without bypassing the controller. |
| S119 | IBM polling instruction paths | Use S106 to study shared TEST, conditional branch and LOOP costs at fixed guest work on both widths without PGO. Preserve every read, tick, interrupt and exception boundary. |
| S120 | Short branch simplification | Integrate S119 B, verify x86 risk on broader fixed work before PGO and compare stable Setup at standard speed on all three machines. Qualify all receivers. |
| S121 | DeskPro stage attribution | Split first KB to Setup detection at boot entry. Identify repeated work in memory, timer and I/O paths with standard speed and unchanged guest behavior. |
| S122 | PIT delivery | Skip zero device advances after clock conversion, preserve board ordering, check standard-speed release behavior and qualify all receivers. |
| S123 | DeskPro stage attribution | Measure executed instruction groups and CPU versus surrounding work through boot entry. Select the next shared simplification. |
| S124 | Control timing ownership | Avoid irrelevant operand and privilege work through existing dispatch. Compare S123 and baseline on matched standard-speed work before release. |
| S125 | Retirement attribution | Separate execution, retirement timing and board service on matched standard-speed guest work. Identify repeated operations with a safe removal argument. |
| S126 | EGA field delivery | Apply the S125 private phase simplification, verify IRQ and blink boundaries, qualify both widths and all releases. Compare standard-speed DeskPro Setup in both orders. |
| S127 | Deadline provider costs | Investigate x86 DeskPro variance and split deadline work by provider on matched guest work. Look for unnecessary reads, conversions and traversal without changing event order. |
| S128 | Bounded EGA deadlines | Narrow proven private dot distances. Verify generated arithmetic, timing equivalence and both release widths at standard speed. |
| S129 | Boot variance and remaining CPU cost | Separate standard-speed serial and concurrent host effects, check matched no-PGO work and identify a shared cost that can be eliminated without changing device order. |
| S130 | String and port timing dispatch | Deliver the S129 indexed classification, check ledgers and timing tests, qualify all receivers and compare standard-speed Setup serially. |
| S131 | Release boot attribution | Investigate S130 x64 elapsed and Enter differences. Separate identical-image variation, firmware work, DOS load and input latency on standard-speed serial controls. |
| S132 | Scalar port timing and linked layout | Separate real-mode port form selection from protected permission checks. Test fixed work before feedback, isolate linked layout effects and require standard speed throughout. |
| S133 | Scalar port timing delivery | Publish S132 with the existing cached graphs, verify all receivers and compare serial standard-speed DeskPro Setup. |
| S134 | Shared execution costs | Rank repeated CPU and device service work using S125 and S131 traces and current fixed-work controls before more local tuning. Preserve every observable boundary. |
| S135 | PIT and RTC service | Publish S134 with the existing cached graphs, verify all receivers and compare serial standard-speed Setup. |
| S136 | DeskPro x86 fixed-work investigation | Isolate S135 PIT and RTC changes from layout and pacing on matched guest work. Verify CPU costs before any further release. |
| S137 | DeskPro private observer failure | Isolate two S136 access violations. Compare the exact private harness with an unmodified timer path and require location evidence before assigning a production defect. |
| S138 | Test display capacity | Align the indexed test observer with video capacity, cover final pixels and verify both widths plus the real DeskPro observer. |
| S139 | Deadline selection costs | Separate per-device query and conversion costs in the existing scheduler. Rank avoidable work against earlier evidence without dropping callbacks. |
| S140 | EGA geometry delivery | Compare the S139 register-derived geometry with the original on matched work before feedback. Qualify all receivers and compare serial standard-speed Setup. |
| S141 | Scheduler interaction budget | Recheck My5170 x64 across interleaved placements before attributing changes. Quantify provider calls per guest event and inspect keyboard input, DMA and timing invalidation. Require a proof of observable ordering before coalescing service. |
| S142 | DMA idle observation | Reuse the S141 negative result at the Board cascade owner. Verify callbacks and matched CPU work before feedback, then qualify both release widths and recheck standard-speed Setup. |
| S143 | Keyboard interaction costs | Separate chip observation, board translation and controller policy costs. Investigate eliminating repeated signal reconstruction without stale external input. |
| S144 | Keyboard observation delivery | Apply the S143 live signal path, verify both widths before feedback, then qualify all receivers and compare standard-speed Setup including DeskPro in both orders. |
| S145 | Scheduler interaction architecture | Separate My5170 guest work, CPU cost and elapsed time by boot phase. Rank time spent in deadline selection and advancement against CPU execution. Map every invalidation and observable boundary before choosing a way to reduce calls across devices. Compare matched work against the integrated build and retain a live reference for research only. |
| S146 | Refresh ownership and execution | Keep pending-row service distinct from the granted bus interval. Validate cross-device order, actual deadlines and split budgets before integrating. Compare matched work without feedback and standard-speed Setup in both widths. |
| S147 | DeskPro CPU and bus interaction costs | Locate the dominant pre-boot CPU cost using the integrated S146 path and fixed standard-speed work. Count redundant HOLD, refresh and DMA queries across actual service boundaries. Compare the cost ceiling against instruction and memory work before selecting the next change. |
| S148 | Page-local device read routing | Preserve selected alias priority and live device checks. Reuse the frozen page route proof for unrelated or inactive aliases and invalidate it when selection changes. Verify reconfiguration and fixed work before release. |
| S149 | CPU timing cost and data flow | Trace the high-frequency Intel timing selection paths from actual execution. Rank avoidable decoding, formula and metadata work with unprofiled fixed guest progress on both widths. Keep timing, restart, observation and preview contracts intact. |
| S150 | Legacy primary arithmetic | Fold dynamic timing into primary selection and remove impossible 286 attempts. Verify arithmetic, timing origins, matched progress and actual release behavior across both widths. |
| S151 | Control transfer preview | Separate decode and fetch costs for 286 and 386 targets. Investigate reuse within the existing fetch contract while preserving page, CS, write, fault and interrupt boundaries. |
| S152 | Borrow complete target bytes | Use a single prefetch eligibility decision and the existing scanner for verified complete suffixes. Check mismatches, live refill and partial continuation, qualify cached releases and unit suites on both widths, x64 integration and the six standard-speed x64 endpoints. |
| S153 | Video interrupt delivery cost | Audit post-advance observation, compare exact level delivery and edge-only alternatives against reset, rebind, IRQ masking, port changes and independent PIC state. Measure fixed x64 work without feedback before selecting production scope. |
| S154 | Direct video level | Return the current IRQ level on the existing video advance, retain independent port and reset delivery, check fixed-work and actual six-machine standard-speed release behavior. |
| S155 | Unified ModR/M selection | Revisit the deferred combined register and effective-address decoder against the current x64 source. Prove register aliases, fetch order, failure and timing observations, and measure fixed work before selecting a release candidate. |
| S156 | Deploy combined ModR/M decoder | Qualify S155 C on both widths and check all six standard x64 releases. |
| S157 | Decoder attribution on DeskPro | Split S156 register and address selection, compare fixed work and measure each on the same DeskPro boot. |
| S158 | Deploy ModR/M register selection | Qualify S157 R on both widths and check all six standard x64 releases. |
| S159 | OB300 host and guest time attribution | Separate probe affinity, guest pacing and execution cost under standard speed through Program Manager. |
| S160 | Defer display snapshot storage | Qualify S159 B on both widths and check all six standard x64 releases. |
| S161 | Shared hot path reassessment | Check remaining stack probes and identify the dominant active code in all six x64 PC releases. |
| S162 | Retained preview and clock arithmetic | Isolate the preview fallback stack and simplify exact clock conversion with fixed-work checks. |
| S163 | Simplify rational clock advance | Qualify S162 D on both widths and check all six standard x64 releases. |
| S164 | Windows Hypervisor Platform feasibility | Study a parallel x86-whp CPU and FPU backend, host capability and compatibility boundaries. |
| S165 | Base and WHP executor | Implement the first independent x64 executor, service real exits, validate lifecycle and consolidate software run boundaries. |
| S166 | Execution and bus ownership | Extract common contracts and the shared device transaction boundary. Remove seven redundant guards. Keep operand writeback, completion order and one failure owner. |
| S167 | Software isolation | Isolate processor contracts in Base, unify software retirement and wait publication, and separate processor deadlines and prefetch from bus arbitration. Verify both widths and compare x64 execution records. |
| S168 | Package ownership | Move software mechanisms and tests to x86-core-soft. Place Machine contracts and clock arithmetic in Base. Prove route linkage independently. Keep mutable route state private. Verify standalone packages, PGO paths, consumer dependencies and private header boundaries before integrating hardware. |
| S169 | Machine contract | Retain the [common gates](#s169-common-prerequisites) after P80. Prove shared semantics separately from profile support. |
| S170 | [Default NXVM AT](#s170-default-nxvm-at) | Resolve historical requirements, common product build and session admission. Verify real DOS and deployment. |
| S171 | [Two PC receivers](#s171-two-pc-receivers) | Qualify MyOB300 first. Reuse the AT mechanism across the remaining models. |
| S172 | [Paired comparisons](#s172-three-paired-comparisons) | Measure all three matched x64 pairs and explain behavior and cost differences. |
| S173 | [Lifecycle and publication](#s173-lifecycle-and-publication) | Verify software teardown and three hardware releases. Audit the complete release set. |

S3 and S4 were accepted and closed on 2026-12-05. The S4 release is 2243a35c1.
S5 was accepted and closed on 2026-12-06. The S5 release is f4f26a19c.
The [S4 review](../etc/evidence/t594-s4-performance-review.md) records
compute-bound execution, boot/input/pause passes and both missed DIR budgets.
The coordinator may consolidate
or reorder implementation from evidence without adding unrelated scope. A new
contradiction requires an explicit design correction. The complete publication
and qualification obligations remain attached to each code-changing S.

Selected isolated production equivalents are six files, +99/-101 (net -2):
X86 Core +31/-26 and X86 NXVM +68/-75. No public API or persistent state is added.
Test estimates and rejected alternatives are in the research design; the old
transaction relocation is specifically rejected after a synchronous-observer
counterexample, not left for S4 to investigate.

## Prior work and acceptance

The combined 8042/RTC and DMA transaction candidates stayed outside the prior
release. S1 separately proves the local chip work reductions and selects their
bounded designs. It rejects the old transaction relocation because effects
occur after synchronous notification. Historical elapsed-time observations are
retained as history, not promoted into proof of a causal speedup/regression.

Apply the original [guest budgets](../etc/evidence/t591-s4-ob300-dos-baseline.md),
including a one-second DIR-to-prompt result on each host width, with
real-guest boot and native interaction evidence. Record RDP and
Windows observations separately from DOS. Shared production changes
require every [release variant](../../rules/EXECUTION.md#required-release-variants),
dual-width unit tests and x64 integration under the S152 owner revision. The withdrawn standalone ROM Windows candidate
requires a separate owner decision to resume.

T closure requires the [full release set](../../rules/EXECUTION.md#required-release-variants),
[all three PC WHP deliveries and comparisons](#three-pc-whp-delivery),
every ledger area to have a justified disposition, accepted
changes to retain a single production path, all required receiving verification,
and an honest decision on the inherited guest budgets. Completing the S list or
reducing code size alone does not establish usability or satisfy the one-second
DIR target. If the target remains unmet, report it; stage closure needs owner
direction rather than redefining success.

## S4 evidence-led implementation extension

The owner corrected the redundant approval request and resumed the standing
authorization for generic performance fixes. S4 includes the three proved
Core candidates from its review P4/P7-P11: raw address lower bound, reuse of the
partial replacement order, and identity inverse-clock arithmetic. Preserve
all existing callbacks and timing semantics; no public API or App shortcut.
Fresh full dual-width tests and sixteen published EXEs are required. The
original latency budgets and T completion predicate remain unchanged.


## S5 decoded route geometry

The [S5 research](../etc/evidence/t594-s5-route-geometry.md) shows that decoded
routing still spends substantial work on disjoint device ranges. Admit a
two-entry geometry cache for the existing resolver. The cache spans decoded
pages only. Preserve ordered callbacks, failure precedence, raw overlays,
aliasing and split rules. Invalidate on registry rebuild and movable range
updates. Keep the task completion and latency predicates unchanged.

## S6 PIT output deadline aggregation

[Paired receiving and correctness research](../etc/evidence/t594-s6-pit-deadline-research.md)
selects a chip-local aggregate query for the existing Board deadline path.
Board retains its current clock conversion. The independent Board projection
cache is rejected for this batch. No change to T594's original latency target.
The owner accepted and closed S6 on 2026-12-06 at release 6050af371 and paused
implementation. T594 remains open.

## S7 exact memory device route coverage

On owner resumption, select the precise MyOB300 card range candidate from
the decoded routing research. Keep active range information in the existing
registry and obtain it from the card registers at mapping changes. Reindexing
invalidates derived route and plain-memory proofs. It preserves prefetched
bytes because it describes current device coverage rather than requesting
CPU-visible cache invalidation. The existing notifying operation remains
the contract for callers that need it. In the S5 scratch paired DOS run,
worker CPU decreased from 3.188 s to 2.734 s on x64 and from 4.063 s to
3.750 s on x86. Repeat qualification on the accepted S6 baseline. The
original T594 receiving predicates continue to apply.

The [release comparison](../etc/evidence/t594-s7-route-coverage.md) shows
matching route and firmware evidence and a shorter DIR-to-prompt time on
both widths. Both remain above one second. S7 awaits owner review.

### S7 cumulative follow-up after P4

The owner directed incremental integration of verified architecture, code,
state and computational reductions after 8f0dfd357. The existing packet
receives the compatible changes together: clipped address decode, idle
DMA and absent disk service, smaller rational-clock state and 8042
endpoint snapshots, and on-demand CPU formula observations. The timing
selector also drops duplicate initialization owned by CPU refresh.
Keep existing timing, callback and observer semantics. Measure the
combined diff against P4 and qualify and publish the sixteen artifact
receivers together. See the [cumulative review](../etc/evidence/t594-s7-cumulative-reductions.md). The original latency budget remains open.

The [disposition](../etc/evidence/t594-candidate-disposition.md) records every
implementation family, the next frozen batch, and the closed experiments.

Use matching Release builds with PGO disabled for the primary performance
comparison. Keep the compiler, IPO settings, workload, and guest checkpoints
fixed across the pair. Use PGO separately to measure and qualify the user
release. Record both results when they differ.

Screen each draft at the changed component and relevant inward dependency
boundaries on both host widths. Use a representative outward consumer to
verify real wiring when a component-level test cannot reach it. Exercise
additional consumers when their wiring or semantics differ. Run the full
artifact qualification once for a selected release batch.

The owner accepted and closed the S7 stage on 2026-12-09 at release
88ed41f43 and directed the next consolidated delivery as S8. T594 remains open.

S8 closed at qualified release 7f5410157 by the owner's explicit direction.
The [release receipt](../etc/evidence/t594-s8-joint-release-results.json) records the exact
published latency results. The 1 s DIR target remains open.

S9 closed after owner acceptance of release 2353981d3. The
[release receipt](../etc/evidence/t594-s9-string-consolidation-release.json)
records the verified comparison-string consolidation and published latency.
The 1 s DIR target remains open.

The [S10 integrated review](../etc/evidence/t594-s10-execution-latency-review.md)
records the frozen S11 batch, the later provider capability, and the
real DOS x86 order reversal. The implementation batches remain proposed.

The owner accepted S10 at 816680aa9. S10 is closed; the original
latency targets and release qualification still apply to implementation.

The owner accepted S11 release d6550277d and confirmed improved DOS
startup. The [release receipt](../etc/evidence/t594-s11-core-board-release.json)
retains the x64 echo retest and the open first-DIR target.


S13 was coordinator-accepted and closed at release 6ee8347e5 under the owner's
automatic optimization acceptance authorization. The
[RTC evidence](../etc/evidence/t594-s13-rtc-alarm-search.md) records the bounded
search reduction and the immediate Windows comparison; the original latency
targets remain open. The next research receiver is protected-mode execution
and desktop work, using this released baseline.


S14 is coordinator-accepted as documentation-only research. Its
[desktop investigation](../etc/evidence/t594-s14-protected-memory-research.md)
selects direct-index page proofs and rejects enlarged sequential lookup.
The worst reported receiving phase is Program Manager-to-complete-icons;
negative native pairs remain evidence, not discarded results. Production
implementation and release qualification are the next separate batch.

S15 is coordinator-accepted and closed at e81bc4a18. The
[page-proof release](../etc/evidence/t594-s15-page-proof-release.json) records
all sixteen artifacts, dual-width qualification, the retained MyNES intermittent
failure/rechecks and native icon comparison. The direct index is now integrated;
the remaining Windows desktop latency requires a new admitted investigation.

S16 [research](../etc/evidence/t594-s16-desktop-execution-research.md) accounts
for all process threads and selects the bounded primary-timing classifier
change for S17. Both widths pass 3,801,088 differential cases. No-PGO mixed
classification improves, while the small x86 MOV increase remains explicit.
These local measurements do not establish a full Windows latency gain.

S17 [qualification](../etc/evidence/t594-s17-primary-timing-classification.md)
implements the selected classifier with complete dual-width tests and sixteen
published artifacts. The one native pair improves icon-phase CPU but increases
cumulative wall time; the original desktop latency objective remains open.

S17 is coordinator-accepted and closed at release c7148d142 under the owner's
automatic acceptance. Follow-up research remains bounded by the original
execution and desktop objectives; no new implementation packet is active.


S20 is coordinator-accepted as research-only. The
[segment-range review](../etc/evidence/t594-s20-segment-range-research.md)
rejects three concrete replacements after equivalence and no-PGO screening;
none remains awaiting implementation. The published S19 baseline is unchanged.
The desktop icon objective remains unresolved and requires continued generic
execution/memory investigation, not a claim of completed Windows performance.

S21 research is coordinator-accepted. Its [CT-VGA evidence](../etc/evidence/t594-s21-ct-vga-research.md) selects V2 only; S22 owns production qualification. Desktop latency remains open.

S22 is coordinator-accepted and closed at release 5a4eb74cf. The
[qualification](../etc/evidence/t594-s22-ct-vga-release.md) records the integrated
V2 source, full dual-width suites, sixteen artifacts and bounded cleanup.
The desktop execution objective remains open; this selected candidate is now
implemented, not pending in a second optimization queue.

S23 is coordinator-accepted as research-only. Its [RAM prefetch review](../etc/evidence/t594-s23-ram-prefetch-research.md) selects the combined owner-local change and preserves unfavorable measurements. S24 is the sole implementation receiver; no desktop gain or new artifact is claimed by research.

S24 is coordinator-accepted and closed at release 5664dfa91. Its
[qualification](../etc/evidence/t594-s24-ram-prefetch-release.md) records the
integrated ordinary RAM span/parity batch, complete double-width tests and
sixteen artifacts. The single Windows icon-phase comparison improves, while
the overall desktop latency objective remains open.

S25 is coordinator-accepted at research delivery 35470958b. Its
[timing preparation study](../etc/evidence/t594-s25-timing-work-research.md)
selects the combined owner-local simplification for S26 and retains the
checkpoint/side-effect paths. Negative measurements and the scratch build-flag
correction remain explicit; implementation and Windows receiving are not yet
claimed. T594 stays open.

S26 implements the screened timing preparation reduction. Its
[qualification](../etc/evidence/t594-s26-timing-preparation-release.md) records
complete dual-width unit/integration passes and sixteen artifacts, plus both
native desktop pairs. The structural net reduction is retained; no desktop
speedup is claimed, and unfavorable CPU/cycle results remain explicit.
Windows desktop execution attribution remains an open T594 objective.

The owner reports visibly faster desktop population after S28 and requests a
systematic Intel-manual comparison for missed reuse. Planned S29 uses opcode
coverage as an inventory, not one implementation task per instruction. It
prioritizes cross-instruction owners, preserves guest timing and fault semantics,
and does not assume recreating a hardware pipeline improves host execution.
S28 publication qualification completes before S29 admission.

S28 is coordinator-accepted and closed at delivery `1b18bc05f`. Its
[qualification](../etc/evidence/t594-s28-386-translation.md) records full
dual-width coverage, sixteen artifacts and matched no-PGO/release desktop
improvement. S29 is admitted in CURRENT. Its
[active mechanism audit](../etc/evidence/t594-s29-manual-reuse-audit.md)
records the frozen opcode-family inventory and bounded candidate experiments;
production implementation and complete S29 acceptance remain outstanding.


S29 research delivery selects the combined two-file B1/D1-D3 design: bounded bit
scan with timing-result reuse, plus instruction-local descriptor handoff through
far transfers, gates and task transitions. The evidence preserves the necessary
fault/publication order and the deliberate correction of duplicated cold-bus
descriptor charges. S30 receives this design with existing test extensions,
cached dual-width qualification and sixteen-EXE publication; it must not claim a
desktop gain from the short CPU probes alone.

S29 is accepted at pushed research `7c44fbd6c`; S30 is admitted in CURRENT.

S30 is coordinator-accepted and closed at delivery `5564b528b`. Its
[qualification](../etc/evidence/t594-s30-opcode-reuse.md) records the combined
instruction-local reuse implementation, corrected cold-bus penalty, no-PGO
fixed-work results, full dual-width suites and sixteen final artifacts.
The whole-machine latency objective remains open; no S30 desktop speedup is
claimed from the CPU microbenchmark.

S31 research is accepted at pushed `7d9afeac2`. Matched no-PGO desktop pairs,
exact-text sampling and the live-write experiment are archived in the
[reassessment](../etc/evidence/t594-s31-desktop-reassessment.md), including the
unfavorable x64 icon subinterval. S32 is the sole receiver of the selected
+5/-3 design; S31 changed no production source or release artifact.

## Planned S33 audit depth and completion criteria

The owner's renewed opcode request requires more than a dispatch inventory.
S29 completed a mechanism-level survey and selected the changes implemented in
S30. It did not exhaustively prove every operand, mode and exception variant.
S33 is planned, not active while S32 release qualification runs.

1. Reconcile every existing primary/0F inventory row with the final S32 source.
   For grouped forms, explicitly identify ModRM suboperations; for shared
   handlers, name width, addressing, prefix and profile distinctions rather
   than counting each wrapper as an independent algorithm. Record unsupported
   forms and NEC/FPU preservation boundaries without silently treating them as
   certified Intel implementations.
2. For each family, link the relevant local Intel manual section and current
   implementation owner. Separate required reads, faults, flags and guest
   timing from avoidable host work. Existing hidden segment state, TLBs,
   prefetch and descriptor handoff are already implemented, not new candidates.
3. Inspect concrete decode, address, flag, timing and checkpoint consumers for
   repeated calculations or copies. Record a reason to retain each necessary
   operation. Earlier rejected designs retain their evidence; reopening one
   requires a changed design or a diagnosis of the adverse result, not a new
   label. Table presence or an existing test name alone is not proof.
4. Prioritize experiments using the current Windows execution evidence while
   completing the inventory review. For each selected change, specify files,
   estimated diff, owner, invalidation or exception boundary, and how existing
   tests can prove it. Use matched no-PGO fixed work, final state and guest tick
   checks when measurements are needed. Structural reductions and measured
   speedups must be stated separately. Do not benchmark every opcode merely to
   fill a table or use a fresh real boot for each small experiment.
5. Finish with an explicit implemented/retain/reject/receiver disposition for
   each researched mechanism, including unresolved evidence. Selected designs
   must be ready for a bounded implementation receiver; no vague candidate
   backlog or claim that a family-level survey proves every ISA combination.
   Native Windows receiving is performed on accumulated implementation batches,
   with release PGO assessed separately from source-level performance.


S32 is coordinator-accepted and closed at pushed delivery `a9dc58cd6`, with
complete dual-width qualification and sixteen final artifacts. S33 is now
admitted in CURRENT under the scope and completion criteria above.


S33 research is coordinator-accepted: [closure review](../etc/evidence/t594-s33-closure.md).
S34 is the next planned receiver of all five [selected designs](../etc/evidence/t594-s33-implementation-review.md):
scalar PUSH, narrow IDIV, identical branches, BA decode and the documented 486
permission window. It must implement the small missing durable regressions,
qualify the combined no-PGO work and cached dual-width suites, publish sixteen
EXEs and assess Windows receiving separately. No per-opcode benchmark expansion.

S34 is coordinator-accepted and closed after pushed delivery `8fb6f808d`.
All five designs are integrated; dual-width full qualification and sixteen
deployed artifacts are verified in the [delivery evidence](../etc/evidence/t594-s34-instruction-reuse.md).
The source-level workload does not establish a universal speedup, and no new
MyOB300 desktop latency result is claimed. T594 remains open for further bounded
performance reassessment of the integrated baseline.
