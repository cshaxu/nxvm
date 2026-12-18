# Supporting Documentation Index

[T601 S1 P12 receipts](evidence/t601-s1-p12.json) cover [standalone discovery and the full Windows baseline](../history/M5-T601-verification-throughput.md#p12-standalone-discovery).

[T601 S1 P11 observations](evidence/t601-s1-p11.json) compare [desktop isolation and scheduling](../history/M5-T601-verification-throughput.md#p11-private-desktop-and-scheduling-pilot).

[T601 S1 P7–P9 receipts](evidence/t601-s1-p7-p9.json) cover the dual-width pilot, profile verification and [additional acceptance](../history/M5-T601-verification-throughput.md#p9-legacy-profiles-and-additional-acceptance).

[T601 S1 receipts](evidence/t601-s1.json) record [Windows verification trials](../history/M5-T601-verification-throughput.md#s1-implementation-review), root timings and supplemental checks.

[T600 S22 receipts](evidence/t600-s22.json) record the [SoftPC refresh](../history/M5-T600-component-quality.md#s22-softpc-refresh), Windows suites, retries and deployments.

[T600 S21 receipts](evidence/t600-s21.json) cover the [exact refresh](../history/M5-T600-component-quality.md#s21-corrective-admission-and-t600-reacceptance), Windows checks and receivers.

T594 S19: [RTC periodic arithmetic](evidence/t594-s19-rtc-periodic-release.md)
and its [release receipt](evidence/t594-s19-rtc-periodic-release.json) record
the selected shift implementation, dual-width full qualification and sixteen
published artifacts. The desktop latency target remains open.

T594 S18: [Device calculation research](evidence/t594-s18-device-calculation-research.md)
and its [receipt](evidence/t594-s18-device-calculation-research.json) select
RTC shift-based periodic arithmetic and retain the distinct keyboard/page
proof boundaries. No production or artifact change belongs to this research.

T594 S17: [Primary timing classification](evidence/t594-s17-primary-timing-classification.md)
and its [release receipt](evidence/t594-s17-classifier-release.json) record the
private classifier reduction, full dual-width qualification, sixteen artifacts
and mixed native Windows phase results.

T594 S16: [Remaining desktop execution research](evidence/t594-s16-desktop-execution-research.md)
and its [receipt](evidence/t594-s16-desktop-research.json) account for all
product threads and screen a bounded primary-timing classifier reduction.
This research changes neither production nor published artifacts.

T594 S1: [Execution architecture and cost ledger](evidence/t594-s1-execution-architecture.md)
records the current shared execution path and final research dispositions.
The [detailed design](evidence/t594-s1-research-design.md) and
[test/count evidence](evidence/t594-s1-research-results.json) correct P1's
insufficient research with dual-width candidate and counterexample experiments.
S1 was accepted and closed on 2026-12-04. S2 implements its Core designs;
research counts alone do not establish a product speedup.
The [S2 implementation record](evidence/t594-s2-core-reductions.md) tracks
the four Core changes, retained semantics and receiving qualification.
Its [verification inventory](evidence/t594-s2-verification.json) records both
widths' complete unit/integration results and sixteen final artifact hashes.
The [S3 chip review](evidence/t594-s3-chip-reductions.md) records the bounded
8042/RTC reductions, preserved mutation boundaries and existing-fixture proof.
Its [verification inventory](evidence/t594-s3-verification.json) records the
complete dual-width suites and sixteen final receiving artifacts.
The [S4 performance review](evidence/t594-s4-performance-review.md) and
[measurement inventory](evidence/t594-s4-performance-results.json) separate
fixed-work throughput, real-guest CPU/wall time and receiving latency. Both DIR
budgets remain unmet; no whole-emulator performance success is claimed.

T589 S1: [Am386SXLV contract](evidence/t589-s1-am386sxlv.md) records
CPU ownership and the two-width baseline.
S2 [ordinary execution](evidence/t589-s2-am386sxlv-execution.md) records
24-bit CPU addressing, reset identity, tests and the receiving release matrix.
S3 [16-bit external bus](evidence/t589-s3-am386sxlv-word-bus.md) records
memory and port lanes, prefetch, qualification and the firmware findings
that guide the SMM implementation.
S4 [system management](evidence/t589-s4-am386sxlv-management.md) records
the AMD entry and restore results, receiving releases, and the verified
firmware and device leads for display and board wiring.

T588 S1: [OB300 identity and convergence ledger](evidence/t588-ob300-convergence.md)
records external archive verification, current implementation owners and the
remaining reset-mapping, execution and performance design proofs.
S2 [reset proof and execution baseline](evidence/t588-s2-reset-proof.md)
records both host widths, the first unmodeled port and local memory-map evidence.
The [S3 design](../proposals/m5-ob300-architecture.md) resolves ownership,
asset publication, receiving tests and usability targets.

T581 S1: [PC110 stopped-state display selection](evidence/t581-s1-vdisplay-design.md)
records ownership, shared contracts, per-variant CMOS, media retention and
dual-architecture release qualification.

Td S181: [Build/cache governance](evidence/td-s181-build-governance.md)
records the repository-wide audit, safe cleanup and actual build/cache proof.

T564 S1: [Committed RGB frame import](evidence/t564-s1-shared-frame-import.md)
records the frozen upstream baseline, receiving ownership and qualification.

T563 S9: [Committed shared import](evidence/t563-s9-shared-import.md) pins the
eight canonical roots, necessary receiving changes and owner-deferred upstream
cleanup. [Ten current artifacts](evidence/t563-s9-artifacts.json) and
[dual-width results](evidence/t563-s9-results.json) record 655 units plus 52
integration executions per width. Native MIDI open/release is distinguished
from physical playback and the earlier unchanged backend failure.

T563 S8: [Whole CPU qualification](evidence/t563-s8-whole-qualification.md)
reconciles the original C01--C17 and inherited receiver universe against current
owners, direct proof, source/model limits and full receiving suites;
[eight rebuilt artifacts](evidence/t563-s8-artifacts.json) retain receiving
identities without asserting that the unresolved native MIDI gate passed.

T563 S7: [Real SX production admission](evidence/t563-s7-production-admission.md)
records A1--A7 construction/reset ownership, removal of staged CPU rebinding,
actual diff, dual-width receiving qualification and eight
[artifact hashes](evidence/t563-s7-artifacts.json). S8 retains final CPU acceptance.

T563 S6: [Selected runtime, observation and bounded transport](evidence/t563-s6-selected-runtime.md)
records Q1--Q6 source ownership, approved observation expansion, qualified
budget delivery, full dual-width unit/selected-integration proof and eight
[artifact hashes](evidence/t563-s6-artifacts.json).

T563 S5: [Event and system elapsed time](evidence/t563-s5-event-system.md)
records complete E1--E6 allocation, model grades, failure/budget proof,
session-restored qualification and eight artifact hashes.

T562 S3: [Equivalent-path consolidation](evidence/t562-s3-equivalent-paths.md)
records five retained owners, per-package estimated/actual deltas and receiver proof.

T562 S1: [Shared import and quality](evidence/t562-s1-shared-import-quality.md)
records the committed baseline, derived repairs and receiving qualification.

T561 S4: [PC metadata/default/trace separation](evidence/t561-s4-pc-policy-separation.md)
records the Board-owned qualification and defaults before neutral execution moves.

T561 S5: [neutral advancement/interrupt boundary](evidence/t561-s5-neutral-advance.md)
records Board-owned progression around the sole internal CPU/FPU readiness path.

T561 S6: [address decode/construction boundary](evidence/t561-s6-address-decode.md)
records explicit neutral range/mask decoding and preserved PC A20/reset policy.

T561 S7: [neutral Machine extraction](evidence/t561-s7-machine-extraction.md)
records the current file preflight, matching test owners and receiver proof.

T561 S3: [CPU/FPU extraction review](evidence/t561-s3/review.md) records the
complete path/symbol diff, independent package boundaries and receiving proof.

T561 S2: [Complete Core disposition and contract inventory](evidence/t561-s2/review.md)
records every source/test destination, symbol and build receiver, PC-policy
separation and the bounded extraction sequence. It is not runtime qualification.

T561 S1: [Pinned SoftPC ten-tree import](evidence/t561-s1-softpc-ten-tree-import.md)
records exact paths, normalized source review, receiver lifetime and qualification.

T560 S1: [Complete 486SX CPU convergence inventory](evidence/t560-s1-cpu-convergence.md)

T560 S2: [Base system implementation evidence](evidence/t560-s2-base-system.md)

T560 S3: [Alignment and RMW investigation](evidence/t560-s3-alignment-rmw.md)

T560 S4: [Translation-cache investigation](evidence/t560-s4-translation-cache.md)

T560 S7: [SMM and system-signal investigation](evidence/t560-s7-smm-system.md)
records the original state map, finite event matrix, actual owners and source
limits before implementation; it is not runtime qualification.

T560 S8: [Inherited instruction reconciliation](evidence/t560-s8-inherited-semantics.md)
records the complete opcode/group universe, family proof owners and actual
source-versus-test gaps; open rows are not qualification.

T560 S9: [Selected timing source and implementation evidence](evidence/t560-s9-selected-timing.md)
records nominal forms, dynamic-access/event ownership, original-source conflicts
and staged implementation proof. It does not open production admission.

T559 S7: [Whole instruction-delta qualification](evidence/t559-s7-instruction-qualification.md)
records whole-ledger reconciliation, the bit-operation LOCK repair and final
dual-width unit, external and artifact validation.

T559 S6: [CPUID and flags qualification](evidence/t559-s6-cpuid-flags.md)

T559 S5: [System-instruction boundary review](evidence/t559-s5-system-instruction-boundaries.md)
records actual cache/TLB gaps, retained test-register regression and explicit
system transfer; it is not completed 486 system semantics.

T559 S4: [CMPXCHG](evidence/t559-s4-cmpxchg.md) records the admitted
compare/exchange batch, original write-cycle contract and proof matrix.

T559 S3: [XADD and LOCK](evidence/t559-s3-xadd-lock.md) records the
  instruction and inherited classifier fix, direct failure proof and final
  qualification/artifact evidence.

T559 S2: [decode and BSWAP](evidence/t559-s2-decode-bswap.md) records the
CPU-only implementation, direct proof, retained machine gate and delivery review.

T559 S1: [instruction inventory](evidence/t559-s1-instruction-inventory.md)
records CPU decode owners, I1--I11, implementation batches and explicit system
gates; it is planning evidence, not runtime qualification.

T558 S2: [source availability](evidence/t558-s2-source-availability.md)
records original-manual identities, candidate hashes, historical captures and
source conflicts that the implementation contract freeze must resolve.
Its [receiver checklists](evidence/t558-s2-receiver-checklists.md) retain all nine
implementation domains, their reviewed source-to-proof map and explicit
unresolved admission decisions; research completion is not hardware qualification.

T558 S1: [PC110 source and gap ledger](evidence/t558-s1-pc110-source-and-gap-ledger.md)
records the initial research inventory, evidence limits and implementation gates.
The [Core/App ownership audit](evidence/t558-s1-core-app-ownership.md) maps
the four current machines, proposed PC110 owners and concrete planning risks.

T576 S3/S4: [PC110 INT 10 video boundary](evidence/t576-s3-pc110-int10-video-boundary.md)
records the bounded two-width INT observation, the superseded interim map and
the corrected source-proven C000-shadow/E000-bank route.

T557 S2: [cursor ownership](evidence/t557-s2-cursor-ownership.md) records the
approved KVM mode contract, Core adaptation and receiving verification.

T556 S9: [quality repair delivery](evidence/t556-s9-quality-repair-delivery.md)
records the flat DeskPro layout, A1--A5 repairs, exact dual-width qualification,
actual diff and ten current artifacts; retain through owner acceptance/history.

T556 S8: [comprehensive quality audit](evidence/t556-s8-quality-audit.md)
records current governance, documentation, code/test ownership findings and
their S9 repair receiver. It does not claim fresh full runtime qualification.

The fixed documentation topology retains this owner-approved area for supporting detail
that does not fit the principal `rules/` and `design/` authorities. A supporting
document may explain evidence, implementation detail, research, or a retired
decision, but it cannot redefine current architecture, source layout, product
UX, roadmap, rules, status, queue, or debt. Conflicts are resolved by the
principal documents named in [the NXVM documentation guide](../README.md).

T555 S1: [selected-controller and board baseline](evidence/t555-s1-controller-board-baseline.md)
maps every retained current Core/App controller route to its owner, direct
tests, source tier and a bounded qualification disposition. It corrects the
pre-migration names in the candidate proposal; it is an admission ledger, not
a claim that every L2/L1/L4 boundary is already complete.

T555 S2: [controller route reconciliation](evidence/t555-s2-controller-route-reconciliation.md)
  records primary-manual review, reproduced PIC/PIT/DMA/refresh defects,
  owner-local repairs, dual-width complete units and all four selected App
  integration groups. It qualifies the S2 batch, not the remaining
RTC/keyboard/storage/video batches or complete controller/product domain.

T555 S3: [RTC and keyboard source ledger](evidence/t555-s3-rtc-keyboard-source-ledger.md)
records original-scan provenance, all 38 RTC/PPI/KBC/keyboard/board row
dispositions, owner-local repairs and receiving evidence. Compaq speed/HOLD
gaps retain their required S6 receiver; S3 is accepted at `2ad955473` with
complete dual-width unit and four-App receiving proof.

T555 S4: [storage source ledger](evidence/t555-s4-storage-source-ledger.md)
records all 22 FDC/four-HDC/media/timing dispositions, original-manual hashes,
repairs, model bounds and final dual-width qualification. Executor completion
is distinct from pushed-diff coordinator acceptance recorded in CURRENT.

T555 S4: [ECC model review](evidence/t555-s4-storage-ecc-model-review.md)
records the owner-approved sourced L2 polynomial, encoding, bounded correction,
media and test contracts. Its independent arithmetic checkpoints do not claim
selected-hardware identity; runtime qualification is in the storage ledger.

T555 S5: [video source and receiver ledger](evidence/t555-s5-video-source-ledger.md)
records the 28-row video/presentation audit, actual selected-card bindings,
bounded accepted S5 repairs and source/receiving proof. Residual hardware
classes remain explicit; it does not claim complete video qualification.

T555 S5: [video boundary review](evidence/t555-s5-video-boundary-review.md)
records reviewed Core copied-text and video IRQ/deadline interfaces, default
guest-firmware prerequisites and the approved separate glyph-capacity boundary.
CURRENT alone owns admission and closure.

T555 S6: [copied glyph capacity](evidence/t555-s6-copied-glyph-capacity.md)
records the fixed 32-byte slot contract, normalized-input padding, component
quality review and full receiving qualification. It does not imply live chip
font production is qualified.

T555 S6: [shared constant naming audit](evidence/t555-s6-shared-constant-naming-audit.md)
records the six-tree default/dimension/capacity review, corrected glyph names
and report-only follow-up proposals. Coding rules remain the naming authority.

T555 S7: [residual video reconciliation](evidence/t555-s7-video-residual-reconciliation.md)
maps all seven transferred classes to current consumers, original-source
facts, retained repaired paths, design estimates and remaining source/output
contract review. Its initial green baseline is not post-repair qualification.

T555 S7: [text raster boundary review](evidence/t555-s7-text-raster-boundary-review.md)
records the existing eight-dot/full-cell transport limit and the proposed
neutral optional Window text raster. It is pending owner review, not Shared
implementation approval, an alternate target policy or video qualification.

T555 S8: [cross-profile controller ledger](evidence/t555-s8-cross-profile-controller-ledger.md)
records the selected DeskPro A3/A4/A5 route, its explicit L2 speed model,
one-owner KBC/PIT/HOLD/DMA chain, full dual-width automated qualification and
the eight rebuilt artifact identities. It does not claim manual electrical or
physical timing qualification.

T553 S1: [four PC App ownership ledger](evidence/t553-s1-four-pc-app-ownership-ledger.md)
records the complete four-App inventory, inward dependency proof, ownership
dispositions and the one App-local receiving repair.

T553 S3: [four PC App contract audit](evidence/t553-s3-four-pc-app-contract-audit.md)
records the single Core-owned request/composition/deployment route, the App
fixed-binding distinctions and the eight static configuration-graph checks.

T553 S4: [four PC App qualification](evidence/t553-s4-four-pc-app-qualification.md)
records the complete x64/x86 App-labelled route matrix, static-gate proof,
artifact disposition and explicit manual/external limits.

T553 S12: [Core and four-App quality audit](evidence/t553-s12-core-four-app-quality-audit.md)
freezes the current owner batches and evidence/disposition contract for the
corrective Core-and-App source audit; it does not claim a production repair.

T553 S13: [Core fixture and INI-owner repair](evidence/t553-s13-core-test-fixture-and-ini-owner-repair.md)
records the one-owner Core-test fixture relocation and Architecture correction;
it does not change Shared or production code.

T546 S19: [CPU external/NPX/Bus evidence](evidence/t546-s19-cpu-external-npx-bus.md)
records the sourced interruptible `WAIT`/TEST/ESC ownership, L3/L2 timing
disposition, direct receiver proof and excluded inputs.

T546 S20: [scalar/formula/transfer timing evidence](evidence/t546-s20-scalar-transfer-timing.md)
records the sourced 80286 `LEAVE`, branch-outcome and VM86 segment-POP
reconciliation at the one CPU timing selector.

T540 S5: [neutral Core source cut](architecture/t540-s5-neutral-core-cut.md)
maps the mixed executor/IBM-PC fields and ordered S6-S8 receivers; Current
owns admission and status.

T546 S18: [string and port restart](evidence/t546-s18-string-port-restart.md)
records the sourced 8086/8088 multi-prefix interruption rule, checked
early-family string helpers and port-effect sweep.

T540 S86: [whole electrical boundary](evidence/t540-s86-board-electrical-boundary.md)
records board-owned parity/D4/speaker/absent-memory operations and neutral
RAM admission, preserved source behavior and product proof. Constructor/private
association and physical component extraction remain separate whole boundaries.

T540 S87: [construction/private-state boundary](evidence/t540-s87-construction-private-boundary.md)
records the whole constructor, header and direct-fixture receiver. Current
owns acceptance; the completed constructor boundary is not physical component extraction.

T540 S88: [physical neutral Core extraction](evidence/t540-s88-neutral-core-extraction.md)
records the real source/test/build move and independent verification. Current
owns its pending acceptance and the remaining flat IBM-PC receivers.

T540 S67: [neutral validation owner](evidence/t540-s67-neutral-validation-owner.md)
records the five verbatim implementation moves and their receiving proof.

T540 S94: [source and coverage review](evidence/t540-s94-source-review.md)
indexes the complete pending receiver review, actual defects and closure proof.
T540 S95: [independent verification](evidence/t540-s95-independent-verification.md)
records tools-on/off dual-width execution and manifest identities; Current
owns acceptance, and neither record accepts the pending implementation.

T540 S96: [artifacts and build cost](evidence/t540-s96-artifacts-and-performance.md)
T540 S97: [delivery review](evidence/t540-s97-delivery-review.md) reconciles
reviewed inputs, complete external integration and build/test cost; Current
owns final acceptance.
records once-only product checkpoints and the EXE deployment timestamp repair.

T540 S70: [Core signal boundary](evidence/t540-s70-core-signal-boundary.md)
records the four CPU signal callers and remaining measured private-consumer
classes before physical relocation.

T540 S71: [memory construction boundary](evidence/t540-s71-memory-construction-boundary.md)
records RAM alias and parity receiving contracts and remaining port ownership.

T540 S72: [port construction owner](evidence/t540-s72-port-construction-owner.md)
records redundant constructor rollback and the distinct reset-I/O receiver.

T540 S74: [firmware publication boundary](evidence/t540-s74-firmware-publication-boundary.md)
tracks the Core-owned binding transaction and board-owned reset alias policy.

T540 S73: [board refresh PIT](evidence/t540-s73-board-refresh-pit.md)
records chip initialization and the Core port-scratch observability proof.

T540 S69: [independent neutral Core](evidence/t540-s69-independent-neutral-core.md)
records actual-source OBJECT linkage without PC board archives and both-width
Debug/Release runtime proof; physical relocation remains open.

T540 S68: [board lifecycle handoff](evidence/t540-s68-board-lifecycle-handoff.md)
records the four private phase bindings and their unchanged execution order.

S7 receiving evidence: [T43 Shared repair artifacts](evidence/m6-t43-s7-receiving-artifacts.md); eight current NXVM binaries, hashes and complete dual-width unit proof.

S10 receiving evidence: [T43 byte-boolean artifacts](evidence/m6-t43-s10-receiving-artifacts.md); rebuilt eight 0535 receivers and corrected test callback contracts.

T539 S1 research: [independent-chip design](architecture/t539-independent-chip-design.md)
and [81-file migration inventory](evidence/t539-chip-migration-ledger.md);
proposed boundaries and decision gates, not an implemented Shared ABI.

T539 S16: [FPU boundary](architecture/t539-s16-fpu-extraction.md), opaque
extension state, CPU-owned pairing and independent test migration.
The [evidence](evidence/t539-s16-fpu-extraction.md) maps original cases,
verification limits and accepted delivery; Current owns task status.

T539 S17: [CPU observation boundary](architecture/t539-s17-cpu-observation.md)
and [verification evidence](evidence/t539-s17-cpu-observation.md); one routed
read mechanism separates inspection from guest side effects before CPU extraction.

T539 S18: [CPU extraction boundary](architecture/t539-s18-cpu-extraction.md)
and [work evidence](evidence/t539-s18-cpu-extraction.md); the owner's
[S18-S32 decomposition](architecture/t539-cpu-work-packages.md) replaces the
single CPU batch. [Incremental inventory](evidence/t539-cpu-incremental-inventory.md)
maps recovery, pending consumers and their receiving packages.

T539 S20: [CPU observation and adapter evidence](evidence/t539-s20-cpu-observation-adapters.md)
records the retained-consumer audit and copied-state lifetime proof.

T539 S19: [CPU bus boundary evidence](evidence/t539-s19-cpu-bus-boundary.md)
records callback coverage and transaction-order qualification after S18.

T539 S2: [concrete chip contracts](architecture/t539-boundary-contracts.md),
including firmware-hook consumer proof and the approved first PIT extraction.

T539 S3: [PIT extraction evidence](evidence/t539-s3-pit-extraction.md),
the opaque chip boundary, NXVM reconnection, receiver tests and artifact identities.

T539 S4: [RTC extraction evidence](evidence/t539-s4-rtc-extraction.md),
calendar ownership, board reconnection, invalid-month safety and verification.

T539 S5: [PIC boundary](architecture/t539-s5-pic-boundary.md) and
[extraction evidence](evidence/t539-s5-pic-extraction.md), single-controller
ownership, board cascade/source wiring and receiver verification.

T539 S6: [DMA first-service repair](evidence/t539-s6-dma-first-service.md),
direct phase-bypass finding, complete affected-family negative control and
receiver verification; an extraction prerequisite, not completed DMA migration.

S8 receiving evidence: [T43 quality-repair artifacts](evidence/m6-t43-s8-receiving-artifacts.md); rebuilt boolean-layout receivers and owner-approved 0/1-only INI correction.

T539 S9: [XT PPI/keyboard boundary](architecture/t539-s9-xt-boundary.md),
and [extraction evidence](evidence/t539-s9-xt-extraction.md),
chip/board ownership and refused-completion characterization before relocation.

T539 S15: [video boundary](architecture/t539-s15-video-extraction.md) and
[delivery evidence](evidence/t539-s15-video-extraction.md), sole chip ownership,
original-case migration, construction rollback and eight receiving artifacts.

| Current category | Owner | Purpose |
| --- | --- | --- |
| `architecture/` | Architecture owner | Supporting detailed rationale; each record explicitly states whether it is current or historical. |
| `architecture/specification-driven-l3-timing.md` | Architecture owner | Historical Core timing-plan rationale; current scope and timing classification are owned by the principal Architecture authority. |
| `architecture/vm-profile-resolution-design.md` | Architecture owner | Historical two-root profile-resolution design, superseded by the fixed-machine composition authority; retained to identify migration inputs. |
| `architecture/module-layout-detail.md` and `architecture/pc-at-profile.md` | Architecture owner | Retired M1--M5/T208 layout and profile records. They preserve migration evidence only; the principal design authorities and T533 history own current paths and construction. |
| `requirements/` | Product and profile owners | Supporting requirements; former DOS/NXVDM requirements are historical, not current product commitments. |
| `research/fixed-machine-selection.md` | Machine-selection owner | Historical candidate research, SoftPC INI inspection, composition observations and the later all-implemented-machine retention override. |
| `history/retired-machine-plans/` | Product governance owner | Archived proposals/debt with historical receivers and the later XT/AT/DeskPro/default retention override; not a current queue or task-history record. |
| `evidence/t594-s20-segment-range-research.md`, `evidence/t594-s20-segment-range-research.json`, `evidence/t594-s20-cleanup.json` | NXVM performance research owner | T594 S20 segment-range equivalence, rejected compiled candidates, no-PGO cycle evidence and unchanged sixteen artifacts. Retain with T594 history. |
| `evidence/` | Verification owner | Capability, verification, baseline, and fixture evidence. |
| `evidence/t537-s1-multi-app-consolidation.md` | Repository-consolidation owner | Merged NXVM/MyNES topology, CMake/tool provenance, artifact/ROM boundary, and validation record. |
| `evidence/t537-s2-post-consolidation-cleanup.md` | Repository-consolidation owner | Product-selectable CMake, namespaced tool-root repair, MyNES test-build separation, and product-local documentation closure record. |
| `evidence/t537-s3-independent-product-matrix.md` | Repository-consolidation owner | Live-reference, ownership, external-asset route and full x64/x86 product-matrix proof after consolidation. |
| `evidence/t537-s4-mynes-developer-audit.md` | Repository-consolidation owner | MyNES-only documentation, code, test, tooling, asset and CMake audit; x64/x86 route repair and proof. |
| `evidence/t537-s5-nxvm-developer-audit.md` | Repository-consolidation owner | NXVM-only documentation, code, test, tooling, BYOB asset and CMake-route audit; x64/x86 route proof and Shared transfer. |
| `evidence/t537-s6-shared-repository-boundary-audit.md` | Repository-consolidation owner | Shared six-component/configuration boundary audit; independent product presets, manifest repair and neutral shared-test proof. |
| `evidence/t535-s5-shared-test-aggregation.md` | Shared-test owner | Corrective T535 S5's suite-owned Lib/Common/x86 aggregate build targets, root dependency sweep, standalone-suite proof and final repository-only unit result. |
| `evidence/t532-s1-single-product-layout-ledger.md` | NXVM layout owner | T532 S1 freezes the complete App/Core source and test relocation/deletion map before the single-product structural move. |
| `evidence/t532-s2-single-product-layout-relocation.md` | NXVM layout owner | T532 S2 executes the frozen move/delete set, including the source-mirroring repository-only test tree, and records final path, build and static-gate proof. |
| `evidence/t532-s3-single-product-layout-closure.md` | NXVM layout owner | T532 S3 records the final App/Core test-owner mirror, no-former-root sweep, dual 0532 Release artifacts, and complete unit/integration/gate proof. |
| `evidence/t533-s1-fixed-machine-baseline-ledger.md` | Fixed-machine product owner | T533 S1 freezes the retained four-machine, CPU, asset, construction, build and test universe before the fixed-profile migration. |
| `evidence/t533-s2-devices-profiles-relocation.md` | Fixed-machine product owner | T533 S2 records the atomic Devices/Profiles source-and-test relocation, direct-reference sweep and no-behavior-change proof. |
| `evidence/t533-s3-profile-machine-plan.md` | Fixed-machine product owner | T533 S3 records the single Profile-owned board/firmware plan consumed by neutral Machine composition. |
| `evidence/t533-s4-fixed-profile-ini-cutover.md` | Fixed-machine product owner | T533 S4 records the four fixed product selections, sole INI route, path-resolution correction and real per-product boot dispositions. |
| `evidence/t533-s5-product-convergence-ledger.md` | Fixed-machine product owner | T533 S5 records four-product closure, Common-input/HDD integration repair, and sole artifact-path evidence. |
| `evidence/t534-app-core-code-quality-ledger.md` | App/Core quality owner | T534's current finite App/Core code-quality finding and disposition ledger; it records each repaired, retained or transferred mechanism through final re-audit. |
| `evidence/t534-s50-artifact-verification.md` | App/Core quality owner | T534 S50 records the current 0534 fixed-product x64/x86 artifact identities, PE/stripping inspection, hashes and full gate results. |
| `evidence/t534-s1-recorder-removal.md` | App/Core quality owner | T534 S1 records the complete unsupported App recorder deletion and its pending unit gate. |
| `evidence/t534-s2-presentation-single-path.md` | App/Core quality owner | T534 S2 records failure-atomic frame conversion and removal of the duplicate Core presentation route. |
| `evidence/td-s171-t533-architecture-documentation-audit.md` | Documentation governance owner | Td S171 reconciles live principal/supporting/proposal context with the completed T533 fixed-product, INI and sole-artifact baseline; it preserves rather than rewrites historical records. |
| `evidence/t526-s10-vm-machine-executor-migration.md` | VM machine owner | T526 S10 removes the VM composition executor, establishes one copied machine request/result boundary, and records the complete owner-path sweep and repository-only verification. |
| `evidence/t526-s11-session-control-convergence.md` | VM session owner | T526 S11 removes product control/provider forwarding, establishes the sole copied session fact reducer and presentation-plan route, and records its repository-only verification. |
| `evidence/t526-s12-presentation-leaf-convergence.md` | VM presentation owner | T526 S12 makes `vm/presentation` the sole shared-lib and Console-broker owner, consumes the one copied presentation plan, and removes the product presentation route. |
| `evidence/t527-s2-debug-interaction-inventory.md` | Shared Debug owner | T527 S2 moves x86 assembly/disassembly to the sole `common/xasm32` owner and freezes the future shared Debug/session/machine route without yet implementing those later components. |
| `evidence/t527-s3-common-session-cutover.md` | Shared session owner | T527 S3 deletes the old VM session FIFO/reducer and directly cuts NXVM over to the one neutral `common/session` owner through a stateless `vm/app` composition binding. |
| `evidence/t527-s4-common-machine-cutover.md` | Shared machine owner | T527 S4 deletes the former VM executor transport, establishes the one neutral `common/machine` safe-point FIFO and bounded paused-Debug lease route, and retains the old Debug parser only for its explicit S5 receiver. |
| `evidence/t527-s5-debug-migration-ledger.md` | Shared Debug owner | T527 S5 freezes the complete legacy Debug grammar, continuation, target, lifecycle, file and recorder route universe for direct common Debug migration. |
| `evidence/t527-s6-debug-source-preservation-correction.md` | Shared Debug owner | T527 S6 retains the table-driven Debug/xasm32 behavior, removes dead host-output residue, routes through sole public Lib storage/types vocabulary, and restores copied XSREG/XCREG detail. |
| `evidence/t527-s7-common-ui-cutover.md` | Shared UI owner | T527 S7 moves the sole generic Lib Console/Window and broker binding to `common/ui`, leaves NXVM policy/text at the product App owner, and deletes the VM presentation route. |
| `evidence/t527-s8-product-app-cutover.md` | NXVM product/app owner | Historical T527 S8 removes the standalone VM event layer, puts NXVM product policy in the retired product owner, and narrows the then-App root to composition and copied-fact adaptation. T531 S16 subsequently consolidates that policy into `vm/app`. |
| `evidence/t527-s9-reusable-common-closure.md` | T527 closure owner | T527 S9 independently verifies the complete Common corpus, neutral adapter configurations, sole lifecycle integration route, full gates and stripped dual-architecture artifacts. |
| `evidence/t528-s1-vm-machine-owner-ledger.md` | VM machine owner | T528 S1 exhaustively classifies every `src/vm/machine` production file against the existing Common/Lib owner, NXVM-local relocation and the later two-consumer Common executor receiver. |
| `evidence/t528-s2-product-boundary-cleanup.md` | VM machine / product owners | T528 S2 removes machine-adapter monitor printing and the stale Core-product corpus, retains one copied machine-information query, and records the executor transfer to T529. |
| `evidence/t528-s3-media-owner-relocation.md` | VM media / machine owners | T528 S3 moves the sole FDD/HDD Lib-storage and Core-media-provider implementation to `vm/media`, retains one registry-binding composition route, and removes the reverse owner dependency. |
| `evidence/t528-s4-provider-lifecycle-cleanup.md` | VM machine owner | T528 S4 deletes the empty provider-lifecycle facade and makes device composition the sole FDD/HDD initialize/reset/finalize owner without changing the Core/Common or executor boundary. |
| `evidence/t528-s5-profile-firmware-owner-disposition.md` | VM app / profile / machine owners | T528 S5 moves request-to-machine composition to `vm/app`, external PC/AT firmware mapping to the default-profile owner, and records why Model 40's state-coupled composition remains in `vm/machine`. |
| `evidence/t528-s6-vm-machine-owner-closure-audit.md` | VM machine owner | T528 S6 exhaustively reclassifies the post-S5 VM-machine corpus, removes the local execution-context forwarding facade and records the distinct NXVM bounded-quantum runner boundary. |
| `evidence/t528-s7-task-closure-attempt.md` | T528 closure owner | T528 S7 records dual stripped artifacts, unit/specialized/documentation proof and the explicit owner-approved closure exception for the three transferred Model-40/5170 boot-matrix failures. |
| `evidence/t529-s1-vm-machine-common-residual-ledger.md` | Common-machine audit owner | T529 S1 exhaustively classifies every remaining VM-machine responsibility against current Common and read-only SoftPC routes; it identifies no Common migration batch and one bounded local-dead-control cleanup receiver. |
| `evidence/t529-s2-dead-control-cleanup.md` | VM machine owner | T529 S2 removes the two S1-proven dead VM-control paths, preserves the live pause/completion route and records full unit, specialized-gate and dual-artifact proof. |
| `evidence/t530-s1-canonical-softpc-lib-refresh.md` | Shared-library owner | T530 S1 records the exact 93-file SoftPC library import, Common-only public-contract adaptation, non-Common ledger and current verification. |
| `evidence/t531-s27-six-package-x86-import.md` | Shared-corpus owner | T531 S27 records the six-tree SoftPC Lib/Common/x86 import, exact identity, NXVM consumer adaptation, verification and dual-release artifact evidence. |
| `evidence/t531-s28-canonical-six-package-refresh.md` | Shared-corpus owner | T531 S28 records the next frozen six-tree SoftPC Lib/Common/x86 refresh, exact identity, NXVM consumer adaptation, verification and dual-release artifact evidence. |
| `evidence/t531-s1-two-product-convergence-ledger.md` | Shared-product convergence owner | T531 S1 freezes the actual NXVM/SoftPC/Common universe, identifies the canonical-Lib prerequisite and assigns every shared-control, input, presentation and Debug gap to a bounded receiver. |
| `evidence/t531-s2-canonical-lib-refresh.md` | Shared-library owner | T531 S2 records the exact 93-file SoftPC `e140ec5` corpus replacement, public-contract sweep, source boundary and complete repository-only unit proof. |
| `evidence/t531-s6-common-input-failure-closure.md` | Common Session/UI owner | T531 S6 closes Common source-retirement, held-input, run-stamped input, queue-failure and copied UI/broker/component failure routes without native or product-side polling paths. |
| `evidence/t531-s7-common-debug-receiver-gap.md` | Common Debug/Machine owner | T531 S7 freezes the complete Common Debug operation universe, proves NXVM's real receiver and transfers SoftPC's missing paused-Debug adapter as one finite receiver rather than accepting a stub. |
| `evidence/t531-s8-nxvm-console-control-p1.md` | Shared Session/UI owner | T531 S8 P1 records NXVM's copied `console_control` configuration receiver, its Common-owned SoftPC-reference presentation matrix, and the remaining real SoftPC Debug-adapter prerequisite. |
| `evidence/t531-s8-common-debug-executor-contract.md` | Shared Machine/Debug owner | T531 S8 records the unchanged synchronous Common Debug adapter contract and SoftPC's required adapter-local CCPU-affinity relay. |
| `evidence/t531-s8-common-machine-readiness-wake.md` | Shared Machine owner | T531 S8 records the one empty-to-nonempty FIFO readiness wake required to bind Common Machine to NXVM's runner or SoftPC's existing CCPU executor without a second worker. |
| `evidence/t531-s8-closure.md` | T531 S8 closure owner | T531 S8 accepts NXVM's Common-owned `console_control` receiver, the optional existing-executor wake and the unchanged synchronous Debug boundary; it retains the real SoftPC CCPU-affine receiver as T531's next admitted boundary. |
| `evidence/t531-s16-app-consolidation.md` | NXVM App/shared-corpus owner | T531 S16 freezes the SoftPC four-tree corpus, consolidates NXVM product configuration, command policy, recording and composition into the one App root, and retains one public App-to-VM-machine creation route. |
| `evidence/t546-s17-gdtr-idtr-physical-table-route.md` | CPU repair owner | T546 S17 restores Intel 80386 physical GDTR/IDTR table cycles, retains logical LDT/TSS routes, and proves correct page-directory Accessed publication without a new CPU or board path. |
| `evidence/t531-s9-common-api-xasm32-cleanup.md` | Common cleanup owner | T531 S9 removes three audit-proven unused Common APIs and their fallback route, states binding/reducer contracts, repairs the finite XASM32 diagnostic/dispatch set, and records manifest, dual-build, unit and artifact proof. |
| `evidence/t531-s10-canonical-lib-refresh.md` | Shared-library owner | T531 S10 records the exact 93-file SoftPC `2ea35ce` Lib refresh, no-consumer-adaptation result, source boundary, full unit and dual-artifact proof. |
| `evidence/t531-s11-canonical-kvm-lib-refresh.md` | Shared-library owner | T531 S11 records the exact 94-file SoftPC `987d82e` KVM Lib refresh, removal of retired UI component spellings, direct consumer cutover, source boundary, full unit and dual-artifact proof. |
| `evidence/t531-s21-presentation-contract-corrective.md` | Shared presentation owner | T531 S21 records the Common monitor-arm, Win32 Console viewport and NXVM VADP text-cell-height corrections, their direct owner tests, and the pending exact SoftPC shared-corpus adoption. |
| `evidence/t516-s1-yaml-overlay-baseline.md` | Integration/boot-contract owner | T516 S1 freezes the five YAML-driven external boot inputs, removes copied-media request rewriting in favor of the VM-owned overlay, and records the initial 5170/DeskPro divergence. |
| `evidence/t516-s2-ibm5170-fdc-terminal-count.md` | Core FDC owner | T516 S2 records the Intel 8272A terminal-count repair, IBM 5170 cross-check and four-row external-YAML regression result. |
| `evidence/t516-s3-deskpro-kbc-post.md` | Core KBC / Model 40 owners | T516 S3 records the DeskPro ROM's single-BAT POST contract, its seed checksum repair, and cross-profile boot proof. |
| `evidence/t520-s1-session-lifecycle-ledger.md` | VM session composition owner | T520 S1 inventories the duplicated Model 40/generic lifecycle, moves shared resource lifetime to one VM owner, and retains only Model 40 board preparation. |
| `evidence/t521-s1-ibm5170-video-adapter-source-corpus.md` | IBM 5170 video-adapter admission owner | T521 S1's visually checked IBM 5170/CGA/EGA and later-VGA source corpus; it separates system BIOS, Option ROM and character-generator roles and rejects the repository CP437 bitmap as an unproven hardware asset. |
| `evidence/t521-s2-vadp-firmware-font-gap-map.md` | IBM 5170 video-adapter admission owner | T521 S2's complete VADP/firmware/font List 2: it identifies the renderer's CP437 file loader as the sole active duplicate guest-font route, deletes the dead profile INT 10 descriptor in S3, and retains one generic immutable option-ROM mechanism. |
| `evidence/t521-s3-vadp-character-generator-owner-path.md` | IBM 5170 video-adapter admission owner | T521 S3's owner-authorized external MDA/EGA asset records and the sole VADP text-generator route; the renderer has no font file loader or independent glyph source. |
| `evidence/t521-s4-external-video-asset-closure.md` | IBM 5170 video-adapter admission owner | T521 S4's finite YAML/manifest matrix, external asset dispositions, full gates and dual 0521 artifact identity. |
| `evidence/t522-s1-shared-library-migration-ledger.md` | Shared-library owner | T522 S1's complete owner-authorized staged-library inventory, NXVM candidate dispositions, independent-component boundary, and S2-only UX split admission. |
| `evidence/t522-s2-ux-library-extraction.md` | Shared-library owner | T522 S2's public UX contracts, native Win32/Linux split, sole copied-frame mailbox, provenance manifest and non-cutover verification result. |
| `evidence/t522-s3-nonux-capability-admission-ledger.md` | Shared-library owner | T522 S3's finite admission ledger for non-UX candidates; it records why no host, session, storage or observability root may be fabricated from current Core/VM mechanisms. |
| `evidence/t522-s4-ux-cutover-map.md` | Shared-library owner | T522 S4's explicit old-to-new UX route map: VM remains the Core-frame conversion and guest-ingress owner while shared UX becomes the sole native presenter. |
| `evidence/t523-s3-ux-value-contract.md` | Shared-library owner | T523 S3's copied frame/input/action/capture contract, explicit router boundary and repository-only verification. |
| `evidence/t523-s4-independent-host-session-storage.md` | Shared-library owner | T523 S4's host event/task, opaque lifecycle, storage-mode and one-mailbox-stop-wake ownership ledger. |
| `evidence/t523-s5-neutral-consumer-and-route-ledger.md` | Shared-library owner | T523 S5's source-identical neutral consumer proof, NXVM generic-route disposition and bounded SoftPC binding handoff. |
| `evidence/t523-s6-file-mechanics-owner-ledger.md` | Shared-library owner | T523 S6's sole generic file-mechanics owner, caller migration and retained VM semantics. |
| `evidence/t523-s7-vm-win32-keyboard-owner-ledger.md` | Shared UX / VM input owners | T523 S7's sole native keyboard-layout normalizer and retained VM-to-Core input-value boundary. |
| `evidence/t523-s8-core-guest-boundary-owner-ledger.md` | Core guest-boundary owner | T523 S8's semantic Core guest-input, frame and copied-publication paths, distinct from native `lib/ux` presentation. |
| `evidence/t523-s9-host-clock-owner-ledger.md` | Shared host-clock owner | T523 S9's sole generic monotonic counter, retained VM pacing policy and Core-progress boundary. |
| `evidence/t523-s10-closure-audit.md` | T523 closure | T523's complete four-surface owner replacement and unit/integration closure record. |
| `evidence/t524-s1-shared-library-readiness-audit.md` | Shared-library owner | T524 S1's complete 61-file corpus, public-contract and neutral-consumer audit; it records P0 manifest omissions and the bounded S2--S8 receivers. |
| `evidence/t524-s3-ux-neutral-contract.md` | Shared-library owner | T524 S3's neutral copied-frame/input/action/mailbox contract, sole NXVM protocol mapping, consumer proof and root-local vocabulary sweep. |
| `evidence/t524-s4-host-contract.md` | Shared-library owner | T524 S4's neutral host event/task/wait contract, Windows/Linux parity model and host-root verification. |
| `evidence/t524-s5-session-disposition.md` | Shared-library owner | T524 S5's sole shared lifecycle-state disposition, removal of the NXVM-only executor facade and product-owned execution boundary proof. |
| `evidence/t524-s6-storage-lease-contract.md` | Shared-library owner | T524 S6's neutral byte-image lease, replacement, persistence and sole FDD/HDD swap-route proof. |
| `evidence/t524-s7-observability-disposition.md` | Shared-library owner | T524 S7's retained copied-outcome contract, consumer sweep and no-diagnostic-expansion disposition. |
| `evidence/t524-s8-portable-closure-audit.md` | Shared-library owner | T524 S8's whole-corpus portable-closure audit, including the current external integration gate blocker. |
| `evidence/t524-s9-model40-clean-integration-replay.md` | Shared-library owner | T524 S9's clean Model-40 replay: no owner defect, complete unit/integration green, and no compatibility-path addition. |
| `evidence/t524-s10-file-backed-storage.md` | Shared-library owner | T524 S10's neutral direct/readonly/sparse-overlay medium contract, FDD/HDD owner sweep and focused proof. |
| `evidence/t524-s11-lifecycle-neutrality.md` | Shared-library owner | T524 S11's removal of shared step/reason/flip/fault policy and the sole NXVM debugger-control route. |
| `evidence/t524-s12-storage-api-surface.md` | Shared-library owner | T524 S12's dead storage API removal, retained immediate Direct persistence and FDD/HDD eject-discard route. |
| `evidence/t524-s13-ux-owner-lifecycle.md` | Shared-library owner | T524 S13's single active Console/window surface and lease, native-lifecycle cleanup and cross-platform mailbox closure. |
| `evidence/t514-s1-win32-keyboard-ingress-ledger.md` | Core platform / VM input owners | T514 S1's Console, Window and RDP character-input ledger and one-normalizer boundary. |
| `evidence/t514-s2-win32-keyboard-normalizer.md` | Core platform / VM input owners | T514 S2's one Win32 character/virtual-key recovery path and unit proof. |
| `evidence/t514-s3-win32-keyboard-regression-matrix.md` | Core platform / VM input owners | T514 S3's complete owner-local Win32 keyboard packet regression matrix. |
| `evidence/t514-s4-win32-rdp-frontend-closure.md` | Core platform / VM input owners | T514 S4's real RDP observation, task gates and 0514 artifact closure. |
| `evidence/t503-s1-controller-signal-chain-ledger.md` | Core route owner | T503 S1's finite controller-to-consumer route/state matrix, current sole-owner trace, and S2--S5 repair partition. |
| `evidence/t503-s2-clock-route-reconciliation.md` | Core route owner | T503 S2's PIT/PIC/refresh/HLT route reconciliation, focused proof and no-duplicate-path disposition. |
| `evidence/t503-s3-pic-cpu-direct-audit.md` | Core PIC owner | T503 S3's fresh 8259A-to-CPU manual, code and external-reference reconciliation; it records the complete route matrix and any retained timing boundary. |
| `evidence/t503-s4-pit-consumer-direct-audit.md` | Core PIT owner | T503 S4's direct Intel/IBM/D3PE PIT-to-IRQ0, refresh, speaker and D4 consumer audit; it records the one Gate/OUT repair and complete focused proof. |
| `evidence/t503-s5-dma-provider-direct-audit.md` | Core DMA owner | T503 S5's direct Intel/IBM/selected-external 8237A-to-provider audit; it records the removed cascade-state mirror, selected provider routes and focused proof. |
| `evidence/t503-s6-fdc-firmware-route-audit.md` | Core FDC owner | T503 S6's direct NEC/IBM and selected-external FDC-to-DMA2/PIC/firmware audit; it reconciles reset-report cardinality without a profile or firmware side path. |
| `evidence/t503-s7-hdc-firmware-route-audit.md` | Core HDC owner | T503 S7's direct IBM/ATA and selected-external HDC-to-media/DMA/PIC/firmware audit; it repairs the Xebec mask-gated DMA3/IRQ5 completion route without a second controller state. |
| `evidence/t503-s8-rtc-firmware-route-audit.md` | Core RTC owner | T503 S8's direct MC146818A/IBM and selected-external RTC-to-PIC/NMI/firmware audit; it repairs the missing AIE alarm-deadline route without a second calendar or scheduler. |
| `evidence/t503-s9-kbc-xt-firmware-route-audit.md` | Core KBC/XT keyboard owners | T503 S9's direct Intel/IBM and selected-external 8042/PPI/keyboard audit; it repairs BAT-to-serial deadline consumption without an XT/AT alias, second FIFO, or second scheduler. |
| `evidence/t507-s7-kbc-xt-keyboard-reaudit.md` | Core KBC/XT keyboard owners | T507 S7's fresh rendered Intel/IBM, current-owner and external-reference reconciliation; it removes the false 5170 AUX/IRQ12 profile route while retaining one KBC owner and the separate XT PPI/keyboard path. |
| `evidence/t507-s8-fdc-8272a-reaudit.md` | Core Intel 8272A FDC owner | T507 S8's rendered Intel 8272A re-audit, external-reference comparison, exact FM/MFM byte-service correction, and declared logical-media timing boundary. |
| `evidence/t507-s9-vadp-cga-ega-reaudit.md` | Core VADP owner | T507 S9's rendered IBM CGA/EGA re-audit, local-reference comparison, Attribute output-gate repair, and copied-presentation boundary proof. |
| `evidence/t507-s10-hdc-personality-reaudit.md` | Core HDC owner | T507 S10's selected ATA, WD1003, Compaq/WD and Xebec owner-route re-audit, including its common unsourced-service L1 boundary. |
| `evidence/t507-s11-model40-d4-reaudit.md` | Model-40 D4 board owner | T507 S11's D4 refresh-hold source, owner and scheduler re-audit, retaining the explicit no-duration boundary. |
| `evidence/t507-s12-core-scheduler-composition.md` | Core scheduler owner | T507 S12's earliest-deadline, immediate and bounded-L1 composition repair with its Core/VM boundary proof. |
| `evidence/t507-s13-product-performance-closure.md` | Product/release owner | T507 S13's Standard/Turbo one-path proof, unit/integration host-cost results and stripped Release 0507 artifact record. |
| `evidence/t507-s14-l2-deadline-correction.md` | Core scheduler owner | Corrective T507 S14's source/reference matrix for DMA, FDC, HDC and D4 deadline correction, including its L2 boundary. |
| `evidence/t508-s1-timing-input-qualification-ledger.md` | Core/profile timing owners | T508 S1's finite copied-input universe, source-grade dispositions, and source-neutral HDC input repair boundary. |
| `evidence/t508-s3-unqualified-axis-disposition.md` | Core/profile timing owners | T508 S3's ATA and Model-40 source/reference decision: no generic service constant or CPU-cycle axis is invented. |
| `evidence/t508-s4-product-qualification-closure.md` | Core/profile timing owners | T508 S4's four-profile DMA-deadline matrix, complete product gates, stripped Release 0508 result, and retained unqualified boundaries. |
| `evidence/t509-s1-session-deadline-consumer-ledger.md` | VM session-runner owner | T509 S1's complete session-backed runner audit, repaired deadline consumers, and explicit HLT/non-continuation dispositions. |
| `evidence/t510-s1-hdc-personality-function-timing-list-1.md` | Core HDC owner | T510 S1's four-personality source-qualified function/timing List 1, distinguishing Manual-L3 host contracts from controller-specific Other-L2 service models. |
| `evidence/t510-s1-hdc-personality-current-gap-list-2.md` | Core HDC owner | T510 S1's matching owner-path List 2 and the one HDC deadline batch: separate task-file phases, deferred Xebec completion and no false Compaq duration. |
| `evidence/t510-s2-hdc-personality-deadline-implementation.md` | Core HDC owner | T510 S2's owner-local deadline implementation: per-transition task-file values, deferred Xebec DCB completion and explicit Model-40 zero-duration boundary. |
| `evidence/t510-s3-hdc-personality-closure-audit.md` | Verification owner | T510 S3's pre-Setup gate result, superseded for closure by the subsequent actual Setup-entry checkpoint. |
| `evidence/t510-s3-ata-pio-setup-regression-repair.md` | Core HDC/firmware owners | T510 S3's 0508 ATA PIO regression root cause, multi-sector firmware repair, two-sector proof and actual Setup-entry checkpoint. |
| `evidence/t511-s1-controller-phase-consumer-inventory.md` | Controller owners | T511 S1's finite all-controller inventory for repeated ready/DRQ/result transitions and their sole consumers. |
| `evidence/t511-s2-pic-phase-consumer-audit.md` | PIC owner | T511 S2's manual-led PIC acknowledgement/IRR/ISR consumer audit; no ATA-style repeated-phase consumer exists. |
| `evidence/t511-s3-dma-phase-consumer-audit.md` | DMA owner | T511 S3's manual-led DMA/FDC/Xebec request, grant, terminal and block-consumer audit; no stale ready observation exists. |
| `evidence/t511-s4-pit-phase-consumer-audit.md` | PIT owner | T511 S4's manual-led PIT counter/output, IRQ0, refresh and speaker consumer audit; no stale transition observation exists. |
| `evidence/t511-s5-rtc-phase-consumer-audit.md` | RTC owner | T511 S5's manual-led RTC update/periodic/alarm, Register-C and IRQ8 consumer audit; no stale event observation exists. |
| `evidence/t511-s6-kbc-phase-consumer-audit.md` | KBC owner | T511 S6's manual-led KBC response/FIFO/serial/typematic and IRQ consumer audit; no stale output-buffer observation exists. |
| `evidence/t511-s7-xt-keyboard-ppi-phase-consumer-audit.md` | XT keyboard/PPI owner | T511 S7's IBM-led XT serial, reset/BAT, PPI acknowledgement and IRQ1 consumer audit; no stale transition observation exists. |
| `evidence/t511-s8-fdc-phase-consumer-audit.md` | 8272A FDC owner | T511 S8's manual-led command, DRQ/DMA, non-DMA, result/IRQ6 and reset-consumer audit; no stale transition observation exists. |
| `evidence/t511-s9-hdc-personality-phase-consumer-audit.md` | HDC owner | T511 S9's four-personality PIO/DMA/result/IRQ consumer audit; the sole ATA hit remains the already repaired firmware boundary. |
| `evidence/t511-s10-vadp-phase-consumer-audit.md` | VADP owner | T511 S10's CGA/EGA port/VRAM/snapshot/presentation-consumer audit; no stale frame or parallel video state exists. |
| `evidence/t511-s11-d4-phase-consumer-audit.md` | Model-40 D4 route | T511 S11's PIT-refresh/hold/DMA/transaction consumer audit; no stale board assertion exists. |
| `evidence/t511-s12-global-phase-consumer-closure.md` | Whole controller sweep | T511's complete no-tail audit, all-gate result and stripped Release 0511 artifact record. |
| `evidence/t512-s1-five-cpu-source-cross-validation.md` | CPU conformance owner | T512 S1's manual-first five-CPU source corpus, scan/OCR qualification, external-model cross-validation boundary, and corrected 80286 Appendix-B `Clocks` locator. |
| `evidence/t512-s2-five-cpu-function-state-timing-list-1.md` | CPU conformance owner | T512 S2's finite five-CPU List 1: decoder universe, manual form/state/delivery matrix, and corrected 80286 Manual-L3-candidate timing boundary. |
| `evidence/t512-s3-five-cpu-current-code-gap-list-2.md` | CPU conformance owner | T512 S3's complete List-1-to-Core owner map, bounded shared FLAGS conflict, 80286 timing-locator correction, and per-profile repair partition. |
| `evidence/t512-s4-shared-flags-image-repair.md` | CPU conformance owner | T512 S4's Manual-L3 80386 real/V86 FLAGS-image repair, sole Core owner, test-oracle sweep and distinct 32-bit-path boundary. |
| `evidence/t512-s5-8086-8088-current-owner-audit.md` | CPU conformance owner | T512 S5's manual-first 8086/8088 sole-owner audit and one table-driven complete-retirement verification receiver. |
| `evidence/t513-s1-profile-cpu-floppy-list-1.md` | Integration-matrix owner | T513 S1's finite 20-row supported profile/CPU/FDD boot universe, construction rejections, source owners and external-input boundary. |
| `evidence/t513-s1-profile-cpu-floppy-list-2.md` | Integration-matrix owner | T513 S1's matching existing-test inventory and all-row receiver map, including the Model-40 silent-format-selection repair. |
| `evidence/t513-s2-matrix-runner-consolidation.md` | Integration-matrix owner | T513 S2's one normal external-asset matrix-runner contract, input availability disposition and retained diagnostic-probe boundary. |
| `evidence/t513-s4-matrix-execution-and-model40-repair.md` | Integration-matrix owner | T513 S4's complete external matrix replay, Model 40 profile-seed and WD1003 owner corrections, and full gate result. |
| `evidence/t513-s5-closure-audit.md` | Verification owner | T513's complete matrix closure audit, retained sole-owner paths, line accounting, all-gate result and stripped Release 0513 artifact. |
| `evidence/td-s157-d4-candidate-reconciliation.md` | Governance owner | Td S157 reconciles the obsolete D4 refresh-hold candidate with T419 and T507 S14 closure evidence; physical D4 timing remains separately deferred. |
| `evidence/td-s156-output-yaml-preservation.md` | Output boundary | Td S156 removes Release-build YAML copying so `build/output` configuration remains user-managed. |
| `evidence/t503-s10-vadp-presentation-route-audit.md` | Core VADP owner | T503 S10's direct IBM/video-model reconciliation; it repairs selected CGA RGBI and EGA display-disable snapshot publication in the one VADP-to-copied-presentation route. |
| `evidence/t503-s11-cross-profile-closure.md` | Core route owner | T503 S11's four-profile controller-route matrix, complete unit/integration proof, corrected Release artifact and T-level route closure. |
| `evidence/t504-s1-l1-no-deadline-inventory.md` | Core scheduler owner | T504 S1's finite blocked/no-deadline owner inventory, its normal wake/lifecycle paths, and the L1 versus already-due/deadline disposition for the Turbo compatibility receiver. |
| `evidence/t504-s2-copied-time-progress-disposition.md` | Core scheduler owner | T504 S2's value-only Core time-progress disposition, its strict source/immediate/L1 precedence, and its unchanged VM consumer boundary. |
| `evidence/t500-s2-test-audit.md` | Verification owner | T500 S2's complete configured-test and test-target classification, resource findings and explicit non-registration dispositions; its generated inventory retains no owner-managed asset path. |
| `evidence/t500-s3-component-test-architecture.md` | Verification owner | T500 S3's one-tree component/route architecture and finite migration/resource decisions consuming the S2 test inventory. |
| `evidence/t500-s7-test-corpus-disposition.md` | Verification owner | T500 S7's complete disposition of the task's finite unregistered test targets and shared EGA scenarios; CMake remains the sole route registry. |
| `evidence/t487-s1-5160-original-source-ledger.md` | Core board/timing owner | T487 S1's visually verified IBM 5160 publication ledger, OCR boundary and finite board-source basis for the complete List 1. |
| `evidence/t487-s2-5160-board-function-timing-list-1.md` | Core board/timing owner | T487 S2's complete IBM 5160 board-only function/timing List 1, with each manual fact separated from chip-local and host-time boundaries. |
| `evidence/t487-s3-5160-board-current-code-gap-list-2.md` | Core board/timing owner | T487 S3's complete board List-2 owner/path audit and one coherent Core/XT-board implementation boundary. |
| `evidence/t487-s4-5160-board-one-owner-reconciliation.md` | Core board/timing owner | T487 S4's source/references reconciliation that retains the single Intel clock-total owner and explicitly rejects additive board-cycle timing. |
| `evidence/t487-s5-5160-board-closure-audit.md` | Closure audit | T487's complete board-source/List-1/List-2/one-owner closure, retained L2 boundaries and no-code simplification result. |
| `evidence/t488-s1-8259a-original-source-ledger.md` | Core PIC owner | T488 S1's visually verified Intel 8259A and IBM 5160 source corpus, OCR boundary and finite PIC List-1 basis. |
| `evidence/t488-s2-8259a-function-timing-list-1.md` | Core PIC owner | T488 S2's complete Intel 8259A plus single-PIC IBM XT function/timing List 1 and explicit L2/L4 boundaries. |
| `evidence/t488-s3-8259a-current-code-gap-list-2.md` | Core PIC owner | T488 S3's complete PIC/XT owner-path audit; the implementation batch is correctly empty. |
| `evidence/t488-s4-8259a-one-owner-reconciliation.md` | Core PIC owner | T488 S4's complete 21-row PIC/XT ownership, port-topology and focused-proof reconciliation; no implementation batch exists. |
| `evidence/t488-s5-8259a-closure-audit.md` | Closure audit | T488's complete source/List-1/List-2/one-owner PIC closure and explicit L2/L4 timing boundary. |
| `evidence/t489-s1-8237a-original-source-ledger.md` | Core DMA owner | T489 S1's visually checked Intel 8237A and IBM 5160 source corpus, scan boundary and finite DMA List-1 basis. |
| `evidence/t489-s2-8237a-function-timing-list-1.md` | Core DMA owner | T489 S2's complete selected 8237A/XT function and timing List 1, with L2/L4 boundaries. |
| `evidence/t489-s3-8237a-current-code-gap-list-2.md` | Core DMA owner | T489 S3's complete DMA/XT owner-path audit and one-item coherent implementation batch. |
| `evidence/t489-s4-xt-dma-page-port-closure.md` | Core DMA owner | T489 S4's single-DMA page-port closure, correct reset-test lifecycle and focused regression proof. |
| `evidence/t489-s5-8237a-closure-audit.md` | Core DMA owner | T489's complete independent-unit closure: one batch, one owner, retained physical-axis transfer and next-unit admission constraint. |
| `evidence/t490-s1-8253-original-source-ledger.md` | Core PIT owner | T490 S1's visually checked Intel 8253-5 and IBM 5160 source corpus, including the 8254-superset exclusion and finite List-1 basis. |
| `evidence/t490-s2-8253-function-timing-list-1.md` | Core PIT owner | T490 S2's complete Intel 8253/IBM XT function and timing List 1, including explicit L1/L2/L4 boundaries. |
| `evidence/t490-s3-8253-current-code-gap-list-2.md` | Core PIT owner | T490 S3's complete List-2 audit: one Core PIT owner/port route, the finite 8253-versus-8254 personality batch, and retained XT board-axis receivers. |
| `evidence/t490-s4-8253-personality-implementation.md` | Core PIT owner | T490 S4's sole-owner 8253 personality implementation, focused proof, code-size result and the prior current-gate diagnosis. |
| `evidence/t490-s5-retirement-observation-gate-correction.md` | Core CPU timing/retirement owner | T490 S5's bounded correction of the no-prefix retirement-observation test oracle, its owner-path sweep and full-gate proof. |
| `evidence/t490-s6-8253-closure-audit.md` | Core PIT owner | T490 S6's complete 8253 unit-chain review, full-gate result and stripped Release 0490 artifact proof. |
| `evidence/t491-s1-8255-original-source-ledger.md` | Core PPI/NMI owner | T491 S1's visual Intel 8255A-5 and IBM 5160 primary-source ledger, including the no-8042 boundary. |
| `evidence/t491-s2-8255-function-timing-list-1.md` | Core PPI/NMI owner | T491 S2's complete selected 8255A/IBM XT function and timing List 1 with explicit chip/board and L-level boundaries. |
| `evidence/t491-s3-8255-current-code-gap-list-2.md` | Core PPI/NMI owner | T491 S3's complete List-2 mapping and sole finite XT PPI-to-existing-speaker-owner gap batch. |
| `evidence/t491-s4-8255-speaker-implementation.md` | Core PPI/board owners | T491 S4's single PB0/PB1 publication into the existing PIT2/speaker consumer and focused proof. |
| `evidence/t491-s5-8255-closure-audit.md` | Closure audit | T491's complete IBM 5160 8255/PPI/key/NMI source/List-1/List-2/sole-owner closure, retained L0/L1/L4 boundaries and stripped 0491 artifact. |
| `evidence/t492-s1-8272a-original-source-ledger.md` | Core FDC/media owner | T492 S1's visually checked NEC uPD765A/B and IBM 5160 source ledger, including OCR and command-revision boundaries. |
| `evidence/t492-s2-8272a-function-timing-list-1.md` | Core FDC/media owner | T492 S2's selected uPD765-compatible/IBM 5160 FDC-media function/timing List 1, refined to 30 rows by T492 S3 source review. |
| `evidence/t492-s3-8272a-current-code-gap-list-2.md` | Core FDC/media owner | T492 S3's 30-row owner/path audit, source-backed SRT refinement and coherent FDC/media implementation batch. |
| `evidence/t492-s4-8272a-reset-timing-implementation.md` | Core FDC/media owner | T492 S4's ready-conditioned reset and copied timing conversion implementation, explicit L2 fallback and focused proof. |
| `evidence/t492-s5-8272a-closure-audit.md` | Closure audit | T492's complete IBM 5160 8272A/logical-media source/List-1/List-2/owner closure, retained L2/L3 boundaries, 300/300 serial gate and stripped 0492 artifact. |
| `evidence/t493-s1-cga-original-source-ledger.md` | VADP/CGA owner | T493 S1's visually checked IBM 5160 and Color/Graphics Monitor Adapter primary-source ledger and OCR boundary. |
| `evidence/t493-s2-cga-function-timing-list-1.md` | VADP/CGA owner | T493 S2's complete selected IBM 5160 CGA function/timing List 1, including all 6845 registers, ports, aperture, text/graphics formats and explicit physical-time boundaries. |
| `evidence/t493-s3-cga-current-code-gap-list-2.md` | VADP/CGA owner | T493 S3's complete 33-row List 2 map from the IBM CGA ledger to VADP/Core/VM owners, with its exhaustive two-item immediate-repair batch. |
| `evidence/t493-s4-cga-immediate-repair.md` | VADP/CGA owner | T493 S4's immediate sole-owner correction of the generic CGA light-pen latch/status and 640x200 binary palette, including focused and cross-personality proof. |
| `evidence/t493-s5-cga-closure-audit.md` | Closure audit | T493's complete IBM 5160 CGA source/List-1/List-2/immediate-repair closure, 300/300 gate and stripped Release 0493 artifact. |
| `evidence/t494-s1-xebec-original-source-ledger.md` | Core HDC/media owner | T494 S1's visually checked IBM 6139790 Xebec source ledger, scan/OCR boundary and finite List-1 source basis. |
| `evidence/t494-s2-xebec-function-timing-list-1.md` | Core HDC/media owner | T494 S2's complete IBM Xebec function/timing List 1, bounded Other-L3 reconciliation and explicit physical/undocumented exclusions. |
| `evidence/t494-s3-xebec-current-code-gap-list-2.md` | Core HDC/media owner | T494 S3's complete Xebec List-2 owner audit and its one owner-local Read block-count repair batch. |
| `evidence/t494-s4-xebec-read-block-count-repair.md` | Core HDC/media owner | T494 S4's existing-owner Xebec Read block-count correction, focused two-sector proof and retained boundaries. |
| `evidence/t494-s5-xebec-closure-audit.md` | Closure audit | T494's complete IBM 5160 Xebec source/List-1/List-2 and owner-path reconciliation, gate repairs, full-gate proof and stripped 0494 artifact. |
| `evidence/t495-s1-xt-model-closure-ledger.md` | XT model audit owner | T495's finite 5160-268 model-level M1--M12 convergence ledger, including each sole route, timing boundary and decision predicate. |
| `evidence/t495-s2-xt-final-model-decision.md` | XT model audit owner | T495's cross-device proof and bounded 5160-268 model-ready decision: selected logical L3/L2 relations are ready while physical-axis claims remain explicitly excluded. |
| `evidence/t495-s4-xt-keyboard-bat-reconciliation.md` | Withdrawn XT keyboard diagnostic | T495 S4's diagnostic showing why reset/BAT cannot be assigned to the completed PPI owner; transfers the complete device audit to T496. |
| `evidence/t496-s1-xt-keyboard-original-source-ledger.md` | XT keyboard source owner | T496 S1's rendered IBM 5160 keyboard source ledger and bounded external corroboration. |
| `evidence/t496-s1-xt-keyboard-function-timing-list-1.md` | XT keyboard source owner | T496 S1's complete source-qualified XT keyboard function/timing List 1. |
| `evidence/t496-s1-xt-keyboard-current-code-gap-list-2.md` | XT keyboard source owner | T496 S1's complete XT keyboard List 2, mapping every List-1 row to its current owner or implementation gap. |
| `evidence/t496-s2-xt-keyboard-owner-implementation.md` | XT keyboard owner | T496 S2's one-owner keyboard/FIFO/serial/BAT implementation and focused proof. |
| `evidence/t496-s3-xt-byob-run-budget-diagnostic.md` | XT startup diagnostic | T496 S3's bounded external XT probe result, limited to the Core run-return owner boundary. |
| `evidence/t496-s5-xt-startup-owner-classification.md` | XT startup diagnostic | T496 S5's host-waited Turbo result; existing observations do not identify one finite repair owner batch. |
| `evidence/t496-s6-xt-boot-convergence-ledger.md` | XT startup verification owner | T496 S6's eight-batch IBM 5160 DOS-startup universe, source hierarchy, repair order and B3+B8 first owner batch. |
| `evidence/t496-s8-fdc-result-irq-release.md` | XT FDC completion owner | T496 S8's source-qualified normal-result IRQ release, focused proof and selected DOS terminal replay. |
| `evidence/t497-s1-ibm5170-floppy-source-ledger.md` | IBM 5170 floppy source owner | T497 S1's primary-source drive/media facts, bounded external corroboration and current-owner gap. |
| `evidence/t497-s2-ibm5170-floppy-list-1.md` | IBM 5170 floppy source owner | T497 S2's complete original-5170 drive, CMOS and compatible-media List 1. |
| `evidence/t497-s3-ibm5170-floppy-list-2.md` | IBM 5170 floppy source owner | T497 S3's current-owner gap list and one-path correction batch. |
| `evidence/t497-s4-ibm5170-floppy-implementation.md` | IBM 5170 floppy owner | T497 S4 corrects the Model-339 factory 1.2-MB drive contract and proves native/compatible/rejected session selection. |
| `evidence/t497-s5-ibm5170-byob-media.md` | IBM 5170 BYOB owner | T497 S5 records Model-339 and Default-AT semantic media replays and the sole absent-monochrome-aperture repair. |
| `evidence/t498-s1-supported-media-matrix.md` | Four-profile media owner | T498 S1 freezes each admitted profile/CPU/floppy row, present semantic terminal and external-input gap. |
| `evidence/t498-s2-release-byob-replay.md` | Four-profile media owner | T498 S2 records seven semantic Release terminals, one named external-input gap, the shared unavailable-display observation repair, and the complete Model-40 startup receiver. |
| `evidence/t498-s3-model40-startup-chain-ledger.md` | Four-profile media owner | T498 S3 maps the external-ROM Model-40 startup chain to sole owners, selects the firmware-to-board progression receiver, and keeps the uncommitted reset-ROM construction batch separate from T498. |
| `evidence/t498-s4-reset-rom-build-closure.md` | Four-profile media owner | T498 S4 separates and proves the reset-ROM/PC-AT topology prerequisite from a clean source tree, retaining every unrelated candidate edit for its proper receiver. |
| `evidence/t498-s5-release-turbo-matrix-replay.md` | Four-profile media owner | T498 S5 records current semantic Release Turbo terminals and the sole Model-40 scheduler transfer. |
| `evidence/t498-s5-80286-boot-predecessor-ledger.md` | Four-profile media owner | T498 S5 distinguishes the selected 80286 1.2-MB input component from Core/FDD failure. |
| `evidence/t498-s5-80386-mov-sreg-regression.md` | Four-profile media owner | T498 S5 records directed 80386 `8C`/`8E` result closure. |
| `evidence/t486-s1-8088-original-source-ledger.md` | Core CPU timing owner | T486 S1's visually verified Intel 1981 source corpus, scan/OCR boundary and finite Table-2-21 basis for the following complete List-1 ledger. |
| `evidence/t486-s2-8088-function-timing-list-1.md` | Core CPU timing owner | T486 S2's finite 8088 Table-2-21 function/timing List 1, including all mnemonic groups, prefix entries, explicit non-instruction entries and manual timing boundaries. |
| `evidence/t486-s3-8088-current-code-gap-list-2.md` | Core CPU timing owner | T486 S3's complete List-1-to-code-owner ledger, current 8088 timing dispositions and one-owner implementation boundary. |
| `evidence/t486-s4-8088-one-owner-implementation.md` | Core CPU timing owner | T486 S4's complete one-owner implementation, retained source-unallocated boundaries and focused/full-gate proof. |
| `evidence/t486-s5-8088-closure-audit.md` | Core CPU timing owner | T486 S5's per-row closure matrix, single-owner sweep and explicit residual receivers. |
| `evidence/td-s153-unit-task-queue-hardening.md` | Governance owner | Td S153's active/queued hardware-unit review, four-stage admission matrix and aggregate-audit boundary. |
| `evidence/td-s125-manual-architecture-coding-audit.md` | Governance owner | Td S125's manual source, test, build, and authority disposition matrix; it records review evidence and deferred repairs without changing an architecture or coding authority. |
| `evidence/td-s126-second-pass-audit.md` | Governance owner | Active Td S126 second-pass evidence for Core collaborator contracts and remaining VM/VDM owner paths; it records review facts and deferred repairs without changing an architecture or coding authority. |
| `evidence/td-s127-third-pass-audit.md` | Governance owner | Closed Td S127 third-pass evidence for CMake ownership/portability, product-command authority, and Core/VM test boundaries; it records review facts and deferred repairs without changing an architecture or coding authority. |
| `evidence/td-s128-fourth-pass-audit.md` | Governance owner | Closed Td S128 fourth-pass evidence for VM composition, profile, product, and public-contract implementation paths; it records review facts and deferred repairs without changing an architecture or coding authority. |
| `evidence/td-s129-fifth-pass-audit.md` | Governance owner | Closed Td S129 fifth-pass evidence for Core product-session/debug/utilities and machine-subsystem public contracts; it records review facts and deferred repairs without changing an architecture or coding authority. |
| `evidence/td-s130-sixth-pass-audit.md` | Governance owner | Closed Td S130 sixth-pass evidence for selected VM-to-Core private machine-header dependencies; it records the bounded keyboard scan-set contract gap and unused include residues without changing an architecture or coding authority. |
| `evidence/td-s132-8086-derived-result-reconciliation.md` | Governance owner | Td S132 records why the generated T435 S5 8086 result artifact was republished after Core-private form-ID evolution, including reproduction and zero non-form-ID-difference proof; no timing behavior changes. |
| `evidence/t441-s1-vm-media-persistence-failure-hygiene.md` | VM media owner | T441 S1 records the sole save owner, complete FDD/HDD caller sweep, paired failure cleanup proof, current artifact and retained host-rename boundary. |
| `evidence/t447-s4-file-resource-boundary.md` | Verification owner | T447 S4 records the sole Core synchronous file owner, every migrated VM consumer, deleted backing-resource/test exception, and full gate proof. |
| `evidence/t447-s10-core-machine-coordinator.md` | Verification owner | T447 S10 records the Core machine coordinator mechanism inventory, owner-local decomposition, rollback preservation, and verification evidence. |
| `evidence/t447-s11-independent-closure-audit.md` | Closure audit | T447 S11 reconciles the finite Td S125--S130/T446 ledger against accepted code, guards, evidence and the current artifact without making a whole-repository completion claim. |
| `evidence/td-s135-t447-closure-reconciliation.md` | Governance owner | Td S135 removes two unnecessary VM-to-Core implementation includes and completes T447's status, retained-proposal and history migration. |
| `evidence/td-s136-t447-compile-verification.md` | Governance owner | Td S136 records the successful clean full WinLibs UCRT compilation of the Td S135 revision and supersedes its temporary compiler-environment limitation. |
| `evidence/td-s137-core-transaction-proposal-clarification.md` | Governance owner | Td S137 records the implementation-ready CPU-to-board transaction candidate boundaries, sole-owner data flow and S1--S6 decomposition; it changes no runtime behavior or Queue order. |
| `evidence/td-s139-controller-manual-inventory-admission.md` | Governance owner | Td S139 inserts the first controller manual-admission and implementation-gap-inventory candidate, preserving the eight ordered implementation candidates and making no source or runtime change. |
| `evidence/t448-s1-firmware-materialization.md` | Verification owner | T448 S1 records bounded byte-identical VM firmware source chunking, dead-code removal, build and focused regression evidence. |
| `evidence/t451-s1-request-bridge-build-baseline.md` | Verification owner | T451 S1 records the current VM request-contract/caller sweep, registered smoke proof, complete configured-build result, stale debt disposition and canonical build-entry boundary. Retain with T451 history. |
| `evidence/t452-s1-optional-ccache-build-acceleration.md` | Verification owner | T452 S1 records opt-in ccache preset isolation, hit/miss evidence, artifact identity and default-route verification. Retain with T452 history. |
| `evidence/t453-s1-default-toolchain-baseline.md` | Verification owner | T453 S1 records replacement of mixed cached default tools with one WinLibs family, the FDC smoke owner-header correction and clean-tree gate result. Retain with T453 history. |
| `evidence/t453-s2-build-tree-cleanup.md` | Verification owner | T453 S2 records the classified removal of obsolete task/experiment build trees and preserved default/artifact directories. Retain with T453 history. |
| `evidence/t453-s3-toolchain-document-convergence.md` | Verification owner | T453 S3 records reduction of current toolchain operations to supported preset commands. Retain with T453 history. |
| `evidence/t454-s1-parallel-console-profile-smoke-isolation.md` | Verification owner | T454 S1 records the complete fixed-write/catalog sweep, three CTest-owned Console workspaces, serial/parallel proof, residual sweep, and independent 8086 verifier transfer. Retain with T454 history. |
| `evidence/t455-s1-8086-decoder-ledger-guard-reconciliation.md` | Verification owner | T455 S1 records the stale T447-owner-layout verifier cause, current decoder/timing owner checks, unchanged 1,053-key evidence, complete current-gate proof, and TODO retirement. Retain with T455 history. |
| `evidence/t449-s1-transaction-route-ledger.md` | Core timing owner | T449 S1 freezes the actual five-capability CPU-to-board transaction routes, one-owner/default/L2 dispositions, raw-plan selection residue, and S2 contract boundary. Retain until T449 closes or supersedes it. |
| `evidence/t449-s2-transaction-contract.md` | Core timing owner | T449 S2 records the one copied transaction/availability/arbitration selection contract, removed raw-field paths, invalid-plan rejection, focused proof and S3 boundary. Retain until T449 closes or supersedes it. |
| `evidence/t449-s3-transaction-classification.md` | Core timing owner | T449 S3 exhausts CPU/DMA/refresh transaction classes, lifecycle/reset ownership and x87/device transfers, confirming no duplicate mechanism repair is needed before availability work. Retain until T449 closes or supersedes it. |
| `evidence/t449-s4-availability-contract.md` | Core timing owner | T449 S4 records the copied availability, BUSRDY and prefetch selection consumers, sole dynamic owners, pause/reset behavior and explicit L2 transfer. Retain until T449 closes or supersedes it. |
| `evidence/t449-s5-arbitration-memory-contract.md` | Core timing owner | T449 S5 records the sole CPU/DMA/refresh arbitration path and RAM/ROM/A20/parity route owners, including reset and test-only direct-owner dispositions. Retain until T449 closes or supersedes it. |
| `evidence/t449-s6-retirement-closure.md` | Core timing owner | T449 S6 records the sole retirement/time/observation route and the complete S1--S6 closure reconciliation. Retain with T449 history. |
| `evidence/t450-s10-rtc-mc146818a-code-gap-audit.md` | Core controller inventory owner | T450 S10's complete MC146818A current-code gap disposition, preserving one Core RTC owner and transferring only the bounded phase/board/persistence receiver. Retain until T450 reconciliation. |
| `evidence/t450-s12-kbc-8042-nmi-code-gap-audit.md` | Core controller inventory owner | T450 S12's complete KBC/8042 current-code gap disposition, preserving one KBC owner and transferring only bounded source, phase and extension gaps. Retain until T450 reconciliation. |
| `research/t450-s13-fdc-8272a-logical-media-function-timing-checklist.md` | Core controller inventory owner | T450 S13's complete Intel 8272A/IBM AT source, function, timing and explicitly bounded logical-media universe for the following code audit. Retain until T450 reconciliation. |
| `evidence/t450-s14-fdc-8272a-logical-media-code-gap-audit.md` | Core controller inventory owner | T450 S14's complete Intel 8272A/AT logical-media code-gap disposition, retaining one Core controller/media path and transferring bounded command, drive, phase and source gaps once. Retain until T450 reconciliation. |
| `research/t450-s15-vadp-function-timing-checklist.md` | Core controller inventory owner | T450 S15's IBM EGA source, function, timing and selected-adapter boundary universe for the following VADP code audit. Retain until T450 reconciliation. |
| `evidence/t450-s16-vadp-code-gap-audit.md` | Core controller inventory owner | T450 S16's complete VADP code-gap disposition, retaining one Core VADP/VRAM/snapshot path and transferring selected IBM-EGA facts once. Retain until T450 reconciliation. |
| `research/t450-s17-hdc-ata-function-timing-checklist.md` | Core controller inventory owner | T450 S17's ATA-3 task-file, protocol, timing and explicitly blocked controller/device/media boundary universe for the following HDC audit. Retain until T450 reconciliation. |
| `evidence/t450-s18-hdc-ata-code-gap-audit.md` | Core controller inventory owner | T450 S18's ATA/HDC code-gap disposition, retaining one HDC/media/IRQ path and blocking selected ATA personality work once. Retain until T450 reconciliation. |
| `evidence/t450-s19-controller-source-form-sufficiency-reconciliation.md` | Core controller inventory owner | T450 S19's direct PDF-form, manual-sufficiency and eight-pair coverage reconciliation. Retain with T450 closure. |
| `evidence/t456-s1-pic-source-reference-contract-reconciliation.md` | Core PIC phase-contract owner | T456 S1's rendered-source, independently versioned emulator-observation and retained-18-row PIC contract reconciliation. Retain with T456 closure. |
| `evidence/t456-s2-pic-logical-acknowledgement-contract.md` | Core PIC phase-contract owner | T456 S2's sole CPU/PIC logical first-acknowledgement/second-vector contract, focused trace proof, caller sweep, and retained physical boundary. Retain with T456 closure. |
| `evidence/t456-s3-pic-programmed-cascade-contract.md` | Core PIC phase-contract owner | T456 S3's sole PIC-local ICW1.SNGL/ICW3 cascade interpretation, programmed-topology proof, and retained poll-command boundary. Retain with T456 closure. |
| `evidence/t456-s4-pic-retained-command-closure.md` | Core PIC phase-contract owner | T456 S4's 18-row command/lifecycle closure matrix, corrected rotate-specific-EOI proof, minimalism audit and retained hardware boundary. Retain with T456 closure. |
| `evidence/t456-s5-pic-default-ir7-acknowledgement.md` | Core PIC phase-contract owner | T456 S5's corrective default-IR7 no-request acknowledgement proof and explicit L3-versus-L4 boundary. Retain with T456 closure. |
| `evidence/t457-s1-session-input-restart-recovery.md` | Verification owner | T457 S1's F9 host-control return, shared reporter sweep, two-epoch keyboard regression, artifact and full-gate proof. Retain with T457 closure. |
| `evidence/t458-s1-vm-runner-presentation-cadence.md` | Verification owner | T458 S1 shared runner-to-presentation cadence repair, profile sweep, bounded VRAM regression, Release benchmark, artifact and gate proof. Retain with T458 closure. |
| `evidence/t459-s1-vm-session-speed-policy.md` | Verification owner | T459 S1's sole session speed owner, selected-session Console route, one-tick Turbo proof, benchmark, host-paced-time transfer and stripped artifact/gate proof. Retain with T459 closure. |
| `evidence/t459-s2-guest-clock-ownership-correction.md` | Verification owner | T459 S2's removal of VM-generated Turbo ticks, L2 HLT-backoff disposition and complete host-paced/deadline transfer. Retain with T459 closure. |
| `evidence/t472-s1-macro-pacing-contract.md` | Verification owner | T472 S1 records the IBM 5170/Rev-3 scope distinction, read-only emulator corroboration, immutable L2 macro pacing contract, and focused proof; it does not qualify a physical time axis. |
| `evidence/t472-s2-one-pacing-path.md` | Verification owner | T472 S2 records the shared macro/physical pacing route, removal of the fixed runner HLT wait, retained host-control waits, and focused proof. |
| `evidence/t472-s3-integration-closure-audit.md` | Closure audit | T472 S3 records the two-mode profile result, full current-gate proof, stripped Release 0472 artifact, and retained physical-timebase boundary. |
| `evidence/td-s149-core-time-before-profile-governance.md` | Governance owner | Td S149 withdraws the unimplemented T473 profile-first admission, makes the machine-neutral Core time axis the predecessor, and records PC/AT 5170 root normalization as its first consumer. |
| `evidence/td-s150-profile-connection-order.md` | Governance owner | Td S150 separates the generic VM resolver kernel from profile migration and orders Core, resolver, IBM 5170, DeskPro, default-at and YAML as one-way consumers. |
| `evidence/td-s151-four-machine-fixed-disk-receiver.md` | Governance owner | Td S151 makes IBM 5160/Xebec functional and timing closure a required receiver in the queued XT sequence while retaining the existing default-at, 5170 and DeskPro HDC personalities. |
| `evidence/td-s152-unit-task-admission-governance.md` | Governance owner | Td S152 replaces aggregate XT hardware work with per-unit candidate tasks and the mandatory original-source/List-1/List-2/one-owner implementation sequence. |
| `evidence/t480-s1-ibm-vga-source-ledger.md` | VADP source owner | T480 S1's finite IBM VGA source/cross-model ledger, explicit external limitations and current-profile boundary. |
| `evidence/t480-s2-vadp-code-gap-ledger.md` | VADP code owner | T480 S2's source-to-owner code-gap ledger, one VADP-to-copied-snapshot production path and bounded S3/S4 receiver partition. |
| `evidence/t480-s3-ega-vga-common-closure.md` | VADP code owner | T480 S3 closes source-backed common EGA/VGA indexed register readback in the sole VADP state and transfers only VGA-specific state/profile work. |
| `evidence/t480-s4-vga-only-closure.md` | VADP code owner | T480 S4 closes IBM VGA DAC, chain-4 and Mode-13 copied-frame semantics in the sole VADP owner and transfers only timing/profile binding. |
| `evidence/t480-s5-profile-closure-audit.md` | VADP/profile owner | T480 S5 verifies that no current profile/card may select the Core VGA capability, reconciles the explicit HDC-test protocol gate repair, and records closure verification. |
| `evidence/t481-s1-audit-universe.md` | Global audit owner | T481 S1's de-duplicated CPU/controller/time/profile/VM audit-family index and exclusive closure-ledger sources. |
| `evidence/t481-s2-cpu-audit.md` | Global audit owner | T481 S2's four-profile CPU function, delivery, successful-retirement and transaction-owner reconciliation with explicit L0--L3 transfers. |
| `evidence/t481-s3-controller-audit.md` | Global audit owner | T481 S3's selected-controller sole-owner, IRQ/DRQ/media/snapshot and Core-deadline eligibility reconciliation. |
| `evidence/t481-s4-core-vm-time-audit.md` | Global audit owner | T481 S4's Core-only time mutation, copied plan/observation and Standard/Turbo consumer audit with the stale console-help transfer. |
| `evidence/t481-s5-global-reconciliation.md` | Global audit owner | T481 S5's independent global reconciliation, focused verification and single ordered transfer list. |
| `evidence/t482-s1-yaml-selection-universe.md` | YAML cutover owner | T482 S1's legacy selector/parser inventory and root-only immutable-request grammar/choice matrix. |
| `evidence/t482-s2-root-parser.md` | YAML cutover owner | T482 S2's strict root grammar replacement and v1/nested/hardware-field rejection proof. |
| `evidence/t482-s3-console-request-route.md` | YAML cutover owner | T482 S3's single Console-to-copied-request-to-resolver route and declared CPU/FPU choice proof. |
| `evidence/t482-s4-closure-audit.md` | YAML cutover owner | T482 S4's all-profile YAML-route reconciliation, full-gate result and 0480 artifact record. |
| `evidence/t483-s1-xt-primary-source-baseline.md` | XT profile audit owner | T483 S1's OCR-qualified IBM 5160-268 source baseline, selected bill of materials and Xebec boundary. |
| `evidence/t483-s2-xt-capability-matrix.md` | XT profile audit owner | T483 S2's complete selected-BOM capability, current-owner/absence and one-functional-receiver matrix; it creates no XT runtime path or timing claim. |
| `evidence/t483-s3-xt-timing-source-partition.md` | XT profile audit owner | T483 S3's complete Manual-L3 versus unresolved XT timing-input partition and audit closure; it creates no runtime profile or physical-pacing claim. |
| `evidence/t485-s1-xt-board-phase-source-ledger.md` | XT board-timing owner | T485 S1 reconciles selected 5160 primary timing facts, bounded external corroboration, current Core timing receivers and each explicit L2/blocking boundary. |
| `evidence/t485-s2-xt-pit-common-axis-boundary.md` | XT board-timing owner | T485 S2 proves the Manual-L3 PIT ratio cannot bind to deterministic instruction ticks and transfers it to the earliest CPU/board common-axis receiver. |
| `evidence/t484-s1-xt-functional-convergence-ledger.md` | XT functional-closure owner | T484 S1's complete selected-BOM functional universe, sole-owner/absence disposition, finite repair batches and timing handoff; it creates no XT runtime path. |
| `evidence/t484-s2-xt-8088-compatibility-matrix.md` | XT functional-closure owner | T484 S2's rendered-source 8088 reuse/separation matrix, including the blocking four-byte prefetch owner boundary before B1 implementation. |
| `evidence/t484-s4-xt-board-topology-gap-ledger.md` | XT functional-closure owner | T484 S4 maps every selected 5160-268 B2 board relation to its source-backed fact, current owner, exact construction gap and one B2--B6 receiver; it creates no XT runtime path. |
| `evidence/t484-s5-xt-b2-core-topology.md` | XT functional-closure owner | T484 S5 records the copied single-PIC/one-DMA Core construction topology, profile-resolved copied board-plan path, reset-stable AT-port absence proof, and the finite B3/B6 source-gated transfer. |
| `evidence/t484-s6-xt-b3-source-owner-matrix.md` | XT functional-closure owner | T484 S6 records the IBM-led XT PPI/keyboard and diskette attachment matrix, current Core-owner gaps, negative AT-alias proof and finite implementation receiver. |
| `evidence/t484-s7-xt-keyboard-source-contract.md` | XT functional-closure owner | T484 S7 records the rendered IBM 101/102-key serial, reset, response, PPI-line and IRQ contract needed for one future XT PPI attachment, with no 8042 alias. |
| `evidence/t484-s8-xt-ppi-keyboard-implementation.md` | XT functional-closure owner | T484 S8 records the single Core XT PPI/keyboard owner, its immutable profile input, source-backed clear/IRQ behavior, AT isolation, focused proof and artifact. |
| `evidence/t484-s9-xt-fdc-source-contract.md` | XT functional-closure owner | T484 S9 records the IBM-led 5160-268 360KiB drive/geometry and FDC route, its strict no-PC/AT-`3F7h` boundary, one Core-owner receiver, and physical-timing transfer. |
| `evidence/t484-s10-xt-fdc-plan-implementation.md` | XT functional-closure owner | T484 S10 records the one copied XT FDC/media-plan binding, Core optional-port correction, focused/full proof, stripped 0484 artifact and physical-timing transfer. |
| `evidence/t484-s11-xt-cga-plan-implementation.md` | XT functional-closure owner | T484 S11 records the one copied IBM CGA VADP-plan binding, focused route proof and retained physical-timing transfer. |
| `evidence/t484-s12-xebec-source-contract.md` | XT functional-closure owner | T484 S12 requalifies every Xebec source row against IBM 6139790 and Other-L3 observations, retaining the sole HDC/media receiver and all geometry/physical transfers. |
| `evidence/t484-s13-xebec-tagged-plan-wiring.md` | XT functional-closure owner | T484 S13 records the tagged one-HDC plan, exact four-port/DMA3/IRQ5 Core wiring, retained task-file personalities and intentional command-state transfer. |
| `evidence/t484-s14-xebec-logical-implementation-brief.md` | XT functional-closure owner | T484 S14 reconciles X1--X17 into one source-bounded Xebec Core implementation path: byte-stack/command state and DMA3 callbacks stay in the sole HDC owner, while geometry, ROM, physical behavior and profile admission remain explicit receivers. |
| `evidence/t484-s15-xebec-command-stack.md` | XT functional-closure owner | T484 S15 implements the sole-HDC Xebec select/DCB/completion/sense/reset stack without ATA reuse; 323h enable semantics, selected-media DMA transfer, physical behavior and ROM remain explicit transfers. |
| `evidence/t484-s16-xebec-type2-selection.md` | XT functional-closure owner | T484 S16 freezes the owner-selected Type-2 Xebec configuration in the copied 5160 profile/Core plan without a runtime type option or second media owner. |
| `evidence/t484-s17-xebec-dma-media.md` | XT functional-closure owner | T484 S17 completes the Type-2 logical read/write DMA3/media path inside the sole Core HDC owner without ATA reuse, a second media owner, or guessed 323h semantics. |
| `evidence/t484-s18-xebec-dma-ram.md` | XT functional-closure owner | T484 S18 proves the existing configured 8237A channel-3 route transfers Type-2 bytes between the sole HDC/media owner and Core RAM in both directions. |
| `evidence/t484-s18-xebec-dma-ram.md` | XT functional-closure owner | T484 S18 proves the existing configured 8237A channel-3 route transfers Type-2 bytes between the sole HDC/media owner and Core RAM in both directions. |
| `evidence/t484-s17-xebec-dma-media.md` | XT functional-closure owner | T484 S17 completes the Type-2 logical read/write DMA3/media path inside the sole Core HDC owner without ATA reuse, a second media owner, or guessed 323h semantics. |
| `evidence/t474-s1-core-time-convergence-ledger.md` | Core timing owner | T474 S1 freezes the complete production time writer/reader/deadline/pacing universe, its sole Core owners, and the S2--S5 receiver partition before generic time-axis implementation. |
| `evidence/t474-s2-one-plan-one-observation.md` | Core timing owner | T474 S2 proves the retained single copied Core timing plan and observation boundary, classifies dynamic resources as non-time bindings, and transfers CPU/deadline work without adding a wrapper. |
| `evidence/t474-s3-profile-contract-to-plan.md` | Core timing owner | T474 S3 completes the profile-selected transaction-contract path into the existing Core plan and removes Model-40 session ownership of its Core configuration. |
| `evidence/t474-s4-controller-deadline-composition.md` | Core timing owner | T474 S4 reconciles the sole source-qualified PIT/RTC deadline route and all explicit controller blockers without a second scheduler or estimated deadline. |
| `evidence/t474-s5-standard-turbo-lifecycle.md` | Core timing owner | T474 S5 proves Standard's completed-Core-progress wait and Turbo's no-wait behavior share one deadline route across reset, HLT, Console and debugger lifecycle boundaries. |
| `evidence/t474-s6-integration-closure-audit.md` | Closure audit | T474 S6 closes the one Core time-axis/VM boundary task with full current-gate proof and stripped Release 0474 artifact. |
| `evidence/t475-s1-profile-resolver-ledger.md` | VM profile owner | T475 S1 freezes the complete three-profile construction and Core-plan-route universe, excludes mutable session/Core state, and assigns each legacy route to its one later resolver consumer. |
| `evidence/t475-s2-profile-resolver.md` | VM profile owner | T475 S2 implements one immutable VM-only resolver with copied Core-plan input and owner provenance, bounded conflict validation, and a neutral fixture; no runnable profile is migrated. |
| `evidence/t475-s3-integration-closure-audit.md` | Closure audit | T475 S3 closes the VM resolver kernel with the 294-target gate, Release 0475 artifact, source-path audit and explicit profile-migration transfers. |
| `evidence/t476-s1-ibm5170-root-ledger.md` | VM profile owner | T476 S1 freezes the selected IBM 5170 Model-339 root fields, L3/L2 dispositions, direct construction route and finite parity suite before resolver migration. |
| `evidence/t479-s4-ibm5170-fixed-disk-source-ledger.md` | Verification owner | T479 S4's finite primary/manual and bounded-emulator IBM 5170-339 fixed-disk/diskette-adapter source ledger, including the explicit correction of the prior no-disk premise. Retain with T479 history. |
| `evidence/t479-s4-ibm5170-fixed-disk-gap-ledger.md` | Verification owner | T479 S4's current-owner/profile/firmware/media gap ledger and bounded S5 receiver for the corrected IBM 5170-339 route. Retain with T479 history. |
| `evidence/t479-s5-ibm5170-fixed-disk-implementation.md` | Verification owner | T479 S5's sole-owner IBM WD1003 implementation, Type-3 Model-339 binding, exact step-selector representation, regressions and physical-media boundary. Retain with T479 history. |
| `evidence/t479-s6-ibm5160-fixed-disk-source-ledger.md` | Verification owner | T479 S6's primary IBM 5160-268/Xebec source ledger, bounded 86Box/PCjs cross-check and explicit physical/profile boundary. Retain with T479 history. |
| `evidence/t479-s6-ibm5160-fixed-disk-gap-ledger.md` | Verification owner | T479 S6's one-HDC-owner Xebec/DMA/port/profile gap disposition, including the explicit no-invented-profile transfer. Retain with T479 history. |
| `evidence/t479-s7-esdi-source-ledger.md` | Verification owner | T479 S7's WD1007A-WAH primary-controller ledger and bounded 86Box corroboration, preserving the selected-profile boundary. Retain with T479 history. |
| `evidence/t479-s7-esdi-gap-ledger.md` | Verification owner | T479 S7's source-backed ESDI owner/profile transfer: no generic ESDI personality, profile or physical-media expansion. Retain with T479 history. |
| `evidence/t479-s8-closure-audit.md` | Closure audit | T479 S8's full controller/profile/owner reconciliation, seven focused regressions, full current gate, Release 0479 hash and exact 5160/ESDI transfers. Retain with T479 history. |
| `evidence/t485-s3-8088-common-axis-ledger.md` | Core timing owner | T485 S3's Intel/IBM 8088 and XT-bus source-to-owner ledger, compatibility-fallback physical-time rejection, and bounded CPU/external-cycle receivers. Retain through T485 closure. |
| `evidence/t485-s4-8088-table-2-21-selector-ledger.md` | Core timing owner | T485 S4's exhaustive current 8088 selector disposition and Table-2-21 transfer-count receiver. Retain through T485 closure. |
| `evidence/t485-s5-8088-transfer-plan-receiver.md` | Core timing owner | T485 S5's source-transfer-plan owner sweep, rejected byte-trace shortcut and bounded Core receiver. Retain through T485 closure. |
| `evidence/t485-s6-private-source-transfer-plan.md` | Core timing owner | T485 S6's one-use private transfer-plan design, complete/incomplete input map and no-state boundary. Retain through T485 closure. |
| `evidence/t485-s7-8088-primary-source-evaluator.md` | Core timing owner | T485 S7's one-path primary-form 8088 evaluator, Table-2-21 transfer proofs and explicit residual boundary. Retain through T485 closure. |
| `evidence/t485-s8-8088-string-transfer-ledger.md` | Core timing owner | T485 S8's rendered 8088 string Table-2-21 ledger, complete per-width/repeat transfer plans and one retained evaluator receiver. Retain through T485 closure. |
| `evidence/t485-s9-8088-string-source-evaluator.md` | Core timing owner | T485 S9's sole 8088 string evaluator receiver, exact byte/word and REP proofs, and retained unsupported boundary. Retain through T485 closure. |
| `evidence/t485-s10-8088-control-stack-transfer-ledger.md` | Core timing owner | T485 S10's finite 8088 control/stack Table-2-21 transfer ledger, exact receiver and delivery boundary. Retain through T485 closure. |
| `evidence/t485-s11-8088-control-stack-source-evaluator.md` | Core timing owner | T485 S11's retained 8088 control/stack receiver, exact Table-2-21 transfer proof, FAR-RET repair and explicit delivery/halting boundary. Retain through T485 closure. |
| `evidence/t485-s12-8088-port-io-transfer-ledger.md` | Core timing owner | T485 S12's rendered 8088 IN/OUT Table-2-21 transfer ledger, sole existing receiver and finite next implementation boundary. Retain through T485 closure. |
| `evidence/t485-s13-8088-port-io-source-evaluator.md` | Core timing owner | T485 S13's sole 8088 IN/OUT receiver, exact Table-2-21 word-transfer proof and retained port-service boundary. Retain through T485 closure. |
| `evidence/t485-s14-8088-branch-outcome-ledger.md` | Core timing owner | T485 S14's rendered 8088 Jcc/LOOP/JCXZ outcome ledger, existing result facts and finite receiver boundary. Retain through T485 closure. |
| `evidence/t485-s15-8088-branch-source-evaluator.md` | Core timing owner | T485 S15's retained 8088 Jcc/LOOP/JCXZ receiver, source-form proof and explicit no-decoder/no-physical-time boundary. Retain through T485 closure. |
| `evidence/t485-s16-8088-delivery-halting-source-ledger.md` | Core timing owner | T485 S16's rendered 8088 HLT/software-delivery source ledger, complete receiver inputs and explicit external-interrupt boundary. Retain through T485 closure. |
| `evidence/t485-s17-8088-delivery-halting-source-evaluator.md` | Core timing owner | T485 S17's retained 8088 HLT/software-delivery receiver, exact source results and INTR/NMI exclusion. Retain through T485 closure. |
| `evidence/t485-s18-8088-group3-range-disposition.md` | Core timing owner | T485 S18's complete 8088 Group-3 range disposition, L2 boundary and future source-qualified receiver condition. Retain through T485 closure. |
| `evidence/t485-s19-8088-table-2-21-coverage-inventory.md` | Core timing owner | T485 S19's exhaustive 8088 Table 2-21 covered/residual family inventory and ordered receiver partition. Retain through T485 closure. |
| `evidence/t485-s20-8088-fixed-scalar-source-evaluator.md` | Core timing owner | T485 S20's retained exact 8088 unprefixed fixed-scalar source receiver and complete focused proof. Retain through T485 closure. |
| `evidence/t460-s1-dma-contract-reconciliation.md` | Core DMA phase-contract owner | T460 S1's exhaustive 8237A/IBM-AT source-to-owner reconciliation, implementation batches and maintained timing boundaries. Retain with T460 closure. |
| `evidence/t460-s2-dma-logical-service.md` | Core DMA phase-contract owner | T460 S2's sole DMA-owned logical acknowledgement/service-release state, caller sweep and focused proof. Retain with T460 closure. |
| `evidence/t460-s3-dma-mode-phases.md` | Core DMA phase-contract owner | T460 S3's cascade and two-phase memory-to-memory correction through the sole DMA transaction path. Retain with T460 closure. |
| `evidence/t460-s4-dma-at-refresh-binding.md` | Core DMA phase-contract owner | T460 S4's selected IBM AT PIT1-to-DMA1 binding and reserved-channel proof. Retain with T460 closure. |
| `evidence/t460-s5-dma-closure-audit.md` | Core DMA phase-contract owner | T460 S5's 16-row closure, owner audit, gate and artifact proof. Retain with T460 closure. |
| `evidence/t461-s1-pit-8254-function-timing-ledger.md` | Core PIT phase-contract owner | T461 S1's manual-first 8254 function/timing list, rendered-PDF quality finding, bounded emulator corroboration and explicit L2 boundaries. Retain with T461 history. |
| `evidence/t461-s1-pit-8254-code-gap-audit.md` | Core PIT phase-contract owner | T461 S1's current PIT owner/gap list and finite receiver partition. Retain with T461 history. |
| `evidence/t461-s2-pit-chip-phase-contract.md` | Core PIT phase-contract owner | T461 S2's sole 8254 counter phase owner, manual P1--P14 transition proof and retained board-level S3 boundary. Retain with T461 history. |
| `evidence/t461-s3-pit-integration-closure.md` | Core PIT phase-contract owner | T461 S3's sole OUT-to-IRQ0 route, scheduler/reset closure and explicit L2 boundary record. Retain with T461 history. |
| `evidence/t462-s1-controller-board-timing-ledger.md` | Core controller board-timing owner | T462 S1's finite PIC/DMA/PIT exception ledger, existing copied-plan sweep and non-duplicative construction-field decision. Retain with T462 history. |
| `evidence/t462-s2-controller-rule-plan.md` | Core controller board-timing owner | T462 S2's one copied controller-rule qualification, validation/rejection matrix and plan/profile regression proof. Retain with T462 history. |
| `evidence/t462-s3-controller-profile-selection.md` | Core controller board-timing owner | T462 S3's one-way profile-to-copied-Core-plan selection of source-qualified Model-339 PIT/DMA rules, explicit default/PIC L2 fallbacks, reset proof and focused regressions. Retain with T462 history. |
| `evidence/t462-s4-controller-contract-closure.md` | Core controller board-timing owner | T462 S4's final PIC L2 disposition, 11-row controller ledger reconciliation, single-owner sweep and 0462 artifact record. Retain with T462 history. |
| `evidence/t457-s2-optimized-artifact-trace-audit.md` | Verification owner | T457 S2's optimized-debug artifact route, publication guard, trace/diagnostic consumer audit, retained production debugger proof and updated 0457 hash. Retain with T457 closure. |
| `evidence/t457-s3-release-artifact-no-debug-info.md` | Verification owner | T457 S3's Release-only stripped artifact, no-PE-debug-section proof, retained runtime-debugger proof, and updated 0457 hash. Retain with T457 closure. |
| `research/t450-s11-kbc-8042-nmi-function-timing-checklist.md` | Core controller inventory owner | T450 S11's complete UPI-42/IBM AT 8042 source, function and timing universe for the following code-gap audit. Retain until T450 reconciliation. |
| `evidence/td-s138-controller-phase-program-decomposition.md` | Governance owner | Td S138 replaces the aggregate controller/device candidate with ordered, source-gated controller proposals. |
| `evidence/t438-s1-core-reset-firmware-failure-atomicity.md` | Verification owner | T438 S1 records the single Core reset-failure owner, focused failure/retry proof, artifact and current-gate disposition. Retain with T438 history. |
| `cpu-timing/` | CPU timing owner | T435 per-profile manual corpus manifests, exhaustive form/context ledgers, and non-imported L2 reference-model assessments. Retain until the queued CPU timing program closes or supersedes the evidence. |
| `cpu-timing/t435-s7-80286-decoder-ledger-audit.md` | CPU timing closure owner | T435 S7's manual-to-decoder-to-S1/S2 80286 reconciliation result, with the linked rebaseline, inventory and verifier contract. Retain until T435 closes or supersedes it. |
| `cpu-timing/t436-s1-80286-key-partition.md` | CPU timing closure owner | T436 S1's executable, disjoint 80286 canonical-key ownership partition for the later implementation S units. Retain through the 80286 closure audit. |
| `cpu-timing/t437-s1-80386-key-partition.md` | CPU timing closure owner | T437 S1's executable, disjoint 80386DX canonical-key ownership partition for the later implementation S units. Retain through the 80386DX closure audit. |
| `cpu-timing/t437-s2-80386-result-producer.md` | CPU timing closure owner | T437 S2's canonical 80386DX retirement-observation capture and all-legal-key final-result emission guard. Retain through the 80386DX closure audit. |
| `cpu-timing/t437-s8-80386-result-closure.md` | CPU timing closure owner | T437 S8's complete 80386DX result publication, explicit ESC MCP-clock-domain representation, and cross-profile verifier compatibility evidence. |
| `cpu-timing/t437-s4-string-io-execution.md` | CPU timing closure owner | T437 S4's real 80386DX direct-I/O and string/REP execution proof, including segment and repeat-phase contexts. Retain through the 80386DX closure audit. |
| `cpu-timing/t437-s5-ordinary-control-execution.md` | CPU timing closure owner | T437 S5's corrected 80386DX ordinary-control execution proof, including stack segment contexts and real-mode transfer inputs. Retain through the 80386DX closure audit. |
| `cpu-timing/t437-s6-protected-control-execution.md` | CPU timing closure owner | T437 S6's manual-first protected, gate, privilege, task and VM86 control-transfer execution proof, including the legal VM86 IRET context correction. Retain through the 80386DX closure audit. |
| `cpu-timing/t437-s7-protected-system-execution.md` | CPU timing closure owner | T437 S7's manual-first protected segment, descriptor, system and special-register execution proof. Retain through the 80386DX closure audit. |
| `cpu-timing/t436-s2-80286-result-producer.md` | CPU timing closure owner | T436 S2's canonical retirement-observation capture and all-legal-key final-result emission guard. Retain through the 80286 closure audit. |
| `cpu-timing/t436-s3-80286-noncontrol-closure.md` | CPU timing closure owner | T436 S3's legality correction and complete real-retirement proof for the non-control partition. Retain through the 80286 closure audit. |
| `cpu-timing/t436-s4-80286-string-repeat-closure.md` | CPU timing closure owner | T436 S4's complete real-retirement proof for the 80286 string and REP partition. Retain through the 80286 closure audit. |
| `cpu-timing/t436-s5-80286-conditional-control-closure.md` | CPU timing closure owner | T436 S5's complete real-retirement proof for ordinary 80286 conditional control, both INTO outcomes and legal next-byte contexts. Retain through the 80286 closure audit. |
| `cpu-timing/t435-s8-80386-decoder-inventory-baseline.md` | CPU timing closure owner | T435 S8's profile-specific lexical decoder denominator and first documented S1/S2 discrepancies. Retain until its later reconciliation audit closes or supersedes it. |
| `cpu-timing/t435-s8-80386-manual-form-rebaseline.md` | CPU timing closure owner | T435 S8's traced 80386DX manual-form expansion for bit operations, I/O, ARPL and BOUND; retain until the S8 decoder reconciliation closes or supersedes it. |
| `cpu-timing/t435-s8-80386-control-transfer-rebaseline.md` | CPU timing closure owner | T435 S8's manual-traced repair of invalid 80386DX control-transfer path cross-products; retain until the S8 decoder reconciliation closes or supersedes it. |
| `cpu-timing/t435-s8-80386-system-form-rebaseline.md` | CPU timing closure owner | T435 S8's manual-traced 80386DX system and special-register form expansion; retain until the S8 decoder reconciliation closes or supersedes it. |
| `cpu-timing/t435-s8-80386-decoder-reconciliation-contract.md` | CPU timing closure owner | T435 S8's binding 80386DX manual/decoder/status predicate and S11 receiver boundary; retain until T435 closes or supersedes it. |
| `cpu-timing/t435-s8-80386-decoder-ledger-audit.md` | CPU timing closure owner | T435 S8's reproducible final decoder-ledger audit and nonconforming-key transfer; retain until T435 closes or supersedes it. |
| `evidence/td-s117-t434-timing-plan-convergence-ledger.md` | Governance owner | Frozen 30-ID T434 seam/disposition ledger, current VM materialization inventory, bounded implementation batches and non-deferrable closure checks. |
| `evidence/t434-s1-core-timing-plan.md` | Core timing owner | T434 S1 copied Core plan, exact 30-capability declaration/seam map, validation proof and B2 publication boundary. |
| `evidence/t434-s2-plan-only-publication.md` | Core timing owner | T434 S2 atomic plan-only migration of all current VM materializers, topology/rollback proof and developer artifact. |
| `evidence/t434-s3-task-closure-audit.md` | Closure audit | T434 task-level reconciliation of the full 30-ID plan ledger, all production materializers, atomicity, ownership and focused regressions. |
| `history/legacy/` | Governance history owner | Superseded legacy governance records; they are historical only and cannot define live debt, policy, status, queue, or roadmap. |
| `evidence/t386-s5-deskpro-storage-controller.md` | Verification owner | T386 S5 primary Compaq storage-controller ledger, narrow shared-3F7 composition, focused proof and pure-IMG physical-media transfer. Retain with T386 history. |
| `evidence/t386-s6-compaq-ega-personality.md` | Verification owner | T386 S6 source-bounded Compaq Enhanced Color Graphics personality, generic control proof, and board/firmware transfer. Retain with T386 history. |
| `evidence/t386-s7-private-model40-composition.md` | Verification owner | T386 S7 private Model-40 composition boundary and selected-device binding evidence. Retain with T386 history. |
| `evidence/t386-s8-model40-integration.md` | Verification owner | T386 S8 selected-device integration replay and shared FDC reset/Sense repair evidence. Retain with T386 history. |
| `evidence/t386-s9-cecg-control-static-configuration.md` | Verification owner | T386 S9 source-bounded CECG control, static state and atomic configuration evidence. Retain with T386 history. |
| `evidence/t386-s10-cecg-feature-environment.md` | Verification owner | T386 S10 source-bounded CECG Feature Control to Environment state, reset and isolation proof. Retain with T386 history. |
| `evidence/t386-s11-cecg-cpu-video-gate.md` | Verification owner | T386 S11 source-bounded CECG CPU-video-memory decode gate, reset and isolation proof. Retain with T386 history. |
| `evidence/t386-s12-cecg-io-base.md` | Verification owner | T386 S12 source-bounded CECG color/monochrome I/O-base routing, reset and isolation proof. Retain with T386 history. |
| `evidence/t386-s13-cecg-input-status-0.md` | Verification owner | T386 S13 source-bounded CECG Input Status 0, SW1 selector, reset and isolation proof. Retain with T386 history. |
| `evidence/t386-s14-model40-rom-layout.md` | Verification owner | T386 S14 corrects the private Model-40 Rev-E odd/even ROM carrier, mirrored system-ROM window and A20-reset alias without a public firmware or L3 claim. Retain with T386 history. |
| `evidence/t386-s15-model40-functional-ledger.md` | Verification owner | T386 S15 reconciles every selected Model-40 functional row, distinguishes timing and external constraints, and assigns D4 ROM/replacement mapping as the next receiver. Retain with T386 history. |
| `evidence/t386-s16-d4-memory-rom-map.md` | Verification owner | T386 S16 separates D4 compatibility RAM from the Rev-E carrier, implements primary-bounded replacement/control behavior, and records generic Core/VM ownership. Retain with T386 history. |
| `evidence/t386-s17-model40-dual-dma.md` | Verification owner | T386 S17 explicitly binds the selected Model-40 dual-8237A topology to generic Core DMA configuration, then proves word/cascade/reset behavior without a timing or L3 claim. Retain with T386 history. |
| `evidence/t386-s18-model40-floppy-device-profile.md` | Verification owner | T386 S18 adds reusable VM device-profile floppy geometry, selects the Model-40 1.2 MB drive, and retains Core-neutral FDC/media mechanisms without a timing or L3 claim. Retain with T386 history. |
| `evidence/t386-s20-model40-byob-profile.md` | Verification owner | T386 S20 exposes the selected Model-40 backbone only through a strict local BYOB manifest, frozen catalog entry and copied VM-owned ROM carrier; it makes no BIOS, device-completeness, timing or L3 claim. Retain with T386 history. |
| evidence/t427-s1-deskpro-cpu-busready-gate.md | Verification owner | T427 S1 binds original-source DeskPro CPU BUSRDY completion gating to the existing Core external-cycle retirement owner, with reset and Model-40/5170 isolation proof; physical phase work remains transferred. |
| evidence/t428-s1-generic-prefetch-reservation.md | Verification owner | T428 S1 adds a Model-40-selected generic-AT Core prefetch reservation lifecycle with reset/HOLD/refresh cancellation proof; it emits no external cycle, D4 hit or physical timing result. |
| evidence/t429-s1-cecg-8bit-bus-wait.md | Verification owner | T429 S1 adds a generic-AT bounded Core CECG port-wait lifecycle, Model-40 binding, cancellation/reset proof and physical-timing transfer. |
| evidence/t429-s2-d4-cecg-memory-class.md | Verification owner | T429 S2 makes D4 conventional-RAM eligibility explicit and excludes the CECG aperture without a physical timing claim. |
| evidence/t429-s3-cecg-aperture-wait.md | Verification owner | T429 S3 adds the isolated generic-AT CECG aperture wait window with commit/cancel/reset proof. |
| evidence/t424-s1-model40-byob-reset-lifecycle.md | Verification owner | T424 S1 proves the lawful Model-40 BYOB manifest-to-copied-ROM reset-vector execution/replay route with synthetic chips and retains vendor firmware behavior as external-corpus work. |
| evidence/t425-s1-deskpro-device-phase-reconciliation.md | Verification owner | T425 S1 reconciles all selected logical device-phase owners at declared tiers and transfers unmeasured physical phase work. |
| evidence/t426-s1-deskpro-physical-l3-reaudit.md | Verification owner | T426 S1 rejects physical/L3 acceptance while retaining every tier-labelled logical receiver and named re-admission blocker. |
| `evidence/t386-s21-model40-current-functional-matrix.md` | Verification owner | T386 S21 reconciles S16--S20 into the current Model-40 functional matrix, fixes the fixed-backbone versus future-variant handoff, and bounds the remaining functional receivers. Retain with T386 history. |
| `evidence/t386-s22-d4-parity-diagnostic.md` | Verification owner | T386 S22 records the shared location-bearing memory-parity owner, selected D4 diagnostic/IOCHK behavior, focused isolation proof, and retained functional/timing transfers. Retain with T386 history. |
| `evidence/t386-s23-d4-skey-reset-arbitration.md` | Verification owner | T386 S23 records D4-SKEY functional equivalence, CPU-shutdown-to-D4 reset arbitration, focused isolation proof, and retained physical timing transfers. Retain with T386 history. |
| `evidence/t386-s24-model40-12mb-fdc.md` | Verification owner | T386 S24 records the selected Model-40 1.2 MB raw-IMG FDC logical path, real port/DMA/IRQ/reset proof, and retained physical-media/timing transfers. Retain with T386 history. |
| `evidence/t386-s25-rom-alias-mechanism.md` | Verification owner | T386 S25 records generic immutable-ROM lifecycle, original-80386 compatibility selection, PC/AT refresh wiring, Model-40 D4 proof, and the calibrated-clock transfer. Retain with T386 history. |
| `evidence/t386-s26-model40-fixed-hdd.md` | Verification owner | T386 S26 records the fixed Model-40 40 MB RAW-IMG startup contract, reset-stable checked geometry, normal Compaq HDC consumer proof, and physical/timing transfers. Retain with T386 history. |
| `evidence/t386-s27-cecg-residual-audit.md` | Verification owner | T386 S27 reconciles remaining CECG control/status effects, transfers physical/firmware/timing behavior, and assigns the shared VADP Odd/Even page receiver. Retain with T386 history. |
| `evidence/t386-s28-cecg-odd-even-page.md` | Verification owner | T386 S28 closes the selected CECG Odd/Even page state, VADP memory and copied-snapshot receiver with reset, Model-40 binding and generic isolation proof; physical/firmware/timing behavior remains transferred. Retain with T386 history. |
| `evidence/t386-s29-functional-closure-audit.md` | Verification owner | T386 S29 independently reconciles every selected Model-40 function, corrects the S26 current-gate-registration gap, and transfers only named board/firmware/physical work; no L3 claim. Retain with T386 history. |
| `evidence/t387-s1-model40-board-timing-inventory.md` | Verification owner | T387 S1 records the source-labelled Model-40 board/device timing ledger, current Core callback order, exact unknowns and earliest timing receivers; no behavior or L3 claim. Retain with T387 history. |
| `evidence/t387-s2-model40-clock-source-disposition.md` | Verification owner | T387 S2 distinguishes independent D4 CPU/PIT/DCLK facts from an unavailable project-tick conversion and defines the required bridge-observation receiver; no timing behavior or L3 claim. Retain with T387 history. |
| `evidence/t387-s3-model40-bridge-observation-contract.md` | Verification owner | T387 S3 defines the qualified Model-40 PIT counter-1/port-61h bridge-observation input, checkpoints, masks, budgets, cleanup and non-oracle boundary; no reference run, timing behavior or L3 claim. Retain with T387 history. |
| `evidence/t387-s4-model40-reference-qualification.md` | Verification owner | T387 S4 read-only qualifies local 86Box, PCjs and MAME reference availability against the exact Model-40 PIT counter-1/port-`61h` bridge contract, and records a non-substituting negative result. Retain with T387 history. |
| `evidence/t387-s5-model40-physical-timebase-disposition.md` | Verification owner | T387 S5 reconciles the primary composite port-`61h` facts, inherited one-tick successful-retirement boundary and virtual-time owner, then transfers the shared physical-timebase prerequisite without a false Model-40 clock claim. Retain with T387 history. |
| `evidence/t387-s6-task-closure-transfer-audit.md` | Closure audit | T387 S6 independently reconciles the source inventory, primary port-`61h` result, shared physical-timebase blocker and all remaining physical-device receivers; it closes T387 without a Model-40 physical-time or L3 claim. Retain with T387 history. |
| `evidence/t389-s1-model40-board-timing-reconciliation.md` | Verification owner | T389 S1 replays Model-40 board facts after T388, proves the neutral deterministic clock-plan boundary and transfers physical retirement qualification before any board-clock implementation. Retain with T389 history. |
| `evidence/t389-s2-stop-and-requeue-audit.md` | Closure audit | T389 S2 records the owner-approved stop of the invalid board-timing candidate, preserves its non-completion status and queues shared 80386 physical-retirement qualification before a fresh DeskPro board candidate. Retain with T389 history. |
| `evidence/t390-s1-80386-physical-qualification-inventory.md` | Verification owner | T390 S1 inventories the 80386 exact-or-nonphysical classifier routes, preserves T388 rejection and transfers the missing selected Model-40 BYOB corpus contract before any physical-profile choice. Retain with T390 history. |
| `evidence/t390-s2-model40-byob-observation-contract.md` | Verification owner | T390 S2 freezes the Model-40 external BYOB corpus, containment and normalized pre-publication observation contract, and transfers a shared Core capture because current trace is insufficient. Retain with T390 history. |
| `evidence/t390-s3-retirement-observation-provider.md` | Verification owner | T390 S3 adds one lifecycle-bound Core copied retirement observer and transfers the exact-row/BYOB receiver plus the pre-existing current-gate corrective receiver; no physical qualification or L3 claim. Retain with T390 history. |
| `evidence/t390-s4-model40-preboot-retirement-matrix.md` | Verification owner | T390 S4 records the contained owner-managed Model-40 preboot form/context matrix, narrow 80386 exact-row classifier repair and full-corpus transfer; no physical qualification, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s5-model40-boot-media-terminal.md` | Verification owner | T390 S5 verifies normal owner-managed 1.2 MB Model-40 media startup, a bounded normalized capture receiver and its first source-unallocated terminal; no full boot corpus, physical qualification, board timing or L3 claim. Retain with T390 history. |
| `evidence/t391-s2-c0a-stage-capture.md` | Verification owner | T391 S2 isolates the three-unit C0A aggregate through the existing first post-C0 port-61h read without changing a production interface or timing contract. Retain with T391 history. |
| `evidence/t391-s7-c1-form-context-ledger.md` | Verification owner | T391 S7 retains the complete trace-free 44-unit C1 aggregate, its count reconciliation and whole-batch startup-semantic transfer without a timing, physical or interface claim. Retain with T391 history. |
| `evidence/t391-s8-startup-semantic-closure-audit.md` | Closure audit | T391 S8 reconciles the startup-semantic proposal, accepts C0A as predecessor only, and closes with C1 physical qualification blocked pending a newly admitted finite checkpoint or defect. Retain with T391 history. |
| `evidence/t392-s1-c1-existing-state-candidate-inventory.md` | Verification owner | T392 S1 exhausts existing copied-state C1 candidates without an interface expansion and transfers later device/session observability work. Retain with T392 history. |
| `evidence/t392-s2-vm-session-observability-decision.md` | Verification owner | T392 S2 rejects existing VM/session state as a C1 endpoint and specifies the safe future VM-owned immutable operation-snapshot boundary. Retain with T392 history. |
| `evidence/t392-s3-fdc-operation-decision.md` | Verification owner | T392 S3 confirms Core-owned FDC completion exists but safely transfers any immutable operation snapshot contract and selected consumer semantics. Retain with T392 history. |
| `evidence/t392-s4-c1-semantic-endpoint-closure-audit.md` | Closure audit | T392 S4 exhausts C1, VM/session and FDC candidates, closes without an endpoint, and transfers only a generic immutable device-operation snapshot contract. Retain with T392 history. |
| `evidence/t392-s5-closure-topology-corrective-audit.md` | Closure audit | T392 S5 repairs the missed proposal archival and stale Queue candidate, then re-closes T392 without runtime, artifact, interface, asset, timing, physical or L3 change. Retain with T392 history. |
| `evidence/t393-s1-fdc-publisher-consumer-inventory.md` | Verification owner | T393 S1 freezes FDC data-transfer terminal publishers, reset/failure disposition and the Model-40 copied-consumer boundary without a C1 or timing claim. Retain with T393 history. |
| `evidence/t393-s2-fdc-terminal-observation-implementation.md` | Core timing owner | T393 S2 implements a Core-owned copied FDC terminal result and Model-40 private consumer, with reset/failure/DMA proof and no C1 or timing claim. Retain with T393 history. |
| `evidence/t393-s4-fdc-read-data-c0a-diagnostic.md` | Verification owner | T393 S4 adds bounded C0A-sequenced Model-40 READ DATA candidate observation with synthetic success/failure/reset proof and no C1 or physical claim. Retain with T393 history. |
| `evidence/t396-s1-board-timing-source-owner-ledger.md` | Verification owner | T396 S1 completes the finite Model-40 Core publisher, six-clock-domain, callback-order, reset and consumer ledger; it preserves deterministic logical order and rejects unsourced physical clock, phase and wait publication. Retain with T396 history. |
| `evidence/t396-s1-source-owner-acceptance-audit.md` | Acceptance audit | T396 S1 independently reconciles its finite source/owner ledger, focused regression and documentation proof, retains the neutral plan and transfers only the bounded physical-contract or closure decision. Retain with T396 history. |
| `evidence/t396-s2-task-closure-audit.md` | Closure audit | T396 S2 reconciles every board-timing proposal requirement, full current-gate evidence and transfer boundary; it closes without a physical scalar or L3 claim and assigns all residual device/firmware timing to the next DeskPro candidate. Retain with T396 history. |
| `evidence/t397-s1-device-timing-source-owner-ledger.md` | Verification owner | T397 S1 freezes the selected Model-40 physical-device/firmware route universe, D3PE and local-reference evidence boundary, current Core/VM owner, reset path and non-admission contract. Retain with T397 history. |
| `evidence/t397-s1-device-timing-acceptance-audit.md` | Acceptance audit | T397 S1 independently accepts the complete selected-route source/owner/probe ledger and 13 focused regressions; it retains only a bounded physical-contract probe or task closure, with no physical timing or L3 claim. Retain with T397 history. |
| `evidence/t397-s2-task-closure-audit.md` | Closure audit | T397 S2 reconciles every selected physical-device/firmware route, full current gate and retained TODO receivers; it closes functional timing work without physical scalar or L3 readiness claim. Retain with T397 history. |
| `evidence/t398-s1-deskpro-l3-requirement-matrix.md` | Verification owner | T398 S1 freezes the exact 1986 DeskPro Model-40 L3 universe, independently maps eleven selected capability rows to direct proof or retained receivers, and prepares an evidence-backed not-ready decision. Retain with T398 history. |
| `evidence/t398-s1-l3-matrix-acceptance-audit.md` | Acceptance audit | T398 S1 independently accepts the finite eleven-row DeskPro L3 universe and its direct-proof/receiver dispositions, retaining only the owner-visible readiness decision. Retain with T398 history. |
| `evidence/t398-s2-deskpro-l3-decision.md` | L3 decision | T398 S2 issues the exact 1986 DeskPro Model-40 not-ready decision, enumerating five physical/firmware receiver boundaries without weakening functional or deterministic proof. Retain with T398 history. |
| `evidence/t398-s2-task-closure-audit.md` | Closure audit | T398 S2 independently rechecks all matrix rows and retained receivers, closes the final DeskPro L3 audit as not-ready, and requires a fresh audit after any receiver repair. Retain with T398 history. |
| `evidence/t399-s1-reference-derived-timing-convergence-ledger.md` | Verification owner | T399 S1 freezes the exact-configuration, five-batch reference-derived DeskPro timing universe, qualified-reference dispositions, bounded observation contracts and non-eligibility receivers; it makes no physical or production timing claim. Retain with T399 history. |
| `evidence/t399-s1-reference-ledger-acceptance-audit.md` | Acceptance audit | T399 S1 independently accepts the complete reference-derived five-batch ledger, preserves physical-L3 not-ready and admits no timing behavior. Retain with T399 history. |
| `evidence/t399-s2-b3-port61-nmi-contract.md` | Core timing owner | T399 S2 corrects the exact DeskPro port-61 active-low IOCHK/fail-safe NMI enables and high-pulse logical latch clears within the existing D4 Core owner; no physical timing claim. Retain with T399 history. |
| `evidence/t399-s2-b3-acceptance-audit.md` | Acceptance audit | T399 S2 independently accepts the bounded DeskPro port-61/NMI correction and retains physical propagation as unresolved. Retain with T399 history. |
| `evidence/t399-s3-b2-fdc-dma2-irq6-contract.md` | Core/VM timing owner | T399 S3 reconciles exact-configuration, project-owned Model-40 FDC/DMA2/IRQ6 logical ordering and shared cancellation/reset behavior without a physical time claim. Retain with T399 history. |
| `evidence/t399-s3-b2-acceptance-audit.md` | Acceptance audit | T399 S3 accepts B2 at PCjs-only reference-derived confidence and retains physical device timing as TODO. Retain with T399 history. |
| `evidence/t399-s4-b4-compaq-hdc-disposition.md` | HDC disposition | T399 S4 rejects two generic AT Type-1 10.16 MB drives as proof for the selected Compaq controller and retains the physical-media receiver. Retain with T399 history. |
| `evidence/t399-s4-b4-acceptance-audit.md` | Acceptance audit | T399 S4 accepts the B4 reference rejection with focused existing HDC regressions. Retain with T399 history. |
| `evidence/t401-s1-four-profile-cpu-audit-ledger.md` | CPU audit ledger | T401 S1 freezes the finite decoder-space universe and reconciles Batch A system-control forms against Intel primary material and shared owners. Retain with T401 history. |
| `evidence/t401-s76-independent-closure-audit.md` | Closure review | T401 S76 independently verifies that family/map/timing evidence is not yet the proposal-required concrete-form matrix, and assigns S77 without a CPU, board or L3 overclaim. Retain with T401 history. |
| `evidence/t401-s77-concrete-form-requirement-matrix.md` | CPU requirement matrix | T401 S77 maps each frozen primary, secondary, prefix and FPU form class to Intel form authority, current owner, proof and source/nonphysical/external disposition. Retain with T401 history. |
| `evidence/t402-s1-d4-memory-controller-matrix.md` | Verification owner | T402 S1 records the primary/Tier-2 D4 functional matrix, control-window repair, focused proof and explicit physical timing transfer. Retain with T402 history. |
| `evidence/t402-s2-d4-functional-closure-audit.md` | Closure audit | T402 S2 independently reconciles the functional D4 universe, P1 source/verification and retained physical timing transfer; it closes no L3 claim. Retain with T402 history. |
| `evidence/t403-s1-keyboard-serial-endpoint-flow-control.md` | Verification owner | T403 S1 records the shared Core keyboard endpoint, congestion repair, focused proof and physical timing transfer. Retain with T403 history. |
| `evidence/t403-s2-keyboard-flow-control-closure-audit.md` | Closure audit | T403 S2 reconciles shared keyboard/8042 function, proofs and transferred physical timing; no L3 claim. Retain with T403 history. |
| `evidence/t404-s1-current-public-device-capability-ledger.md` | Verification owner | T404 S1 freezes the public device/profile/catalog/media universe and batch completion predicate. Retain with T404 history. |
| `evidence/t404-s2-public-catalog-session-contract.md` | Verification owner | T404 S2 reconciles the public catalog with session-start variants, repairs unsupported default-profile CPU/FPU discovery, and transfers Batch B media/controller function. Retain with T404 history. |
| `evidence/t404-s3-media-lifecycle.md` | Verification owner | T404 S3 makes fixed HDD startup-only, guards removable FDD changes by session run state, and retains controller/display/input functional reconciliation. Retain with T404 history. |
| `evidence/t404-s5-public-host-input-contract.md` | Verification owner | T404 S5 makes VM-public host input reject unmappable kinds before transport ingress and retains physical input timing. Retain with T404 history. |
| `evidence/t404-s6-batch-b-functional-reconciliation.md` | Verification owner | T404 S6 reconciles every Batch B controller/media/display/input route to direct functional proof or named physical receiver. Retain with T404 history. |
| `evidence/t401-s78-task-closure-audit.md` | Task closure audit | T401 S78 independently reconciles the complete form matrix, current retirement-source graph and original predicate, closing only bounded CPU semantic/source-timing scope. Retain with T401 history. |
| `evidence/t400-s1-generic-reference-convergence-ledger.md` | Convergence ledger | T400 S1 freezes its HDC, CECG and CPU/DMA/BWAIT generic-reference universe and evidence-tier boundaries. Retain with T400 history. |
| `evidence/t400-s1-task-closure-audit.md` | Closure audit | T400 S1 exhausts the generic-reference ledger, records its logical repairs and transfers physical DeskPro boundaries. Retain with T400 history. |
| `evidence/t399-s5-reference-derived-l3-decision.md` | L3 decision | T399 S5 exhausts the five reference-derived batches and declares DeskPro Model-L3 not ready in reference-derived and physical tiers. Retain with T399 history. |
| `evidence/t399-s5-task-closure-audit.md` | Closure audit | T399 S5 independently maps all batch dispositions to evidence and receivers before task closure. Retain with T399 history. |
| `evidence/t393-s5-task-closure-audit.md` | Closure audit | T393 S5 reconciles the frozen FDC publication universe, copied consumer result and bounded non-success, then closes without a C1 or physical claim. Retain with T393 history. |
| `evidence/t393-s6-task-outcome-corrective-audit.md` | Closure audit | T393 S6 repairs the missing task-outcome schema marker without changing the accepted FDC contract or its transfer boundary. Retain with T393 history. |
| `evidence/t394-s1-80386-physical-qualification-admission-ledger.md` | Verification owner | T394 S1 freezes the C0/C0A/C1/residual qualification ledger and transfers immutable shared-Core stage enforcement without physical selection. Retain with T394 history. |
| `evidence/t394-s2-immutable-stage-mechanism-decision.md` | Verification owner | T394 S2 rejects existing descriptor candidates and transfers a bounded Core normalized eligibility-key design without physical selection. Retain with T394 history. |
| `evidence/t394-s3-normalized-eligibility-key-collision-audit.md` | Verification owner | T394 S3 defines the Core-owned normalized eligibility-key schema, C0 collision dimensions and immutable-descriptor receiver without physical selection. Retain with T394 history. |
| `evidence/t394-s4-core-eligibility-key-descriptor.md` | Core timing owner | T394 S4 materializes the Core-only normalized eligibility key and copied descriptor, proving prepublication rejection without selecting a physical profile. Retain with T394 history. |
| evidence/t394-s5-pre-retirement-key-refresh.md | Core timing owner | T394 S5 P1 repairs Core pre-retirement eligibility-key refresh ordering, proves the retained mode snapshot, and transfers the unresolved 82-child/81-key C0 reconciliation without physical selection. Retain while T394 S5 is active. |
| `evidence/t394-s5-c0-key-mapping-reconciliation.md` | Core timing owner | T394 S5 P2 reconciles all 82 accepted C0 children to 81 observed Core eligibility keys, records the sole prefix-normalized same-key equivalence, and transfers descriptor selection without physical selection. Retain with T394 history. |
| `evidence/t394-s6-descriptor-selection-nonadmission.md` | Core timing owner | T394 S6 records whole-batch non-admission of the mapped C0 descriptor until a source-backed Model-40 board clock-plan exists. Retain with T394 history. |
| `evidence/t394-s7-physical-qualification-closure-audit.md` | Core timing owner | T394 S7 closes the finite C0 qualification with a complete board clock-plan transfer. Retain with T394 history. |
| `evidence/t391-s1-post-c0-port61-readiness-inventory.md` | Verification owner | T391 S1 admits the finite post-C0 port-61h startup checkpoint from existing copied observation, identifies its one Core D4 owner and Model-40 composition path, and transfers the C0A corpus ledger without a timing claim. Retain with T391 history. |
| `evidence/t390-s36-stop-and-requeue-audit.md` | Closure audit | T390 S36 records the C1/startup dependency cycle, stops the unready physical-qualification task, and queues an earlier startup-semantic receiver without changing a Core/VM interface. Retain with T390 history. |
| `evidence/t390-s35-convergence-reconciliation.md` | Verification owner | T390 S35 reconciles the accepted task record, retains the deterministic Model-40 retirement boundary, and names a complete enforceable corpus-stage receiver before any future physical selection. Retain with T390 history. |
| `evidence/t390-s6-sal-register-one.md` | Verification owner | T390 S6 identifies and qualifies the first Model-40 boot-corpus register `SAL r/m8,1` row, proves its Core/physical boundary and transfers the following `CLD` terminal; no full boot corpus, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s7-cld-qualification.md` | Verification owner | T390 S7 qualifies the observed no-prefix 80386 CLD row at two Core ticks, proves the prefixed physical-rejection boundary and transfers the following memory-source MOV Sreg,r/m16 terminal; no full boot corpus, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s8-mov-sreg-memory-qualification.md` | Verification owner | T390 S8 qualifies the observed real-address memory-source MOV Sreg,r/m16 row at five Core ticks and transfers the next bounded terminal; no full boot corpus, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s9-far-indirection-jmp-qualification.md` | Verification owner | T390 S9 corrects the 80386 indirect far-JMP source rows, qualifies only the observed real and successful protected same-privilege direct-code routes, and transfers the next bounded terminal; no full boot corpus, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s11-rcl-register-one.md` | Verification owner | T390 S11 qualifies only the observed operand-size 80386 register RCL-at-one row, retains excluded rotate shapes as nonphysical, and transfers the next bounded terminal; no full boot corpus, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s12-lahf-qualification.md` | Verification owner | T390 S12 qualifies only observed no-prefix 80386 LAHF, retains prefixed forms nonphysical, and records its bounded replay result; no full CPU, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s13-corpus-checkpoint.md` | Verification owner | T390 S13 distinguishes checkpoint success from budget exhaustion and transfers its next source-unallocated terminal; no full CPU, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s15-rcl-cl.md` | Verification owner | T390 S15 qualifies observed operand-size register RCL-CL and retains excluded forms nonphysical; no full CPU, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s16-checkpoint-corpus-disposition.md` | Verification owner | T390 S16 ends the incremental terminal-repair default, freezes the M40-C0 finite semantic corpus and transfers batch collection/classification before any physical-retirement decision. Retain with T390 history. |
| `evidence/t390-s17-m40-c0-batch-capture.md` | Verification owner | T390 S17 implements the non-raw M40-C0 semantic checkpoint and aggregate capture, with a project-owned smoke and retained batch-classification transfer. Retain with T390 history. |
| `evidence/t390-s18-c0-batch-disposition.md` | Verification owner | T390 S18 proves that C0 batch mapping needs source-form attribution rather than inference from ticks, and transfers one shared Core capture receiver. Retain with T390 history. |
| `evidence/t390-s19-source-form-attribution.md` | Verification owner | T390 S19 adds a copied opaque Core timing-form identifier, reset sentinel and C0 aggregate key, then transfers finite batch mapping; no physical qualification, board timing or L3 claim. Retain with T390 history. |
| `evidence/t390-s20-progress-cardinality-correction.md` | Documentation owner | T390 S20 repairs CURRENT.md latest-subtask-cardinality after S19 P2 without changing source, artifact or physical/L3 boundaries. Retain with T390 history. |
| `evidence/t390-s21-c0-attribution-coverage-audit.md` | Verification owner | T390 S21 measures finite C0 lookup attribution coverage, rejects tick inference and transfers shared classified timing-origin attribution. Retain with T390 history. |
| `evidence/t390-s22-classified-timing-origin.md` | Core timing owner | T390 S22 copies the successful shared classifier origin to C0 aggregation, eliminating origin-unattributed C0 rows without assigning Intel timing rows. Retain with T390 history. |
| `evidence/t390-s23-m40-c0-convergence-ledger.md` | Verification owner | T390 S23 records the durable finite M40-C0 75-unit/18,255-success convergence ledger, its normalized context, current nonphysical disposition and complete-batch receiver. Retain with T390 history. |
| `evidence/t390-s24-c0-exact-row-context-matrix.md` | Verification owner | T390 S24 reconciles every frozen M40-C0 unit to existing exact-row sufficiency or one complete missing-context receiver; no unit becomes physical-eligible. Retain with T390 history. |
| `evidence/t390-s25-c0-context-capture.md` | Core timing owner | T390 S25 records bounded copied Core context for every former S24 Blocked C0 class, refines the frozen aggregate key and transfers all 81 nonphysical aggregates to one direct-row regression batch. Retain with T390 history. |
| `evidence/t390-s26-c0-control-context-corrective.md` | Core timing owner | T390 S26 corrects S25 control-outcome capture from the diagnostic window to decoded lexical length, reconciling the unchanged C0 universe as 82 nonphysical aggregates before direct-row work. Retain with T390 history. |
| `history/m5/c-library-facade.md` | Coding governance history owner | Historical C-library facade inventory and rationale retained as non-authoritative migration evidence. |
| `history/m5/` | Documentation owner | Read-only M5 migration detail records retained as non-authoritative history. |
| `evidence/t388-s9-task-closure-audit.md` | Closure audit | T388 S9 closes the shared physical-timebase safety/attribution prerequisite: all unknown successful retirement remains nonphysical, and no profile receives a physical-clock claim. Retain with T388 history. |
| `evidence/t388-s8-80386-lsl-granularity-capture.md` | Core timing owner | T388 S8 captures successful 80386 LSL descriptor granularity privately and selects exact `20/21` or `25/26` rows; no physical-clock claim. Retain with T388 progress. |
| `evidence/t388-s7-80286-lsl-architecture-reconciliation.md` | Core timing owner | T388 S7 corrects the 80286 `LSL` row to its existing fixed register/memory `14/16` owner and separates the 80386-only page-granularity receiver; no physical-clock claim. Retain with T388 progress. |
| `evidence/t388-s6-80286-appendix-b-context.md` | Core timing owner | T388 S6 reconciles captured 80286 Appendix-B contexts with the residual receiver boundary; no physical-clock claim. Retain with T388 progress. |
| `evidence/t388-s5-jcc-target-lexeme.md` | Core timing owner | T388 S5 proves the private, nonpublishing 80386 Jcc target-lexeme boundary and physical-contract handling without enabling a profile. Retain with T388 progress. |
| `evidence/t388-s4-residual-form-context-ledger.md` | Core timing owner | T388 S4 reconciles every residual successful sentinel family to one source/form/context receiver and retains no physical-clock claim. Retain with T388 progress. |
| `evidence/t388-s3-physical-eligibility-boundary.md` | Core timing owner | T388 S3 adds the typed Core physical-eligibility boundary: explicit sentinels retain deterministic progress but are rejected before physical publication. Retain with T388 progress. |
| `evidence/t388-s2-successful-sentinel-matrix.md` | Verification owner | T388 S2 classifies every direct successful one-tick fallback family as primary-defined, prohibited or a bounded Core receiver; it makes no physical-clock claim. Retain with T388 progress. |
| `evidence/t388-s1-physical-timebase-inventory.md` | Verification owner | T388 S1 maps the sole elapsed-time publisher, four profile sentinel boundary, scheduler clock consumers and waiting-only virtual-time route; it allocates no physical scalar. Retain with T388 progress. |
| `evidence/t382-s1-current-gate-aggregate.md` | Verification owner | T382 S1 aggregate CTest deadline, Job Object cleanup, abnormal-child proof, aggregate-entry sweep, and task artifact record. Retain with T382 history. |
| `evidence/t382-s2-console-dead-code-retirement.md` | Verification owner | T382 S2 unreachable Console route and callback retirement, focused command sweep, regression proof, and task artifact record. Retain with T382 history. |
| `evidence/t382-s3-memory-quantity-boundary.md` | Verification owner | T382 S3 checked KiB conversion owner, parser sweep, negative proof, and task artifact record. Retain with T382 history. |
| `evidence/t382-s4-fdc-diagnostic-lifetime.md` | Verification owner | T382 S4 records live-copy teardown diagnostics and focused FDC fixture proof. Retain with T382 history. |
| `evidence/t382-s5-xasm-debug-capacity.md` | Verification owner | T382 S5 records the complete xasm/debug capacity matrix, migration sweep, focused proof, and task artifact. Retain with T382 history. |
| `evidence/t382-s6-session-manager-limits.md` | Verification owner | T382 S6 records manager capacity/ID limits, zero-session consumer correction, current-gate proof, and task artifact. Retain with T382 history. |
| `evidence/t382-s7-debug-debt-reconciliation.md` | Verification owner | T382 S7 reconciles current debug operations with the retained CR-mutation debt. Retain with T382 history. |
| `evidence/t382-task-closure-audit.md` | Verification owner | T382 final audit records S1--S7 acceptance and retained non-goals. Retain with T382 history. |
| `evidence/t382-s8-console-memory-roundtrip.md` | Verification owner | T382 S8 proves 64-bit YAML memory quantity survives the Console option boundary and records reclosure artifact/gate proof. Retain with T382 history. |
| `evidence/t382-s8-reclosure-audit.md` | Verification owner | T382 S8 final corrective audit supersedes the prior premature task closure. Retain with T382 history. |
| `evidence/t375-s19-fdc-service-time-crosswalk.md` | Verification owner | T375 S19 named aftermarket-drive primary timing crosswalk, 86Box secondary boundary, existing FDC owner sweep, and elapsed-time scheduler receiver. Retain with T375 closure evidence. |
| `evidence/t375-s20-fdc-dma-cadence.md` | Verification owner | T375 S20 500-kbit/s FDC DMA2 byte gate, IRQ6 ordering proof, cancellation boundary, and retained drive/controller timing transfers. Retain with T375 closure evidence. |
| `evidence/t375-s21-fdc-seek-cadence.md` | Verification owner | T375 S21 FDC seek/recalibrate per-track deadline, IRQ6/Sense-Interrupt proof, and retained mechanical timing transfers. Retain with T375 closure evidence. |
| `evidence/t375-s22-model339-typematic.md` | Verification owner | T375 S22 IBM nominal Model-339 typematic contract, tolerance ranges, ACK upper-bound boundary and profile-transfer proof. Retain with T375 closure evidence. |
| `evidence/t375-s23-kbc-f3-cadence.md` | Verification owner | T375 S23 IBM keyboard F3 parameter decoding, corrected `2Ch` default, Model-339 nominal calibration derivation, reset/default behavior, and retained timing boundaries. Retain with T375 closure evidence. |
| `evidence/t375-s24-fdc-ndma-cadence.md` | Verification owner | T375 S24 selected 500-kbit/s non-DMA FDC byte gate, RQM availability, reset cancellation, and retained controller/media timing boundary. Retain with T375 closure evidence. |
| `evidence/t375-s25-model339-bus-phase-ledger.md` | Verification owner | T375 S25 Model-339 80286/READY/DMA/PIC/ISA/CGA board-phase owner and source-boundary ledger; blocks unqualified wait-state claims. Retain with T375 closure evidence. |
| `evidence/t375-s26-task-closure-transfer-audit.md` | Verification owner | T375 S26 task-level Model-339 board/device phase reconciliation, Queue/TODO receiver audit, and explicit no-L3 transfer decision. Retain as T375 closure evidence. |
| `evidence/t376-s1-raw-img-sidecar-inventory.md` | Verification owner | T376 S1 raw-IMG/FDD/media-save/FDC owner inventory, sidecar lifecycle contract and implementation receivers. Retain with T376 history. |
| `evidence/t376-s2-raw-img-sidecar-lifecycle.md` | Verification owner | T376 S2 optional raw-IMG sidecar schema, FDD address-mark and paired-persistence lifecycle, plus focused regressions. Retain with T376 history. |
| `evidence/t376-s3-8272a-deleted-data.md` | Verification owner | T376 S3 8272A Deleted-Data/Control-Mark path through retained DMA, IRQ and timing owners. Retain with T376 history. |
| `evidence/t376-s4-8272a-scan.md` | Verification owner | T376 S4 8272A Scan command path, marked-sector/SK handling, retained DMA/non-DMA cadence and DOR-cancellation proof. Retain with T376 history. |
| `evidence/t376-s5-task-closure-audit.md` | Closure audit | T376 S5 requirement-to-evidence audit and raw-only duplicate-CHRN stop record, resolved by the owner-selected support boundary in S6. Retain with T376 history. |
| `evidence/t376-s6-task-closure-audit.md` | Closure audit | T376 S6 resolves the stop under the owner-selected pure-IMG boundary, proves malformed-sidecar rejection, closes T376 and transfers physical-media limits to the final 5170 audit. Retain with T376 history. |
| `evidence/t377-s1-model339-final-l3-audit.md` | Closure audit | T377 S1 independently reconciles the frozen Model-339 requirement/component matrix and focused replay; its full-gate finding rejects premature L3 acceptance and assigns input/global-gate repair plus re-audit. Retain with T377 history. |
| `evidence/t378-s1-native-ingress-boundary-repair.md` | Verification owner | T378 S1 corrects native Win32 ingress proof to its layered production route, moves virtual-time callback vocabulary out of composition, and retains the Model-339 re-audit receiver. Retain with T378 history. |
| `evidence/t379-s1-model339-final-reaudit.md` | Closure audit | T379 S1 independently repeats the frozen Model-339 matrix after T378, records fresh full-gate/focused replay and the final deterministic-L3 acceptance. Retain with T379 history. |
| `evidence/t383-s1-model339-current-source-reaudit.md` | Closure audit | T383 S1 replays the frozen Model-339 matrix against the current source graph after T380 strict-start and later product changes, records 251/251 current-gate and focused replay proof, and makes the superseding deterministic-L3 decision. Retain with T383 history. |
| `evidence/t380-s1-session-profile-selection.md` | Verification owner | T380 S1 retained-Console profile chooser/direct selection, selected-session visibility, Model-339 constraint proof and artifact record. Retain with T380 history. |
| `evidence/t375-s18-external-time-trace.md` | Verification owner | T375 S18 explicit virtual-time trace event, focused proof, and persistent replay transfer. Retain with T375 closure evidence. |
| `evidence/t375-s17-model339-virtual-time.md` | Verification owner | T375 S17 Model-339 HLT virtual-time source binding, conversion/reset/default exclusion proof, and replay/board-timing transfer. Retain with T375 closure evidence. |
| `evidence/t375-s16-pit-pic-reference-bridge.md` | Verification owner | T375 S16 bounded 86Box-v6 PIT/PIC IRQ0 reference bridge, normalized checkpoint comparison, raw-log cleanup, and remaining timing receivers. Retain with T375 closure evidence. |
| `evidence/t366-s3-planar-parity-nmi.md` | Verification owner | T366 S3 Model 339 planar-RAM-parity source, port `61h` latch/control, `70h` mask, reset, and consumer-proof boundary. Retain with T366 history at task closure. |
| `evidence/t366-s4-planar-memory-parity.md` | Verification owner | T366 S4 512 KB planar-memory admission, shared RAM parity backing, low-memory ROM-alias boundary, reset and reconfiguration proof. Retain with T366 history at task closure. |
| `evidence/t366-s5-model-339-composition.md` | Verification owner | T366 S5 explicit Model 339 session selection, 80286/512 KB/parity/no-ATA topology, lifecycle suppression and retained-default proof. Retain with T366 history at task closure. |
| `evidence/t366-s6-model-339-cga-topology.md` | Verification owner | T366 S6 Model 339 CGA-only topology, VADP VRAM mapping, EGA absence and retained-default proof. Retain with T366 history at task closure. |
| `evidence/t366-s7-model-339-firmware-fdc-topology.md` | Verification owner | T366 S7 Model 339 abstract Rev.3 firmware slot and field-upgrade FDC topology proof. Retain with T366 history at task closure. |
| `evidence/t366-s8-fdc-service-timing-nonadmission.md` | Verification owner | T366 S8 FDC clock-domain non-admission and exact later receiver. Retain with T366 history at task closure. |
| `evidence/t366-s9-physical-time-nonadmission.md` | Verification owner | T366 S9 physical-time non-admission caused by successful unallocated 80286 timing publishers. Retain with T366 history at task closure. |
| `evidence/t366-s10-80286-unallocated-publisher-inventory.md` | Verification owner | T366 S10 direct 80286 fallback-publisher inventory and control/stack ledger-coverage static proof. Retain with T366 history at task closure. |
| `evidence/t366-s11-80286-group2-register-timing.md` | Verification owner | T366 S11 source-bounded 80286 `D0`/`D1` register-direct Group-2 timing and remaining-form transfers. Retain with T366 history at task closure. |
| `evidence/t366-s12-80286-group2-direct-memory-timing.md` | Verification owner | T366 S12 source-bounded 80286 `D0`/`D1` direct-address-memory Group-2 timing and remaining-form transfers. Retain with T366 history at task closure. |
| `evidence/t366-s13-80286-group2-ea-memory-timing.md` | Verification owner | T366 S13 source-bounded 80286 `D0`/`D1` effective-address memory Group-2 timing and count-form transfers. Retain with T366 history at task closure. |
| `evidence/t366-s14-80286-group2-count-timing.md` | Verification owner | T366 S14 source-bounded 80286 count-dependent Group-2 timing and masked-count proof. Retain with T366 history at task closure. |
| `evidence/t366-s15-80286-flags-control-timing.md` | Verification owner | T366 S15 fixed 80286 FLAGS-control timing and delivery/prefix transfers. Retain with T366 history at task closure. |
| `evidence/t366-s16-80286-xlat-timing.md` | Verification owner | T366 S16 source-backed 80286 successful unprefixed `XLAT` timing, focused semantic/publication proof, and retained boundary transfers. Retain with T366 history at task closure. |
| `evidence/t366-s17-80286-lahf-sahf-timing.md` | Verification owner | T366 S17 source-backed 80286 successful unprefixed `LAHF`/`SAHF` timing and retained semantic/boundary proof. Retain with T366 history at task closure. |
| `evidence/t366-s18-80286-sreg-store-timing.md` | Verification owner | T366 S18 source-backed 80286 successful register-direct `MOV Sreg to r16` timing and retained memory/load boundary transfers. Retain with T366 history at task closure. |
| `evidence/t366-s19-80286-sreg-store-memory-timing.md` | Verification owner | T366 S19 source-backed 80286 successful memory `MOV Sreg` timing with EA/odd-word proof and retained load boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s20-80286-sreg-load-real-timing.md` | Verification owner | T366 S20 source-backed real-mode 80286 `MOV Sreg,r/m16` timing with legal-target, EA/odd-word proof and retained protected-mode boundary. Retain with T366 history at task closure. |
| `evidence/t366-s21-80286-sreg-load-protected-timing.md` | Verification owner | T366 S21 source-backed protected-mode 80286 `MOV Sreg,r/m16` timing with isolated descriptor-context and EA/odd-word proof. Retain with T366 history at task closure. |
| `evidence/t366-s22-80286-les-lds-timing.md` | Verification owner | T366 S22 source-backed successful 80286 `LES/LDS r16,m16` fixed timing and retained fault/prefix boundary proof. Retain with T366 history at task closure. |
| `evidence/t366-s23-80286-sreg-stack-timing.md` | Verification owner | T366 S23 source-backed successful 80286 legacy segment-register PUSH/POP timing with retained selector, fault and prefix boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s24-80286-bound-timing.md` | Verification owner | T366 S24 source-backed successful 80286 `BOUND r16,m16&m16` timing with retained fault, prefix and delivery boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s25-80286-arpl-timing.md` | Verification owner | T366 S25 source-backed successful protected 80286 `ARPL r/m16,r16` timing with retained mode, fault, prefix and delivery boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s26-80286-verr-verw-timing.md` | Verification owner | T366 S26 source-backed successful protected 80286 `VERR/VERW r/m16` timing with retained mode, fault, prefix and delivery boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s27-80286-lar-timing.md` | Verification owner | T366 S27 source-backed successful protected 80286 `LAR r16,r/m16` timing with retained mode, fault, prefix and delivery boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s28-80286-lsl-timing.md` | Verification owner | T366 S28 source-backed successful protected 80286 `LSL r16,r/m16` timing with retained mode, fault, prefix and delivery boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s29-80286-smsw-timing.md` | Verification owner | T366 S29 source-backed successful 80286 `SMSW r/m16` timing with retained mode, fault, prefix and delivery boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s30-80286-sldt-str-timing.md` | Verification owner | T366 S30 source-backed successful protected 80286 `SLDT/STR r/m16` timing with retained mode, fault, prefix and delivery boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s31-80286-lmsw-timing.md` | Verification owner | T366 S31 source-backed successful 80286 `LMSW r/m16` timing with retained mode, privilege, fault, prefix and delivery boundaries. Retain with T366 history at task closure. |
| `evidence/t366-s32-closure-transfer-audit.md` | Closure audit | T366 closure/transfer matrix for accepted Model 339 baseline and 80286 timing work, with exact CPU, bus, device and L3 receivers; explicitly records 5170 model-L3 as not ready. |
| `evidence/t367-s1-vm-profile-contract-inventory.md` | Verification owner | T367 S1 complete core/VM/product/build CPU-profile selector inventory, bounded VM contract seam and explicit non-claims. Retain until T367 closure. |
| `evidence/t367-s2-vm-profile-contract-binding.md` | Verification owner | T367 S2 VM-owned CPU capability/timing contract binding, focused regression result and truthful full-gate blocker record. Retain until T367 closure. |
| `evidence/t368-s1-80286-retirement-route-inventory.md` | Verification owner | T368 S1 ordered 80286 successful-retirement classifier/publisher inventory, residual fallback classes and bounded source-led next mechanism plan. Retain with T368 history. |
| `evidence/t368-s2-80286-system-context-reconciliation.md` | Verification owner | T368 S2 80286 system-form authority/reachability reconciliation, VERR/VERW routing repair, fixture corrections and explicit protected-LMSW transfer. Retain with T368 history. |
| `evidence/t368-s3-80286-lmsw-context-reconciliation.md` | Verification owner | T368 S3 protected-LMSW fixture-state reconciliation, successful real/protected row proof, and retained CPU/L3 boundary. Retain with T368 history. |
| `evidence/t368-s4-80286-prefix-default-reachability.md` | Verification owner | T368 S4 residual 80286 prefix, system and default successful-retirement reachability ledger with the bounded S5--S7 receiver sequence. Retain with T368 history. |
| `evidence/t368-s5-80286-system-timing-reconciliation.md` | Verification owner | T368 S5 Intel Appendix-B reconciliation and successful-context proof for residual 80286 system rows; retains prefix/default and L3 receivers. Retain with T368 history. |
| `evidence/t368-s6-80286-prefix-reachability.md` | Verification owner | T368 S6 successful 80286 prefix reachability, existing-owner disposition and source-undefined/bus transfer record. Retain with T368 history. |
| `evidence/t368-s7-80286-retirement-closure-audit.md` | Verification owner | T368 S7 x87/WAIT/default and negative-route audit, complete 80286 successful-retirement ledger closure and exact downstream transfers. Retain with T368 history. |
| `evidence/t369-s1-pcat-bus-fact-route-ledger.md` | Verification owner | T369 S1 Model 339 Type 3 primary/secondary bus-fact disposition, full production-route sweep and bounded bus/device receiver plan. Retain with T369 history at task closure. |
| `evidence/t369-s2-pcat-hold-availability-reconciliation.md` | Verification owner | T369 S2 Intel/IBM HOLD, HLDA, READY, DMA, FDC and INTA source reconciliation, current execution-round gap and S3 mechanism transfer. Retain with T369 history at task closure. |
| `evidence/t369-s3-pcat-logical-hold-lifecycle.md` | Verification owner | T369 S3 logical 80286 DMA HOLD lifecycle, trace/reset proof, developer-artifact identity and explicit physical-timing transfers. Retain with T369 history at task closure. |
| `evidence/t369-s4-pcat-bus-stage-closure-audit.md` | Closure audit | T369 S4 bus-stage owner/route/trace/reset audit, artifact verification and exact device/phase/5170-L3 transfers. Retain with T369 history. |
| `evidence/t370-s1-pcat-device-service-owner-ledger.md` | Verification owner | T370 S1 selected Model-339 device service owner, source, lifecycle, timing-domain and exact receiver ledger. Retain with T370 history while the task is open. |
| `evidence/t370-s2-pit-pic-rtc-domain-reconciliation.md` | Verification owner | T370 S2 PIT/PIC/RTC source-to-domain reconciliation, retained lifecycle proof and explicit no-conversion decision. Retain with T370 history while the task is open. |
| `evidence/t370-s3-dma-fdc-domain-reconciliation.md` | Verification owner | T370 S3 dual-8237A/FDC request, terminal, IRQ, reset and controller-domain reconciliation with explicit non-admission of unsupported duration. Retain with T370 history while the task is open. |
| `evidence/t370-s4-kbc-keyboard-domain-reconciliation.md` | Verification owner | T370 S4 8042/keyboard command, FIFO, IRQ, lifecycle and project-domain reconciliation with explicit non-admission of unsupported controller or keyboard duration. Retain with T370 history while the task is open. |
| `evidence/t370-s5-planar-cga-transfer-audit.md` | Closure audit | T370 S5 selected planar-parity NMI and CGA/VADP reconciliation plus complete device-group transfer audit; retain with T370 history. |
| `evidence/t371-s1-model339-phase-owner-ledger.md` | Verification owner | T371 S1 Model-339 phase owner, source-limit, trace and downstream-S ledger; retain with T371 history while the task is open. |
| `evidence/t371-s2-cpu-bus-phase-boundary.md` | Verification owner | T371 S2 80286 retirement, fetch, memory/I/O and transaction phase-boundary reconciliation with no unsupported wait allocation. |
| `evidence/t371-s3-dma-pic-phase-composition.md` | Verification owner | T371 S3 DMA/HOLD, PIT/PIC and logical-acknowledgement phase composition with physical waveforms retained as transfers. |
| `evidence/t371-s4-device-phase-boundaries.md` | Verification owner | T371 S4 selected-device callback, reset and physical-clock-boundary reconciliation. |
| `evidence/t371-s5-phase-replay-transfer-audit.md` | Closure audit | T371 S5 deterministic replay, reset/cancellation and exact phase-transfer audit. |
| `evidence/t372-s1-model339-readiness-matrix.md` | Verification owner | T372 S1 component-by-component IBM Model-339 L3 readiness matrix and exact residual phase boundaries. |
| `evidence/t372-s2-reference-model-admissibility.md` | Verification owner | T372 S2 primary-source and owner-authorized 86Box/MAME/PCjs admissibility matrix; no incompatible reference configuration or scalar is admitted as a Model-339 board fact. |
| `evidence/t372-s3-pcjs-observation-qualification.md` | Verification owner | T372 S3 PCjs Model-339 configuration/asset qualification; public configuration controls do not form a policy-compliant physical-timing observation. |
| `evidence/t372-s4-model339-primary-fact-ledger.md` | Verification owner | T372 S4 Type-3 and controller primary-fact ledger; no raw chip or interface fact is misrepresented as a Model-339 project-domain scalar. |
| `evidence/t372-s5-local-rom-experiment-readiness.md` | Verification owner | T372 S5 owner-authorized local-ROM experiment readiness, external-asset containment and Model-339 configuration gate. |
| `evidence/t372-s6-reference-runtime-nonadmission.md` | Verification owner | T372 S6 external reference-runtime configuration result and non-admission; no output, trace, scalar, or Model-339 L3 conclusion is accepted. |
| `evidence/t372-s7-bochx-bridge-qualification.md` | Verification owner | T372 S7 bounded Bochx/Bochs bridge-gate qualification: the isolated manifest is valid, but the retired adapter is not currently executable or a platform/timing oracle. |
| `evidence/t372-s8-task-closure-transfer-audit.md` | Closure audit | T372 task-level Model-339 current-state closure matrix: 5170 L3 is not ready, with exact capability-ledger, functional, timing, final-audit, and excluded-debt receivers. |
| `evidence/t373-s1-current-support-inventory.md` | Verification owner | T373 S1 repository-side inventory of actual PC/AT descriptors, device owners, public/configurable paths, tests, unimplemented families, and exact ledger receivers. Retain while T373 is open. |
| `evidence/t373-s2-baseline-bom-source-ledger.md` | Verification owner | T373 S2 qualified primary-document classes and machine BOM/unknown-field matrix for Model 339, DeskPro Model 40 and PC/XT 5160-268. Retain while T373 is open. |
| `evidence/t373-s3-baseline-capability-classification.md` | Verification owner | T373 S3 classified machine/product capability ledger: functional state, concrete gap, earliest functional receiver and later timing/audit receiver for each selected or retained capability. Retain while T373 is open. |
| `evidence/t373-s4-task-closure-audit.md` | Closure audit | T373 task-level requirement/receiver audit: the baseline capability ledger is complete as planning, but 5170, DeskPro and XT remain not L3-ready. Retain with T373 history after closure. |
| `evidence/t374-s1-model339-functional-owner-inventory.md` | Verification owner | T374 S1 source/test inventory of selected Model-339 device owners, routes, proof boundaries, functional gaps and timing handoff. Retain while T374 is open. |
| `evidence/t374-s2-model339-functional-contract-matrix.md` | Verification owner | T374 S2 IBM-source functional contract comparison and first Model-339 repair selection: 8042 output-port pulse reset without a synthetic duration. Retain while T374 is open. |
| `evidence/t374-s3-8042-pulse-reset-repair.md` | Verification owner | T374 S3 owner-local 8042 F0h--FFh pulse-reset repair, fresh focused rebuild/replay and explicit timing transfer. Retain while T374 is open. |
| `evidence/t374-s4-fdc-functional-contract-audit.md` | Verification owner | T374 S4 source-labelled Model-339 FDC command/state audit, ready-transition attention-IRQ repair selection, baseline replay and exact timing transfers. Retain while T374 is open. |
| `evidence/t374-s5-fdc-ready-attention-repair.md` | Verification owner | T374 S5 source-backed Model-339 FDC Ready-transition attention IRQ / Sense-Interrupt repair, focused fresh replay and exact timing/command transfers. Retain while T374 is open. |
| `evidence/t374-s6-fdc-command-capability-audit.md` | Verification owner | T374 S6 source-labelled 8272A command-table/dispatcher audit, `VERSION` over-admission repair selection, and explicit Deleted/Scan/media transfers. Retain while T374 is open. |
| `evidence/t374-s7-fdc-version-invalid-repair.md` | Verification owner | T374 S7 source-backed 8272A `VERSION` over-admission removal, invalid-result regression and exact command/timing transfers. Retain while T374 is open. |
| `evidence/t333-s1-interactive-input-inventory.md` | Verification owner | T333 S1 retained Console/debugger direct-input inventory and S2 boundary. Retire into the T333 history record when the task closes. |
| `evidence/t333-s2-interactive-input-repair.md` | Verification owner | T333 S2 owner-local interactive-input repair and static/build evidence. Retire into the T333 history record when the task closes. |
| `evidence/t333-s3-interactive-input-proof.md` | Verification owner | T333 S3 owner-separated EOF/allocation-failure smoke design and expected proof. Retire into the T333 history record when the task closes. |
| `evidence/t335-s1-xasm-contract-inventory.md` | Verification owner | T335 S1 complete xasm public-entry, caller, capacity, failure-publication, and S2 migration inventory. Retire into T335 history at closure. |
| `evidence/t335-s2-xasm-migration.md` | Verification owner | T335 S2 bounded facade/caller migration and artifact verification evidence. Retire into T335 history at closure. |
| `evidence/t335-s3-xasm-contract-proof.md` | Verification owner | T335 S3 deterministic capacity and failure-atomicity proof. Retire into T335 history at closure. |
| `evidence/t337-s1-real-ud-delivery.md` | Verification owner | T337 S1 real-mode `#UD` vector-6 policy, producer proof, and mechanically bounded current-gate owner inventory. Retire into T337 history at task closure. |
| `evidence/t337-s2-shared-delivery-reconciliation.md` | Verification owner | T337 S2 cross-owner reconciliation of shared synchronous, software, external, TF, and task-debug delivery paths. Retire into T337 history at task closure. |
| `evidence/t338-s1-8086-80186-form-allocation.md` | Verification owner | T338 S1 exhaustive 8086/80186 primary-form, legacy-LOCK, and later-S allocation ledger. Retire into T338 history at task closure. |
| `evidence/t338-s2-legacy-alu-profile-matrix.md` | Verification owner | T338 S2 low-profile ALU/FLAGS/condition form, rejection, and legacy-LOCK crosswalk. Retire into T338 history at task closure. |
| `evidence/t338-s3-legacy-data-control-profile-matrix.md` | Verification owner | T338 S3 8086/80186 data, string, stack, real-control/interrupt, ordinary-I/O, and legacy-LOCK form/owner crosswalk. Retire into T338 history at task closure. |
| `evidence/t338-s4-80186-extension-profile-matrix.md` | Verification owner | T338 S4 80186-only primary extension, 8086 rejection, and legacy-LOCK crosswalk. Retire into T338 history at task closure. |
| `evidence/t338-s5-profile-close-audit.md` | Verification owner | T338 S5 complete 8086/80186 allocation, transfer, and legacy-LOCK closure audit. Retire into T338 history at task closure. |
| `evidence/t339-s1-80286-descriptor-transfer-allocation.md` | Verification owner | T339 S1 80286 descriptor/table, selector, gate, 16-bit frame/return, and TSS16 allocation ledger. Retire into T339 history at task closure. |
| `evidence/t339-s2-descriptor-system-word-matrix.md` | Verification owner | T339 S2 80286 descriptor-table and system-word form, atomicity, privilege-boundary, and configuration-gate evidence. Retire into T339 history at task closure. |
| `evidence/t339-s3-selector-cache-matrix.md` | Verification owner | T339 S3 80286 selector-query, table-selection, cache-materialization, and exact-transfer evidence. Retire into T339 history at task closure. |
| `evidence/t339-s4-protected-entry-gate-matrix.md` | Verification owner | T339 S4 80286 direct/gate/external entry, TSS16 outer-stack, frame, origin-order, and exact-transfer evidence. Retire into T339 history at task closure. |
| `evidence/t339-s5-protected-return-matrix.md` | Verification owner | T339 S5 80286 IRET/RETF frame-consumption, cache, atomicity, restored-IF, and exact-transfer evidence. Retire into T339 history at task closure. |
| `evidence/t339-s6-tss16-transition-matrix.md` | Verification owner | T339 S6 80286 TSS16 direct/task-gate/nested-return, validation, cache, fault-boundary, and exact-transfer evidence. Retire into T339 history at task closure. |
| `evidence/t339-s7-80286-descriptor-transfer-audit.md` | Verification owner | T339 S7 audit of all S2--S6 80286 descriptor-transfer owners, publication/fault boundaries, retained T328 policy, and T341--T342 transfers. Retire into T339 history at task closure. |
| `evidence/t340-s1-80386dx-form-state-allocation.md` | Verification owner | T340 S1 finite 80386DX form/state allocation, mechanism-owned S sequence, and current Queue receiver correction. Retire into T340 history at task closure. |
| `evidence/t340-s2-prefix-width-fsgs-reconciliation.md` | Verification owner | T340 S2 actual prefix, operand/address-size, FS/GS, and LOCK mechanism reconciliation with exact owner-proof and T341 transfer dispositions. Retire into T340 history at task closure. |
| `evidence/t340-s3-nonprivileged-0f-reconciliation.md` | Verification owner | T340 S3 metadata, dispatch, proof, and transfer reconciliation for every assigned non-privileged 80386DX `0F` family. Retire into T340 history at task closure. |
| `evidence/t340-s4-80386dx-form-closure-audit.md` | Verification owner | T340 S4 original-request, source/evidence, transfer, and task-close audit for the 80386DX form package. Retire into T340 history at task closure. |
| `evidence/t341-s1-80386dx-system-state-allocation.md` | Verification owner | T341 S1 complete privileged-state owner, reader/writer, validation-to-commit, proof, and transfer allocation ledger. Retire into T341 history at task closure. |
| `evidence/t341-s2-control-debug-table-reconciliation.md` | Verification owner | T341 S2 CR/DR/TR/LDT/table state-owner, form/privilege/publication, retained-proof, and external-transfer reconciliation. Retire into T341 history at task closure. |
| `evidence/t341-s3-vm86-task-paging-composition.md` | Verification owner | T341 S3 VM86 entry/return, task/TSS, paging, frame, stack, fault, and commit-boundary composition graph. Retire into T341 history at task closure. |
| `evidence/t341-s4-ordinary-debug-vector1.md` | Verification owner | T341 S4 ordinary 80386 DR6/DR7 matching, RF/TF/task-debug, and vector-1 delivery graph. Retire into T341 history at task closure. |
| `evidence/t341-s5-80386dx-system-state-closure-audit.md` | Verification owner | T341 S5 allocation-to-owner closure audit and explicit 80386DX external transfers. Retire into T341 history at task closure. |
| `evidence/t342-s1-80386dx-profile-closure-audit.md` | Verification owner | T342 S1 source/evidence residual table for final 80386DX profile closure. Retire into T342 history at task closure. |
| `evidence/t343-s1-four-profile-cross-closure.md` | Verification owner | T343 S1 final 8086/80186/80286/80386DX profile and state disposition ledger. Retire into T343 history at task closure. |
| `evidence/t344-code-quality-baseline-audit.md` | Verification owner | T344 full-tree code-quality baseline: clean-configuration, direct strict-compilation, current-gate registration, fixture-shape, and retained-debt findings. Retire into T344 history at task closure. |
| `evidence/t344-historical-fixture-shapes.md` | Verification owner | T344 S4 fixed direct-constructor fixture-shape inventory, shared-tail convergence, and retained admission boundaries. Retire into T344 history at task closure. |
| `evidence/t345-s1-direct-compilation-ownership.md` | Verification owner | T345 S1 whole-graph deferred direct-command ownership, warning-baseline, and out-of-matrix build finding. Retire into T345 history at task closure. |
| `evidence/t345-s3-production-ownership.md` | Verification owner | T345 S3 production direct-command strict-promotion and retained ownership/risk/admission ledger. Retire into T345 history at task closure. |
| `evidence/t346-s1-core-machine-device-l3-audit.md` | Verification owner | T346 S1 whole core-machine device, bus, port, reference-discipline, and L3-readiness ledger. Merge into T346 history at task closure. |
| `evidence/t346-s2-deterministic-timeline-foundation.md` | Verification owner | T346 S2 timeline, copied transaction checkpoint, reset/cancellation, and controller-migration foundation. Merge into T346 history at task closure. |
| `evidence/t346-s3-pic-pit-dma-arbitration.md` | Verification owner | T346 S3 PIC/PIT/DMA timeline arbitration, due-tick ordering, reset cancellation, and retained-controller transfer boundary. Merge into T346 history at task closure. |
| `evidence/t346-s4-rtc-storage-readiness.md` | Verification owner | T346 S4 RTC/FDC media-observation timeline migration, reset/order proof, and exact synchronous storage-service transfer. Merge into T346 history at task closure. |
| `evidence/t346-s5-input-display-timeline.md` | Verification owner | T346 S5 KBC/VADP timeline migration, reset/order proof, and copied host presentation/input boundary audit. Merge into T346 history at task closure. |
| `evidence/t346-s6-l3-closure-windows-handoff.md` | Verification owner | T346 S6 deterministic PC/AT L3 closure reconciliation and evidence-backed Windows readiness handoff. Retain with T346 history at task closure. |
| `evidence/t347-s1-storage-service-lifecycle.md` | Verification owner | Historical T347 S1 FDC/ATA command-service lifecycle, timeline-owner, caller/write, cancellation, and migration inventory. |
| `evidence/t347-s2-fdc-deferred-service.md` | Verification owner | Historical T347 S2 FDC pending-command and pending-completion lifecycle, readiness owner, cancellation sweep, and focused proof. |
| `evidence/t347-s3-ata-deferred-service.md` | Verification owner | Historical T347 S3 ATA PIO pending-command and sector-completion lifecycle, task-file capture, readiness owner, cancellation sweep, and VM proof. |
| `evidence/t347-s4-storage-reconciliation.md` | Verification owner | Historical T347 S4 retained FDC/ATA lifecycle, sole readiness owner, fixed service order, cancellation, and L3-boundary reconciliation. |
| `evidence/t348-s1-dual-8237a-gap-ledger.md` | Verification owner | T348 S1 dual-8237A/PC-AT DMA contract, ownership, source/proof gap ledger, and bounded S2--S4 receiver plan. Retain with T348 history at task closure. |
| `evidence/t348-s2-dma-port-page-layout.md` | Verification owner | T348 S2 shared PC/AT DMA page-boundary and peer-page-port repairs, byte/word layout matrix, and retained S3/S4 transfers. Retain with T348 history at task closure. |
| `evidence/t348-s3-dma-request-cascade.md` | Verification owner | T348 S3 PC/AT logical request, priority, cascade, controller-disable, and binding-scoped EOP contract. Retain with T348 history at task closure. |
| `evidence/t348-s4-dma-transaction-lifecycle.md` | Verification owner | T348 S4 PC/AT DMA validation-before-publication, M2M terminal/auto-init, reset, and retained consumer/timeline reconciliation. Retain with T348 history at task closure. |
| `evidence/t349-s1-pcat-pic-compliance-ledger.md` | Verification owner | T349 S1 Intel 8259A/PC/AT dual-PIC manual-to-source-to-proof ledger and bounded S2--S4 receiver plan. Retain with T349 history at task closure. |
| `evidence/t349-s2-pcat-pic-command-priority.md` | Verification owner | T349 S2 dual-8259A command, priority, cascade selection, and acknowledgement reconciliation. Retain with T349 history at task closure. |
| `evidence/t349-s3-pcat-pic-ocw3.md` | Verification owner | T349 S3 OCW3 poll, status-read, special-mask, and SFNM state-machine reconciliation. Retain with T349 history at task closure. |
| `evidence/t349-s4-pcat-pic-lifecycle.md` | Verification owner | T349 S4 PIC source lifecycle, level/cascade composition, deterministic-L3 spurious boundary, and producer reset/finalize reconciliation. Retain with T349 history at task closure. |
| `evidence/t350-s1-pcat-platform-signals-ledger.md` | Verification owner | T350 S1 8254/MC146818/IBM-PC/AT platform-signal owner, proof, lifecycle, and receiver ledger. Retain with T350 history at task closure. |
| `evidence/t350-s2-pit-irq0.md` | Verification owner | T350 S2 retained 8254 counter, output, channel-0 IRQ0, and lifecycle reconciliation. Retain with T350 history at task closure. |
| `evidence/t350-s3-rtc-cmos.md` | Verification owner | T350 S3 MC146818 calendar, event/IRQ8, CMOS adapter, lifecycle, and deterministic-readiness reconciliation. Retain with T350 history at task closure. |
| `evidence/t350-s4-pcat-nmi-decision.md` | Verification owner | T350 S4 IBM PC/AT NMI producer decision, source/consumer sweep, and exact deferred admission boundary. Retain with T350 history at task closure. |
| `evidence/t351-s1-kbc-aux-ledger.md` | Verification owner | T351 S1 8042/controller/keyboard/AUX manual-to-source-to-proof ledger and S2--S5 receiver plan. Retain with T351 history at task closure. |
| `evidence/t351-s2-kbc-controller.md` | Verification owner | T351 S2 selected IBM 8042 controller command, FIFO, IRQ, self-test, output-port, and lifecycle reconciliation. Retain with T351 history at task closure. |
| `evidence/t351-s3-keyboard-device.md` | Verification owner | T351 S3 selected AT keyboard command, response-history, FIFO, typematic, IRQ1, and lifecycle reconciliation. Retain with T351 history at task closure. |
| `evidence/t351-s4-aux-device.md` | Verification owner | T351 S4 selected compatible AUX command, report, IRQ12, delay, ingress, and explicit advanced-protocol transfer. Retain with T351 history at task closure. |
| `evidence/t351-s5-kbc-lifecycle.md` | Verification owner | T351 S5 combined one-FIFO controller/keyboard/AUX promotion, source-IRQ lifecycle, reset/finalize, and retained-transfer closure. Retain with T351 history at task closure. |
| `evidence/t352-s1-digital-video-ledger.md` | Verification owner | T352 S1 selected CGA/EGA VADP register, aperture, raster, timeline, copied-frame, proof, and S2--S5 transfer ledger. Retain with T352 history at task closure. |
| `evidence/t352-s2-vadp-register-raster.md` | Verification owner | T352 S2 selected VADP callback, CRTC-bound, raster/status, reset/timeline, and copied-consumer mechanism audit. Retain with T352 history at task closure. |
| `evidence/t352-s3-cga-digital-path.md` | Verification owner | T352 S3 selected CGA text/graphics mode, interleaved aperture, palette, CRTC, copied-frame, and unselected-CRTC transfer evidence. Retain with T352 history at task closure. |
| `evidence/t352-s4-ega-planar-path.md` | Verification owner | T352 S4 selected EGA planar registration, aperture/latch/write, 320/640 capture, reset/copy, and exact transfer evidence. Retain with T352 history at task closure. |
| `evidence/t352-s5-display-composition.md` | Verification owner | T352 S5 selected cross-mode/reset/timeline/mailbox composition, artifact, and task-closure evidence. Retain with T352 history at task closure. |
| `evidence/t353-s1-pcat-port-topology-ledger.md` | Verification owner | T353 S1 selected PC/AT profile-to-composition-to-core port, route, lifecycle, and receiver ledger. Retain with T353 history at task closure. |
| `evidence/t353-s2-profile-topology-contract.md` | Verification owner | T353 S2 selected direction-aware PC/AT port-leaf, route, validation, and session-registry proof. Retain with T353 history at task closure. |
| `evidence/t353-s3-pcat-peripheral-admission-decision.md` | Verification owner | T353 S3 repository corpus/contract audit and exact no-owner transfer for port-`61h` PPI/speaker and related optional PC/AT interfaces. Retain with T353 history at task closure. |
| `evidence/t353-s4-pcat-composition-closure.md` | Verification owner | T353 S4 selected PC/AT session reset, topology, deterministic timeline, firmware-visible reset, and exact-transfer closure proof. Retain with T353 history at task closure. |
| `evidence/t354-s1-l3-transaction-timing-ledger.md` | Verification owner | T354 S1 selected CPU/DMA/device transaction, timing, lifecycle, trace, and S2--S4 allocation ledger. Retain with T354 history at task closure. |
| `evidence/t354-s2-transaction-owner.md` | Verification owner | T354 S2 core-local selected CPU/DMA synchronous transaction-owner, validation-to-commit/cancel/reset/trace sweep, focused proof, and S3/S4 transfer boundary. Retain with T354 history at task closure. |
| `evidence/t354-s3-competition.md` | Verification owner | T354 S3 deterministic CPU/DMA/PIT/PIC/FDC/HDC competition ordering, selected ownership/visibility boundary, focused trace proof, and S4 transfer. Retain with T354 history at task closure. |
| `evidence/t354-s4-selected-l3-closure.md` | Verification owner | T354 S4 selected-L3 lifecycle, reset/trace, consumer proof, final ledger, and exact physical-fidelity transfers. Retain with T354 history at task closure. |
| `evidence/t355-s1-readiness-ledger.md` | Verification owner | T355 S1 existing Windows checkpoint/probe, media, CPU/device/L3 prerequisite, host-observation, and ordered-receiver ledger. Retain with T355 history at task closure. |
| `evidence/t355-s2-opt-in-checkpoint-harness.md` | Verification owner | T355 S2 explicit BYOB HDD/INT13 checkpoint invocation, current-gate exclusion, absent-input proof, and host-observation boundary. Retain with T355 history at task closure. |
| `evidence/t355-s3-hdd-int13-checkpoint.md` | Verification owner | T355 S3 approved local HDD/INT13 checkpoint identity/result, host-observation limitation, and precise transfer ledger. Retain with T355 history at task closure. |
| `evidence/t355-s4-readiness-reconciliation.md` | Verification owner | T355 S4 four-probe, provenance, current-gate, device/timing-transfer, and task-closure reconciliation. Retain with T355 history at task closure. |
| `evidence/t356-s1-m5-device-l3-closure-ledger.md` | Verification owner | T356 S1 full current core-machine owner, evidence, timing/reset, current-gate, and deferred-receiver ledger. Retain with T356 history at task closure. |
| `evidence/t356-s2-receiver-plan.md` | Verification owner | T356 S2 timing dependency order and exact retained device/product receiver plan. Retain with T356 history at task closure. |
| `evidence/t356-s3-m5-closure-reconciliation.md` | Verification owner | T356 S3 final M5 closure eligibility decision, source/evidence/debt/Queue sweep, and explicit M5-open transfer. Retain with T356 history at task closure. |
| `evidence/t357-s1-instruction-timing-contract.md` | Verification owner | T357 S1 source-to-form timing contract, elapsed-time ownership inventory, primary-reference assumptions, selected S2 corpus, and physical-timing transfers. Retain with T357 history at task closure. |
| `evidence/t357-s2-cpu-timing-preview-plan.md` | Verification owner | T357 S2 CPU-owned nonpublishing lexical-preview mechanism, fetch/transaction/paging boundary inventory, and timing-ledger prerequisite. Retain with T357 history at task closure. |
| `evidence/t357-s3-80386-instruction-timing-ledger.md` | Verification owner | T357 S3 immutable selected-80386 source-clock ledger, retirement owner, compatibility transfer, `Jcc` preview, `REP MOVSB` continuation, and focused proof. Retain with T357 history at task closure. |
| `evidence/t357-s4-8086-instruction-timing-ledger.md` | Verification owner | T357 S4 selected-8086 source-clock ledger, Table 2-20/2-21 additions, retirement owner, compatibility transfer, and focused proof. Retain with T357 history at task closure. |
| `evidence/t357-s5-80186-instruction-timing-ledger.md` | Verification owner | T357 S5 selected-80186 Table 1-16 ledger, shared 16-bit construction with profile-local source contracts, compatibility transfer, and focused proof. Retain with T357 history at task closure. |
| `evidence/t357-s6-80286-instruction-timing-ledger.md` | Verification owner | T357 S6 selected-80286 Appendix-B ledger, distinct EA/odd-word construction, explicit Appendix-B source-selection rule, focused proof, and timing transfers. Retain with T357 history at task closure. |
| `evidence/t357-s7-80386-protected-io-timing.md` | Verification owner | T357 S7 Appendix-B selected protected/permission-map ordinary port-I/O ledger, VM86 shared-owner repair, focused proof, and timing transfers. Retain with T357 history at task closure. |
| `evidence/t357-s8-cross-profile-closure-audit.md` | Verification owner | T357 S8 finite four-profile instruction-timing corpus, one-owner, Appendix-B/TODO, transfer, gate, and artifact closure audit. Retain with T357 history at task closure. |
| `evidence/t359-s1-four-profile-instruction-timing-inventory.md` | Verification owner | T359 S1 complete primary/secondary/profile/classifier timing-disposition inventory, ordered mechanism receivers, and physical/source-transfer boundary. Retain with T359 history at task closure. |
| `evidence/t359-s2-four-profile-arithmetic-data-source-ledger.md` | Verification owner | T359 S2 primary arithmetic, FLAGS, data, ModRM/EA, and Group-3 source ledger, normalized classifier rules, source maximum, and T360 range-only transfer. Retain with T359 history at task closure. |
| `evidence/t359-s4-four-profile-string-io-source-ledger.md` | Verification owner | T359 S4 string, repeat, and ordinary-I/O source ledger, unified successful-retirement classifier, and T360 source transfer. Retain with T359 history at task closure. |
| `evidence/t359-s5-80386-secondary-source-ledger.md` | Verification owner | T359 S5 80386 non-privileged secondary-integer source ledger, shared successful-retirement classifier, and S6/T360 transfer boundary. Retain with T359 history at task closure. |
| `evidence/t359-s6-privileged-source-ledger.md` | Verification owner | T359 S6 80286/80386 privileged-form source ledger, one successful-retirement classifier, and exact T360/cycle-exact transfer boundary. Retain with T359 history at task closure. |
| `evidence/t359-s7-complete-instruction-timing-closure-audit.md` | Verification owner | T359 S7 whole-corpus closure audit: selected source owners, one publisher, exact T360/physical/cycle-exact/x87 transfers, and no-L3-overclaim decision. Retain with T359 history. |
| `evidence/t360-s1-four-profile-source-authority-consumer-inventory.md` | Verification owner | T360 S1 Intel-manual edition, timing-consumer, conflict and later-subtask inventory. It is authority reconciliation evidence, not a timing table. |
| `evidence/t360-s2-80286-nop-authority-precedence.md` | Verification owner | T360 S2 primary-source precedence, current `NOP = 3` consumer sweep, and bounded table/prose revisit transfer. Retain with T360 history at task closure. |
| `evidence/t360-s3-8086-80186-range-form-disposition.md` | Verification owner | T360 S3 source-range disposition for 8086/80186 dynamic arithmetic and exact formula admission transfer. Retain with T360 history at task closure. |
| `evidence/t360-s4-80286-80386-contextual-source-disposition.md` | Verification owner | T360 S4 complete 80286/80386 source-context, classifier, and exact-transfer disposition. Retain with T360 history at task closure. |
| `evidence/t360-s5-four-profile-timing-source-closure-audit.md` | Verification owner | T360 S5 task-level authority, consumer, transfer, and no-L3-overclaim closure audit. Retain with T360 history at task closure. |
| `evidence/t361-s1-legacy-dynamic-arithmetic-authority-audit.md` | Verification owner | T361 S1 primary-source, consumer, and observation-decision audit for legacy dynamic arithmetic timing. Retain with T361 history at task closure. |
| `evidence/t361-s2-legacy-dynamic-arithmetic-cross-reference.md` | Verification owner | T361 S2 owner-approved Bochs, PCjs, PC110-EMU, and public-source triangulation; records why it yields no admissible legacy formula and preserves the hardware-observation transfer. Retain with T361 history at task closure. |
| `evidence/t361-s3-synchronous-fault-retirement-audit.md` | Verification owner | T361 S3 model-derived dynamic-arithmetic and synchronous-fault execution-round audit. Retain with T361 history at task closure. |
| `evidence/t361-s4-80286-nop-source-consumer-audit.md` | Verification owner | T361 S4 Intel 210498-005 page/context decision, single-owner consumer sweep, and resolved 80286 `NOP` source-conflict record. Retain with T361 history at task closure. |
| `evidence/t362-s1-legacy-timing-normalization-ledger.md` | Verification owner | T362 S1 Intel/MAME source-domain, accounting-boundary, normalization-eligibility, and fallback-owner ledger. Retain with T362 history at task closure. |
| `evidence/t362-s2-legacy-timing-normalization-acceptance.md` | Verification owner | T362 S2 private immediate-IMUL normalization table, regression, artifact, and S3-handoff acceptance record. Retain with T362 history at task closure. |
| `evidence/t362-s3-closure-audit-findings.md` | Verification owner | T362 S3 independent allocation audit and T344 full-gate maintenance findings resolved within S3. Retain with T362 history at task closure. |
| `evidence/t362-s3-legacy-timing-normalization-closure-audit.md` | Verification owner | T362 S3 allocated/residual-row, verifier-maintenance, artifact, and full-gate task-closure audit. Retain with T362 history. |
| `evidence/t363-s1-complete-instruction-timing-inventory.md` | Verification owner | T363 S1 complete dispatch/profile/source-owner inventory, explicit transfers, and ordered mechanism-unit admission record. Retain with T363 history at task closure. |
| `evidence/t363-s2-arithmetic-data-reconciliation.md` | Verification owner | T363 S2 primary arithmetic/data source-owner reconciliation and no-runtime-change acceptance record. Retain with T363 history at task closure. |
| `evidence/t363-s3-control-stack-reconciliation.md` | Verification owner | T363 S3 successful control/stack source-owner reconciliation and explicit privileged/delivery transfers. Retain with T363 history at task closure. |
| `evidence/t363-s4-string-io-reconciliation.md` | Verification owner | T363 S4 string/repeat/ordinary-I-O source-owner reconciliation, repeat-state publication, explicit source/physical transfers, and full-gate record. Retain with T363 history at task closure. |
| `evidence/t363-s5-secondary-prefix-reconciliation.md` | Verification owner | T363 S5 80386 secondary-integer and prefix/width source-owner reconciliation with privileged and physical transfers. Retain with T363 history at task closure. |
| `evidence/t363-s6-privileged-reconciliation.md` | Verification owner | T363 S6 privileged/system source-owner reconciliation with 80286, delivery, and physical transfers retained explicitly. Retain with T363 history at task closure. |
| `evidence/t363-s7-complete-instruction-timing-closure-audit.md` | Verification owner | T363 task-level complete instruction-retirement timing corpus allocation, receiver, verification, and no-L3-overclaim closure audit. Retain with T363 history. |
| `evidence/t364-s1-pcat-device-completeness-ledger.md` | Verification owner | T364 S1 selected PC/AT component, port/route, lifecycle/timing-owner, absence, and earliest-receiver ledger. Retain with T364 history at task closure. |
| `evidence/t364-s2-pcat-device-completeness-closure-audit.md` | Verification owner | T364 task-level selected-PC/AT component/route/owner/receiver completeness closure audit. Retain with T364 history. |
| `evidence/t365-s1-pcat-nmi-source-decision.md` | Verification owner | T365 S1 IBM PC/AT NMI candidate, mask/delivery, profile-input and truthful non-admission decision. Retain with T365 history at task closure. |
| `evidence/t365-s2-pcat-nmi-nonadmission-closure-audit.md` | Verification owner | T365 task-level PC/AT NMI non-admission, singular receiver, and downstream L3 blocker audit. Retain with T365 history. |
| `evidence/t366-s1-pcat-bus-profile-route-inventory.md` | Verification owner | T366 S1 selected-PC/AT board/profile source and CPU/DMA/device route inventory, with explicit non-admission pending an owner-selected physical target and corpus. Retain with T366 history while the task is open. |
| `evidence/t366-s2-5170-profile-lock.md` | Verification owner | T366 S2 exact IBM 5170 Model 339/Type 3 field configuration, source boundary, non-asset ROM constraint, project-owned probe-corpus design, NMI handoff, MFM/ST-506 receiver and excluded-device receivers. Retain with T366 history while the task is open. |
| `evidence/t374-s8-fdc-deleted-media-contract-audit.md` | Verification owner | T374 S8 8272A Deleted-Data address-mark contract, complete provider/consumer migration sweep, raw-image persistence boundary, and ordered shared-media/FDC receivers. Retain with T374 history. |
| `evidence/t374-s9-media-address-mark-contract.md` | Verification owner | T374 S9 shared normal/deleted logical-sector address-mark capability, provider migration, raw-image unsupported boundary, and focused proof. Retain with T374 history. |
| `evidence/t374-s10-raw-img-address-mark-boundary.md` | Verification owner | T374 S10 owner-selected raw-IMG-only floppy boundary, complete persistence lifecycle sweep, and explicit deferred 765 Deleted/Control-Mark plus independently deferred Scan command work. Retain with T374 history. |
| `evidence/t374-s11-model339-cga-functional-audit.md` | Verification owner | T374 S11 selected digital-CGA port/mode/snapshot/consumer audit and bounded write-only port-read repair selection. Retain with T374 history. |
| `evidence/t374-s12-cga-write-only-port-repair.md` | Verification owner | T374 S12 selected CGA write-only port-direction correction, EGA preservation, caller sweep and focused proof. Retain with T374 history. |
| `evidence/t374-s13-cga-6845-register-audit.md` | Verification owner | T374 S13 IBM/Motorola CGA 6845 register matrix, selected cursor/start proof and geometry/light-pen transfer boundary. Retain with T374 history. |
| `evidence/t374-s14-cga-ega-crtc-index-gate.md` | Verification owner | T374 S14 Model-339 CGA rejection and EGA retention of CRTC index `13h`. Retain with T374 history. |
| `evidence/t374-s15-model339-platform-controller-functional-audit.md` | Verification owner | T374 S15 source-labelled Model-339 PIC/PIT/DMA/RTC functional matrix, focused replay and default-EGA VADP profile-direction regression transfer. Retain with T374 history. |
| `evidence/t374-s16-default-ega-vadp-direction-repair.md` | Verification owner | T374 S16 default-PC/AT VADP descriptor-direction correction, complete handler/leaf sweep and focused Model-339/EGA regression proof. Retain with T374 history. |
| `evidence/t374-s17-model339-kbc-keyboard-functional-audit.md` | Verification owner | T374 S17 Model-339 8042/101-key keyboard function matrix, IRQ1-only owner sweep, source boundary and native-Set-2/translation repair selection. Retain with T374 history. |
| `evidence/t374-s18-native-keyboard-input-boundary.md` | Verification owner | T374 S18 native keyboard-to-8042 production boundary, Set-2/Set-1 translation scope, caller sweep and focused proof. Retain with T374 history. |
| `evidence/t374-s19-task-closure-audit.md` | Verification owner | T374 S19 selected-device functional closure, raw-IMG 765 boundary, timing receiver and no-L3 audit. Retain with T374 history. |
| `evidence/t375-s10-crtc-raster-admission.md` | Verification owner | T375 S10 MC6845 R0--R9 primary-contract audit, current VADP sweep, logical-raster implementation receiver and retained physical-clock transfer. Retain with T375 closure evidence. |
| `evidence/t375-s11-cga-logical-raster.md` | Verification owner | T375 S11 primary-source CGA R0--R7/R9 logical-raster owner, reset/status/snapshot proof, EGA preservation and retained physical-clock transfer. Retain with T375 closure evidence. |
| `evidence/t375-s12-model339-cga-identity-ledger.md` | Verification owner | T375 S12 IBM 1504910-compatible Model-339 CGA identity, qualified 86Box/PCjs reference boundary and exact physical-timing transfers. Retain with T375 closure evidence. |
| `evidence/t375-s13-model339-cga-reference-contract.md` | Verification owner | T375 S13 bounded 86Box-v6.0 secondary CGA cadence contract, Model-339 VADP rational publisher proof, and retained physical/reference-runtime transfers. Retain with T375 closure evidence. |
| `evidence/t375-s14-model339-cga-phase-crosswalk.md` | Verification owner | T375 S14 primary-versus-qualified-86Box CGA phase/status crosswalk, no-repair disposition, and retained physical-board transfers. Retain with T375 closure evidence. |
| `evidence/t375-s15-model339-rev3-cga-defaults.md` | Verification owner | T375 S15 selected Rev.3 Model-339 CGA default CRTC programming, generic-EGA containment, and retained physical transfers. Retain with T375 closure evidence. |
| `evidence/t375-s9-input-boundary.md` | Verification owner | T375 S9 production host-versus-attached-device input boundary, caller sweep, focused proof and retained timing transfer. Retain with T375 closure evidence. |
| `evidence/t375-s8-model339-cga-clock-reconciliation.md` | Verification owner | T375 S8 IBM CGA clock/status source reconciliation, bit-0 buffer-access repair, focused CGA/EGA proof and exact raster transfer. Retain with T375 closure evidence. |
| `evidence/t375-s7-model339-callback-clock-ledger.md` | Verification owner | T375 S7 complete Model-339 callback/domain/service ledger, reset/HLT source boundary, static verifier and exact timing transfers. Retain with T375 closure evidence. |
| `evidence/t375-s6-model339-virtual-time-source-binding.md` | Verification owner | T375 S6 VM-session virtual-source descriptor, active-wait gate, reset/rebase lifecycle, exact elapsed-time proof and retained host-source transfer. Retain with T375 closure evidence. |
| `evidence/t375-s5-model339-virtual-time-policy.md` | Verification owner | T375 S5 composition-owned injected virtual-source policy, host-sleep rejection, lifecycle matrix and S6 implementation contract. Retain with T375 closure evidence. |
| `evidence/t375-s4-explicit-machine-time.md` | Verification owner | T375 S4 sole production virtual-source-time publication, halted re-retirement repair, focused replay and composition-policy transfer. Retain with T375 closure evidence. |
| `evidence/t375-s3-model339-nonretirement-time-inventory.md` | Verification owner | T375 S3 shared time-publisher, HLT/host-loop, reset and device-consumer audit, with a bounded explicit virtual-time repair receiver. Retain with T375 closure evidence. |
| `evidence/t375-s2-model339-rtc-pit-clock-contract.md` | Verification owner | T375 S2 primary-source Model-339 RTC/PIT rational clock contract, composition/reset proof, and retained board/phase transfer boundary. Retain with T375 closure evidence. |
| `evidence/t375-s1-model339-timing-inventory.md` | Verification owner | T375 S1 Model-339 source-labelled timing inventory, current generic-ratio audit, primary RTC repair selection, and bounded PIT/DMA/FDC/KBC/CGA receivers. Retain with T375 closure history. |
| `operations/` | Execution, source, and release owners | Toolchain, policy, templates, release procedure, and closure material. |
| `research/` | Source owner | Provenance, external references, and non-product research. |
| `history/` | Documentation owner | Read-only legacy and M5 migration/roadmap evidence. |

| `evidence/td-s105-tiered-deskpro-receiver-ledger.md` | Verification owner | Td S105 maps the five retained T398 DeskPro receivers to labelled original/reference-derived/generic-AT inputs, existing owners, tests and T406 admission. Retain until all listed receivers are closed or transferred by a later DeskPro closure audit. |
| `evidence/td-s107-deskpro-timing-queue-reconciliation.md` | Documentation owner | Td S107 retires the completed tiered-fallback candidate, promotes the DeskPro physical-cycle program, and records its six tier-labelled receivers plus independent re-audit. |

| `evidence/t406-s1-kbc-serial-cadence.md` | Verification owner | T406 S1 generic-AT KBC serial delivery cadence, Model-40 binding, focused/full gate evidence and physical/L3 transfer. Retain with T406 history. |

| `evidence/t407-s1-hdc-phase-acceptance.md` | Verification owner | T407 accepts the existing Core HDC generic-AT pending command/sector phase contract and retains Compaq physical/L3 transfer. Retain with T407 history. |

| `evidence/t408-s1-original-d4-memory-timing-admission.md` | Verification owner | T408 records the original D4 row-hit/miss timing source, proves why current logical transactions cannot safely receive its scalar, and transfers the external-cycle/row-decoder prerequisite. Retain with T408 history. |

| `evidence/t409-s1-cpu-memory-provenance.md` | Verification owner | T409 S1 classifies Core CPU memory transactions by prefetch, instruction fetch, data, and page-table walk/writeback source, with focused/full proof and no physical D4 timing claim. Retain with T409 history. |

| `evidence/t410-s1-cpu-external-cycle.md` | Verification owner | T410 S1 adds a Core CPU external-cycle observation lifecycle around classified physical accesses without publishing physical timing. Retain with T410 history. |

| evidence/t412-s1-external-read-locality.md | Verification owner | T412 S1 adds the Model-40-bound generic-AT prefetch-locality bridge, with exact D4 PAL timing retained as a transfer. Retain with T412 history. |

| evidence/t412-s2-external-read-locality-closure-audit.md | Closure audit | T412 S2 reviews the generic-AT bridge, its Core/VM ownership and full-gate proof, and retains exact D4 physical receivers. Retain with T412 history. |

| evidence/t411-s1-cpu-prefetch-window.md | Verification owner | T411 S1 makes the Core 15-byte instruction-prefetch window persistent with control-transfer and reset invalidation, while retaining D4 timing as unbound. Retain with T411 history. |
| evidence/t411-s2-prefetch-closure-audit.md | Closure audit | T411 S2 verifies the single Core prefetch lifecycle and transfers every D4 physical-cycle receiver without an L3 claim. Retain with T411 history. |

| evidence/t413-s1-external-write-locality.md | Verification owner | T413 S1 extends the generic locality bridge to committed CPU writes, backed by original D4 write-cycle facts but retaining exact PAL phases as a transfer. Retain with T413 history. |

| evidence/t413-s2-external-write-locality-closure-audit.md | Closure audit | T413 S2 confirms Core/VM ownership, focused/full proof and transferred exact D4 phases. Retain with T413 history. |

| evidence/t414-s1-data-read-locality.md | Verification owner | T414 S1 extends the generic locality bridge to committed CPU data reads and transfers exact D4 physical phases/page walks. Retain with T414 history. |

| evidence/t414-s2-data-read-locality-closure-audit.md | Closure audit | T414 S2 confirms bounded data-read scope and transfers page walks. Retain with T414 history. |

| evidence/t415-s1-page-walk-locality.md | Verification owner | T415 S1 extends the bounded generic-AT locality receiver to committed page-table reads/writebacks and records the adjacent CR0/CR3 prefetch-context repair; exact D4 phases remain transferred. Retain with T415 history. |

| evidence/t415-s2-page-walk-locality-closure-audit.md | Closure audit | T415 S2 independently closes the generic-AT page-walk locality receiver, corrects CR0 PG/CR3 scope, and transfers CPU/DMA page retention. Retain with T415 history. |

| evidence/t416-s1-dma-hold-locality.md | Verification owner | T416 S1 adds a generic-AT DMA HOLD locality invalidation policy based on D4 HOLD/HLDA topology, while retaining all physical phase claims. Retain with T416 history. |

| evidence/t416-s2-dma-hold-locality-closure-audit.md | Closure audit | T416 S2 independently closes the generic-AT DMA HOLD locality boundary and transfers physical D4 DMA/refresh phases. Retain with T416 history. |

| evidence/t417-s1-refresh-locality.md | Verification owner | T417 S1 binds the D4 counter-1 refresh low pulse to the generic-AT locality boundary and transfers physical D4 refresh phases. Retain with T417 history. |

| evidence/t417-s2-refresh-locality-closure-audit.md | Closure audit | T417 S2 independently closes the D4-bound generic-AT refresh locality boundary and transfers physical D4 refresh phases. Retain with T417 history. |

| evidence/t418-s1-instruction-boundary-locality.md | Verification owner | T418 S1 adds a conservative generic-AT instruction-boundary locality invalidation and transfers physical D4 overlap timing. Retain with T418 history. |

| evidence/t418-s2-instruction-boundary-locality-closure-audit.md | Closure audit | T418 S2 independently closes the generic-AT instruction-boundary locality boundary and transfers D4 overlap timing. Retain with T418 history. |

| evidence/t419-s1-d4-dma-no-wait-arbitration.md | Verification owner | T419 S1 qualifies the existing DMA transaction route under actual D4 composition against the original no-wait memory-cycle property, without claiming waveform timing. Retain with T419 history. |

| evidence/t419-s2-d4-dma-no-wait-closure-audit.md | Closure audit | T419 S1 independently closes the high-level D4 DMA no-extra-wait receiver and transfers physical DMA phases. Retain with T419 history. |

| evidence/t419-s2-d4-dma-grant-wait.md | Verification owner | T419 S2 selects a discrete one-quantum DMA grant delay for Model-40 from original D3PE material, without claiming DCLK calibration. Retain with T419 history. |
| evidence/t419-s2-d4-dma-grant-wait-closure-audit.md | Closure audit | T419 S2 closes the discrete D4 DMA grant-wait bridge and transfers physical phase timing. Retain with T419 history. |

| evidence/t419-s3-d4-dma-busready.md | Verification owner | T419 S3 adds the original-source D4 DMA BUSRDY gate through the sole Core DMA transaction route and transfers waveform, refresh, and device binding details. Retain with T419 history. |

| evidence/t419-s3-d4-dma-busready-closure-audit.md | Closure audit | T419 S3 closes the discrete original-source D4 DMA BUSRDY bridge and transfers remaining physical arbitration. Retain with T419 history. |

| evidence/t419-s4-d4-refresh-hold.md | Verification owner | T419 S4 adds the original-source D4 refresh-request-to-hold bridge through the sole Core arbitration route and transfers physical timing and electrical details. Retain with T419 history. |

| evidence/t419-s4-d4-refresh-hold-closure-audit.md | Closure audit | T419 S4 closes the discrete D4 refresh hold bridge and transfers remaining physical L3 work. Retain with T419 history. |

| evidence/t419-s5-external-cycle-overlap.md | Verification owner | T419 S5 replaces inferred logical locality with a single Core explicit external-cycle/prefetch-overlap contract, binds Model-40, audits disabled IBM 5170 reuse, repairs stopped-state write prefetch coherence, and transfers the physical producer/phase boundary. Retain with T419 history. |

| evidence/t419-s5-external-cycle-overlap-closure-audit.md | Closure audit | T419 S5 closes the original-source 2 KiB external-cycle overlap receiver with one Core owner and transfers the asynchronous physical producer and phase work. Retain with T419 history. |

| evidence/t419-s6-prefetch-producer-transfer.md | Transfer record | T419 S6 verifies that the present synchronous Core prefetch lifecycle cannot publish a physical asynchronous overlap declaration; it retains one Core-owned producer prerequisite and the shared Model-40/IBM-5170 configuration route. Retain with T419 history. |

| evidence/t419-s7-task-closure-audit.md | Closure audit | T419 S7 closes the bounded D4 discrete timing task without a Model-L3 claim and transfers its asynchronous physical producer and phase prerequisites. Retain with T419 history. |

| evidence/t421-s1-d4-speaker-line.md | Verification owner | T421 S1 records the original-source DeskPro logical port-61h/PIT-channel-2 speaker line, its Core owner, Model-40 selection and IBM 5170 reuse; acoustic/PPI breadth remains transferred. Retain with T421 history. |
| evidence/t421-s2-port-b-exclusivity.md | Verification owner | T421 S2 proves the existing Core port registry rejects planar/D4 port-B dual selection atomically and preserves the first route through reset. Retain with T421 history. |
| evidence/t422-s1-d4-slowdown-hold.md | Verification owner | T422 S1 records the original-source DeskPro 8042 SLOWD*/refresh/PIT-channel-2 CPU-hold bridge, its single Core route, Model-40 selection, and 5170 isolation; physical timing calibration remains transferred. Retain with T422 history. |
| evidence/t423-s1-cpu-board-retirement-wait.md | Verification owner | T423 S1 records the Core-owned non-retiring completion wait for chargeable D4 external CPU-memory cycles; BWAIT/ISA/physical transfers remain explicit. Retain with T423 history. |
| evidence/t420-s2-duplicate-audit-withdrawal.md | Closure audit | T420 S2 withdraws a duplicate four-profile CPU audit after reconciling completed T401 instruction and T360 timing authorities; no second audit path is created. Retain with T420 history. |

Adding a new supporting document requires owner approval, an exact-file index
row or a declared indexed subtree, and a stated promotion, merge, or retirement
condition. The governance gate verifies that every supporting Markdown file is
covered by one of those index forms. `etc/` is not a shortcut for adding
another principal document.

| `evidence/t552-s9-cpu-core-timing-boundary.md` | Core timing owner | T552 S9 records the sole CPU compatibility-timing selector, the Core copied-result/eligibility consumer, direct receiver ownership and the retained source-unallocated boundary. Retain with T552 history. |

| `evidence/t467-s2-cga-current-code-gap-audit.md` | Verification owner | T467 S2 reconciles all 17 IBM-CGA rows to the sole VADP/Core/profile/snapshot path and records their final L3/L2 disposition. Retain with T467 history. |
| `evidence/t484-s19-xt-ppi-parity-nmi.md` | Verification owner | T484 S19 records the IBM-qualified XT PPI-B parity/I/O-check controls, PPI-C source inputs, sole owner-to-Core NMI edge, focused proof and remaining physical transfers. Retain with active T484 evidence. |
| `evidence/t484-s20-xt-b6-session-contract.md` | Verification owner | T484 S20 freezes the lawful IBM 5160 base/optional-Xebec ROM BYOB slots, sole product/session/Core flow and the exact non-Model-40 session assumptions blocking a runnable XT route. Retain with active T484 evidence. |
| `evidence/t484-s21-xt-byob-session.md` | Verification owner | T484 S21 records the sole typed XT BYOB session route, immutable Core mappings, fixed-media composition, shared byte-integrity loader, focused proof and explicit transfers. Retain with active T484 evidence. |
| `evidence/t484-s22-xt-functional-closure-audit.md` | Closure audit | T484 S22 reconciles the complete selected XT functional universe, sole owners, product route, explicit board-timing transfers and task-closure eligibility. Retain with T484 history. |
| `evidence/t467-s3-cga-port-register-closure.md` | Verification owner | T467 S3 records the one VADP-owned IBM-CGA port/register grammar and exact light-pen lifecycle transfer. Retain with T467 history. |
| `evidence/t467-s4-cga-memory-mode-palette-closure.md` | Verification owner | T467 S4 records the sole VADP B8000h layout, palette and video-enable closure. Retain with T467 history. |
| `evidence/t467-s5-cga-board-timing-closure.md` | Verification owner | T467 S5 records the existing Board-L3-capable VADP timing receiver: Model-339 carries qualified Other-L3 data while unqualified defaults remain Current data L2. Retain with T467 history. |
| `evidence/t467-s6-cga-firmware-profile-guest-proof.md` | Verification owner | T467 S6 proves reset, selected firmware/guest CGA port writes, B8000h memory and copied snapshots use one VADP-owned route; retain with T467 history. |
| `evidence/t467-s7-cga-closure-audit.md` | Closure audit | T467 S7 reconciles every frozen IBM-CGA row, records the complete sweep and gates, and identifies the stripped 0467 artifact. Retain with T467 history. |
| `evidence/t468-s5-ata-closure-audit.md` | Closure audit | T468 S5 reconciles all ATA rows, restores one VADP port owner and BIOS text-output enablement exposed by the current gate, and records the stripped 0468 artifact. Retain with T468 history. |
| `evidence/td-s148-eight-controller-l-level-reclassification-audit.md` | Governance owner | Td S148 reclassifies all 145 frozen PIC, DMA, PIT, RTC, KBC, 8272A FDC, VADP EGA/CGA and ATA/HDC checklist rows under the owner-approved L0/L1/L2/L3/L4 hierarchy; it supersedes only prior L-level terminology. Retain until a later controller ledger supersedes it. |
| `evidence/t469-s1-controller-deadline-eligibility-reaudit.md` | Core timing owner | T469 S1 rechecks all 145 original controller rows, preserves Manual-L3 source facts and distinguishes them from deadline eligibility; it transfers only opaque composed-deadline work to S2. Retain with active T469 evidence. |
| `evidence/t469-s2-core-deadline-observation.md` | Core timing owner | T469 S2 adds the sole copied Core guest-time observation, deliberately reports no deadline for maintenance-only current profiles, and transfers immutable qualification to S3. Retain with active T469 evidence. |
| `evidence/t469-s3-core-pit-rtc-deadline.md` | Core timing owner | T469 S3 realizes the source-qualified PIT/RTC Core deadline batch, blocks every active unqualified controller, and transfers immutable host-pacing qualification to S4. Retain with active T469 evidence. |
| `evidence/t469-s4-pacing-timebase-contract.md` | Core timing owner | T469 S4 adds the one copied physical-timebase eligibility value, keeps all current profiles unavailable under T388, and transfers the combined pacing use to S5. Retain with active T469 evidence. |
| `evidence/t469-s5-vm-waiting-ownership.md` | Core timing owner | T469 S5 deletes VM host-tick injection and retains the sole Core-deadline waiting path with explicit current-profile L2 fallback. Retain with active T469 evidence. |
| `evidence/t469-s6-integration-closure-audit.md` | Closure audit | T469 S6 reconciles its frozen controller deadline ledger, Core/VM owners, gates and stripped 0469 artifact. Retain with T469 history. |
| `evidence/t470-s1-physical-axis-eligibility-ledger.md` | Core timing owner | T470 S1 freezes the complete current physical-axis writer, consumer, deadline and profile-qualification ledger; it records the one S2 Core-owner boundary and keeps all current profiles unavailable. Retain with active T470 evidence. |
| `evidence/t470-s2-core-time-axis-contract.md` | Core timing owner | T470 S2 consolidates static physical qualification and dynamic deadline/current-progress data into one copied Core time observation, preserving one mutable elapsed axis and deleting the obsolete pacing-contract path. Retain with active T470 evidence. |
| `evidence/t470-s3-cpu-outcome-settlement.md` | Core timing owner | T470 S3 binds physical CPU retirement to the same verified Core axis and blocks non-retirement physical publication pending source-qualified S4 transaction/deadline settlement. Retain with active T470 evidence. |
| `evidence/t470-s4-controller-transaction-settlement.md` | Core timing owner | T470 S4 replaces ambiguous time-publication classification with private Core origins, admits only the existing qualified deadline path beside qualified retirement, and retains bus/D4/test paths as physical blockers. Retain with active T470 evidence. |
| `evidence/t470-s5-profile-timebase-proof.md` | Core timing owner | T470 S5 crosswalks all three selected profiles and proves each must remain unqualified/zero; no nominal CPU or controller clock is promoted to physical pacing. Retain with active T470 evidence. |
| `evidence/t470-s6-standard-turbo-policy.md` | Core timing owner | T470 S6 records the two-mode product behavior: Standard retains the non-advancing L2 HLT backoff for unqualified profiles, while Turbo removes only that host wait. Retain with active T470 evidence. |
| `evidence/t470-s6-integration-closure-audit.md` | Closure audit | T470 S6 reconciles physical-axis eligibility, product policy, current-gate repair and stripped 0470 artifact; physical profile pacing is transferred to the explicit TODO receiver. Retain with T470 history. |
| `evidence/t471-s1-ahead-only-pacing-contract.md` | Core timing owner | T471 S1 freezes the overflow-safe completed-Core-time versus monotonic-host-budget comparison and lifecycle/test boundary required before implementation. Retain with active T471 evidence. |
| `evidence/t471-s2-session-ahead-only-pacing.md` | Core timing owner | T471 S2 implements one session-owned pacing baseline and exact overflow-safe Standard comparison, while Turbo and unavailable profiles retain no host-driven time path. Retain with active T471 evidence. |
| `evidence/t471-s3-verified-deadline-proof.md` | Core timing owner | T471 S3 proves Standard gates a synthetic verified Core deadline through the session pacing baseline, while Turbo consumes the same Core deadline without a host wait. Retain with active T471 evidence. |
| `evidence/t471-s3-integration-closure-audit.md` | Closure audit | T471 S3 reconciles Core-only guest-time progression, exact Standard host waiting, Turbo omission, synthetic deadline proof and stripped 0471 artifact. Retain with T471 history. |

| evidence/t405-s1-x86-gcc-host-build-compatibility.md | Verification owner | T405 S1 records isolated i686 GCC provenance, host-width repairs, PE-i386 proof, x86/x64 286/286 current-gate results and the retained x64 artifact hash; no L3 claim. Retain with T405 history. |
| evidence/t430-s1-deskpro-dual-fixed-disk.md | Verification owner | T430 S1 records original-source DeskPro C:/D: capability, controller-matched WD selection, frozen Core media topology, Model-40 VM composition, focused proof, and physical/L3 transfers. Retain with T430 history. |
| `evidence/t431-s1-deskpro-fdc-not-ready-reference.md` | Verification owner | T431 S1 records reference-derived Model-40 unready READ `ST0=48h` completion, generic-PC/AT isolation, result/IRQ/reset/Sense proof, and physical FDC/L3 transfer. Retain with T431 history. |
| `evidence/t433-s1-core-l3-coverage-universe.md` | Verification owner | T433 S1 freezes the finite current-public-Core capability universe, master-ledger schema, corpus allocation and conformance predicate; it makes no runtime or L3 conclusion. Retain with T433 history. |

| `evidence/t433-s2-core-cpu-capability-reconciliation.md` | Verification owner | T433 S2 reconciles the five frozen CPU capability families against current Core code, retained evidence and regression owners; physical CPU, prefetch and x87 timing remain explicit transfers. Retain with T433 history. |

| `evidence/t433-s3-core-transaction-time-reconciliation.md` | Verification owner | T433 S3 reconciles six frozen Core time/transaction/memory rows with current owners and focused smokes; physical waits and signals remain explicit L2 transfers. Retain with T433 history. |

| `evidence/t433-s4-core-controller-device-reconciliation.md` | Verification owner | T433 S4 reconciles nine frozen Core controller/device rows with current owners and focused smokes; physical device timing and media semantics remain explicit L2 transfers. Retain with T433 history. |

| `evidence/t433-core-l3-master-ledger.md` | Verification owner | T433 final 30-row Core master ledger and conformance report. Retain with T433 history. |
| `evidence/t433-s6-core-l3-admission-feasibility-ledger.md` | Verification owner | T433 corrective S6 records, for every frozen Core capability, the actual L3 fact gap, Core-neutral feasibility, required timing-plan/program declaration, evidence admission and focused acceptance path. Retain with T433 history. |
| `evidence/t433-s7-core-source-sufficiency-ledger.md` | Verification owner | T433 corrective S7 distinguishes retained chip/architecture source sufficiency from missing Core rules, VM-profile machine inputs, and host/product boundaries for all 30 frozen capabilities. Retain with T433 history until the five Core implementation candidates consume or supersede their applicable entries. |
| `evidence/td-s121-cpu-timing-evidence-first-governance.md` | Governance owner | Td S121 requires complete 8086/80186 evidence/model research before implementation audit, then finite repair and closure; it defines labelled L2 and explicit L1 treatment without lowering the L3 source threshold. Retain until the queued CPU timing program closes or supersedes it. |
| `evidence/td-s122-cpu-timing-manifest-governance.md` | Governance owner | Td S122 requires a generated per-key CPU timing closure manifest, focused result and verifier; summaries cannot close T435. Retain until T435 closes or supersedes it. |
| `evidence/t442-s1-core-cpu-memory-boundary-correctness.md` | Verification owner | T442 S1 records the sole CPU lexical and RAM mapping boundary repairs, focused proof, equivalent-path sweep, minimalism accounting, and 0442 artifact. Retain with T442 history. |
| `evidence/t443-s1-core-platform-primitive-outcomes.md` | Verification owner | T443 S1 records C11 mailbox initialization, capture/publication outcome ownership, renderer/publisher sweep, focused proof, minimalism accounting, and the 0443 artifact. Retain with T443 history. |
| `evidence/t444-s1-current-gate-regression-restoration.md` | Verification owner | T444 S1 records the reset-window, classifier, stale-static-gate and T382 self-test repairs, complete failure sweep, full gate proof, minimalism accounting, and the 0444 artifact. Retain with T444 history. |
| `evidence/t445-s1-vm-native-display-resource-lifetime.md` | Verification owner | T445 S1 records the sole Win32 DC and Linux curses lifecycle owners, complete API sweep, host-bounded verification, minimalism accounting, and the 0445 artifact. Retain with T445 history. |
| `evidence/t446-s1-vm-debugger-recording-lifecycle.md` | Verification owner | T446 S1 records session-owned debugger cursor state, one VM recorder lifecycle, failure proof, direct-test exception, sweep, gates, minimalism accounting, and the 0446 artifact. Retain with T446 history. |
| `evidence/t447-s1-build-ownership.md` | Verification owner | T447 S1 records the finite CMake source/native-edge ledger, one source/adapter owner, focused graph and artifact proof, minimalism accounting, and the 0447 artifact. Retain with T447 history. |
| `evidence/t447-s2-session-boundary.md` | Verification owner | T447 S2 records one Core SESSION grammar, copied selected observation, immutable token boundary, focused/full proof, and minimalism accounting. Retain with T447 history. |
| `evidence/t447-s3-debugger-boundary.md` | Verification owner | T447 S3 records the Core-owned opaque debugger interpreter, VM handle lifecycle, retained command UX, focused/full proof, and minimalism accounting. Retain with T447 history. |
| `evidence/t447-s5-platform-lifecycle-boundary.md` | Verification owner | T447 S5 records opaque Core platform primitives and VM lifecycle handles, their one-owner failure cleanup, and focused boundary proof. Retain with T447 history. |
| `evidence/t447-s6-collaborator-plan-boundary.md` | Verification owner | T447 S6 records Core-owned opaque machine collaborators, bounded plan endpoint registration, profile lifecycle migration, and boundary proof. Retain with T447 history. |
| `evidence/t447-s7-vm-contract-boundary.md` | Verification owner | T447 S7 records VM-owned opaque session/media/profile/product boundaries, one Model-40 BYOB route, dependency-direction repair, and closure proof. Retain with T447 history. |
| `evidence/t447-s8-test-boundary-closure.md` | Verification owner | T447 S8 classifies every S7 private-layout test consumer, relocates VM-composition owner tests, preserves T345 disposition, and guards product/platform test boundaries. Retain with T447 history. |
| `evidence/t447-s9-vdm-forwarding-closure.md` | Verification owner | T447 S9 removes the pure VDM session forwarding facade, assigns the non-runnable skeleton's minimal-session lifetime to its machine owner, and guards the no-wrapper/non-product boundary. Retain with T447 history. |
| `evidence/t500-s8-unit-matrix-convergence.md` | Test convergence owner | T500 S8 removes duplicate test-only paths, retains owner-local matrices, and records the repository-only unit convergence result. Retain with active T500 evidence. |
| `evidence/t500-s9-integration-boundary.md` | Test convergence owner | T500 S9 moves external-media scenarios into the integration tree and preserves one BYOB authority for diagnostics. Retain with active T500 evidence. |
| `evidence/t500-s10-existing-test-isolation.md` | Test convergence owner | T500 S10 isolates every demonstrated fixed-write unit fixture and returns the Windows checkpoint to the production host-input route; it retains existing test inventory only. Retain with active T500 evidence. |
| `evidence/t500-s11-parallel-recovery.md` | Test convergence owner | T500 S11 removes unjustified integration-wide serialization after an owner-local startup-wait repair, while retaining the one deliberate wall-clock cadence exception. Retain with T500 history. |
| `evidence/t504-s3-core-l1-compatibility.md` | Core timing owner | T504 S3 records the single Core-owned Turbo L1 compatibility progression, immutable profile policy, owner coverage, and explicit S4/S5 transfers. Retain with T504 history. |
| `evidence/t504-s4-mode-lifecycle.md` | Core timing owner | T504 S4 records sourced-deadline precedence in supported profiles, the Core-only L1 fixture boundary, and the Standard/Turbo/lifecycle call guard. Retain with T504 history. |
| `evidence/t504-s5-integration.md` | Core timing owner | T504 S5 records contained same-input Standard/Turbo DOS replays, their terminals and wall-time measurements, the template delivery correction, and the no-host-tick boundary. Retain with T504 history. |
| `evidence/t505-s1-pic-cascade-observable-progress-ledger.md` | Core PIC owner | T505 S1's finite Intel-ledger and current-owner audit for slave-request to master-cascade publication, including external-model corroboration limits and the single immediate-work repair receiver. |
| `evidence/t505-s2-pic-cascade-immediate-publication.md` | Core PIC owner | T505 S2's one-owner immediate cascade publication and withdrawal repair, selected-route proof, and retained no-timing boundary. |
| `evidence/t506-s1-dma-service-arbitration-ledger.md` | Core DMA owner | T506 S1's finite Intel/IBM and current-owner ledger for selected DMA request, service and arbitration routes, including each timing disposition and repair receiver. |
| `evidence/t506-s2-dma-deadline-batch.md` | Core DMA owner | T506 S2's complete D1--D10 resolution: the existing qualified Model-339 DMA clock now supplies its next logical-phase deadline through the sole Core scheduler; other profiles retain their declared lower-tier boundary. |
| `evidence/t506-s3-closure-audit.md` | Core DMA owner | T506 S3's D1--D10 reconciliation, full unit/integration results, and stripped Release 0506 artifact proof. |
| `evidence/t507-s3-pic-controller-reaudit.md` | Core PIC owner | T507 S3's rendered Intel 8259A/List 1/List 2 re-audit, external comparison boundary and obsolete scheduler-PIC fallback removal. |
| `evidence/t507-s4-dma-controller-reaudit.md` | Core DMA owner | T507 S4's rendered Intel 8237A/List 1/List 2 re-audit of controller, scheduler, refresh, FDC DMA2 and Xebec DMA3 routes; it records the qualified Model-339 deadline and lower-tier board boundaries. |
| `evidence/t507-s5-pit-controller-reaudit.md` | Core PIT owner | T507 S5's rendered Intel 8253/8254/List 1/List 2 re-audit of counter semantics, scheduler deadline, IRQ0, DMA0 refresh, speaker and D4 consumer routes. |
| `evidence/t507-s6-rtc-controller-reaudit.md` | Core RTC owner | T507 S6's rendered Motorola/List 1/List 2 re-audit of RTC/CMOS register, calendar, IRQ8, NMI and deadline routes, including the RESET phase repair. |
| `evidence/t531-s3-common-ui-completion.md` | Common UI owner | T531 S3 establishes one Common UI action/completion owner for Window, raw Console and monitor binding with copied actual facts and deterministic failure proof. Retain with active T531 evidence. |
| `evidence/t531-s4-common-session-control.md` | Common session owner | T531 S4 establishes the one requested/in-flight/acknowledged session reducer for Common UI topology actions and the monitor endpoint, removing the legacy target-plan route. Retain with active T531 evidence. |
| `evidence/t531-s5-common-machine-protocol.md` | Common machine owner | T531 S5 makes Common's safe-point request result explicit, moves NXVM removable FDD changes onto that route, and records the retained distinct Core/CCPU executors plus the later SoftPC binding receiver. Retain with active T531 evidence. |
| `evidence/t531-s12-canonical-common-lib-import.md` | Shared-corpus import owner | T531 S12 records the exact committed SoftPC Lib/Common/test-corpus import, NXVM direct-cutover boundary, gates, full unit result and dual 0531 artifact identity. Retain while T531 remains open. |
| `evidence/t531-s13-canonical-common-lib-refresh.md` | Shared-corpus import owner | T531 S13 records the exact committed SoftPC `54845ac` Lib/Common/test-corpus refresh, direct NXVM adaptation, exact-tree proof, full unit and dual-architecture build proof. Retain while T531 remains open. |
| `evidence/t531-s14-raw-console-monitor-ownership.md` | NXVM product owner | T531 S14 records the one-callback raw Console prompt correction, no-parallel-route sweep, full unit/gate proof and dual-architecture artifacts. Retain while T531 remains open. |
| `evidence/t531-s15-vm-machine-media-layout.md` | VM-machine owner | T531 S15 moves the existing FDD/HDD Core-media-provider adapter beneath its VM-machine owner with no API or behavior change, and records the path sweep, full unit proof and dual 0531 artifacts. Retain while T531 remains open. |
| `evidence/t501-s1-release-matrix-baseline.md` | Media-closure owner | T501 S1 records the fresh nine-row stripped-Release semantic matrix and transfers only the Model-40 firmware-visible board/FDD diagnostic to its source audit. Retain with active T501 evidence. |
| `evidence/t501-s2-model40-diagnostic-list-1.md` | Media-closure owner | T501 S2's finite original-source and external-cross-check List 1 for the selected Model-40 POST/FDD/keyboard diagnostic boundary; it retains the source-gated ROM/board relation without a guessed FDD repair. |
| `evidence/t501-s2-model40-diagnostic-list-2.md` | Media-closure owner | T501 S2's complete current-owner map for the selected Model-40 diagnostic boundary; it transfers only the source-underdetermined board/FDD/ROM relation. |
| `evidence/t501-s5-model40-boot-universe.md` | Media-closure owner | T501 S5 records the corrected sole-ROM-owner boundary, the selected External-L2 two-mechanism/one-media construction, and the real Model-40 DOS terminal without retaining protected inputs. |
| `evidence/t501-s4-release-matrix-closure.md` | Closure audit | T501 S4 records the fresh nine-row 0501 stripped-Release matrix, its two explicit external boundaries, artifact identity, and complete unit/integration gates. Retain with T501 history. |
| `evidence/td-s133-recent-task-closure-audit.md` | Governance owner | Td S133 audits T438--T443 actual owner paths, focused proof, artifact hashes and closure topology; it repairs T439/T440 proposal retention and transfers failing global gates to the queued restoration candidate. |
| `evidence/t435-s2-four-profile-implementation-readiness-audit.md` | CPU timing closure owner | T435 S2 reconciles the four source-ledger and manifest universes, shared result contract and B0--B4 implementation boundary. It freezes 3,316 nonconforming canonical keys for implementation; it is not runtime-conformance evidence. Retain until T435 closes or supersedes it. |
| `evidence/t435-s3-cpu-timing-pipeline.md` | CPU timing owner | T435 S3 records the single Core-private selection and retirement-publication seam, materialized four-profile inventory and final-result verifier boundary. It preserves all S2 nonconformance for S4--S7. Retain until T435 closes or supersedes it. |
| `architecture/specification-driven-simulation-admission.md` | Documentation owner | Td S114 reusable three-level, per-hardware-task admission ledger: document-primary implementation first, reproducible mature-emulator reference contract second, and explicit deterministic maintained boundary last. Retain while M5 hardware candidates are active; merge or supersede only through a later approved M5 closure/governance task. |

- [T582 S1 initial performance audit](evidence/t582-s1-performance-audit.md): current-profile measurements and open hotspot investigation.

- [T587 S3 import verification](evidence/t587-s3-import-verification.json): pinned eight-tree import, full dual-width suites, fourteen artifacts and log hashes.

- [T587 S5 import verification](evidence/t587-s5-import-verification.json): exact token-contract import, receiving syntax migration, full dual-width qualification and fourteen artifacts.

- [T594 S21 CT-VGA research](evidence/t594-s21-ct-vga-research.md): desktop memory ownership, packed-plane proof and native receiving; [receipt](evidence/t594-s21-ct-vga-research.json).

- [T594 S22 CT-VGA release](evidence/t594-s22-ct-vga-release.md): selected planar arithmetic, full qualification and sixteen artifacts; [receipt](evidence/t594-s22-ct-vga-release.json).
- [T594 S22 cleanup](evidence/t594-s22-cleanup.json): verified process exit and bounded S21/S22 scratch removal, preserving stable caches and original inputs.

- [T594 S23 RAM prefetch research](evidence/t594-s23-ram-prefetch-research.md): guarded live RAM spans, exact parity arithmetic and no-PGO real CPU proof; [receipt](evidence/t594-s23-ram-prefetch-research.json).

- [T594 S24 RAM prefetch release](evidence/t594-s24-ram-prefetch-release.md): selected memory simplification, complete dual-width tests, sixteen published artifacts and native icon receiving; [receipt](evidence/t594-s24-ram-prefetch-release.json), [cleanup](evidence/t594-s24-cleanup.json).

- [T594 S25 timing work research](evidence/t594-s25-timing-work-research.md): checkpoint consumers, selected primary timing simplification, exact dual-width comparison and retained regressions; [receipt](evidence/t594-s25-timing-work-research.json).

- [T594 S26 timing preparation release](evidence/t594-s26-timing-preparation-release.md): net-reducing implementation, complete dual-width qualification, sixteen artifacts and both adverse/reversed desktop observations; [receipt](evidence/t594-s26-timing-preparation-release.json).

- [T594 S27 desktop attribution](evidence/t594-s27-desktop-attribution.md): current native samples and dual-width repeated paging counts; active research, not a qualified optimization.


- [T594 S32 live-write release](evidence/t594-s32-live-write-release.md): existing device-page proof reuse, full dual-width qualification and sixteen final artifacts; [receipt](evidence/t594-s32-live-write-release.json), [cleanup](evidence/t594-s32-cleanup.json).

- [T594 S36 DMA request reuse](evidence/t594-s36-dma-request-reuse.md): one admitted request observation, preserved service boundaries, existing fixture coverage and qualification status.

- [T594 S59 PC110 FDC handshake](evidence/t594-s59-fdc-delivery.md): bounded
  enhanced-command ownership, non-PGO startup comparison and publication
  qualification; [receipt](evidence/t594-s59-fdc-delivery.json) and
  [manual/design review](evidence/t594-s59-fdc-design.md).
