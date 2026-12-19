# T602 variant delivery

## S1 selection ledger

The four files from 427d72fc0 select WHP, x86-nxvm and all seven PC
Apps through layers.js at d65a0693f. impact.js filters only by App.
BuildProducts also filters by App. No historical binaries rebuilt.

| Input | Required coverage | Status |
| --- | --- | --- |
| WHP private | x64 NXVM, MyOB300, MyPC110 WHP and RunOS preview. Preserve 16 Soft files. | Over-selection reproduced |
| Soft private | x86 and x64 of those three PCs, My5160, My5170, MyDeskPro386 and MyRaidenII. Exclude MyNES and WHP products. | Pending |
| Common Machine | Both backend closures, matching independent packages and same-consumer links. | Pending |
| Private App and mixed roots | Union actual variants including nondefault graphs and test-only consumers. | Pending |
| Unknown or missing proof | Full 19 plus preview. Never suppress independent checks or required integrations. | Pending |

Trace each through scope, Ninja targets, release rows, protected hashes,
CTest ownership, ABI and evidence. Compare plans to actual linked targets.
Tool changes themselves require repository coverage regardless of the
narrower change being replayed.

## Subsequent gates

Per output stamp proof must survive sibling selection changes and fail
on relevant input changes. Publication must handle changed assets,
interruption, repeated failure, resume and owned cleanup. Both pending.
Keep the [proposal](M5-T602-variant-delivery-proposal.md) as exit contract.

## Integrated receiver proof

Run 7b4322cb-1ab0-49c8-a085-4a812e5f50a5 passed WHP outward unit
selection in 58.154 s including 37.639 s build. Four products,
three PC entries plus RunOS. No x86 compilation. Independent WHP
and Board object links retained. No publication in this development run.
The Soft RunOS binary is a capability and link probe, never a receiver.

The same candidate file defines build outputs, proof membership and
the publication transaction. Splitting those changes would commission
the obsolete graph identity and publish twice. Complete all three
proposal gates in this S before a single production acceptance.
Include fault injection, retries and changed-input rejection.

## Readiness failure

Build fd3eefa5-bd3c-416c-8782-3d079bb11368 202.019 s, publication
b0997612-ad11-48f2-890f-e9e31232ea0d 11.103 s. Verified 20 identities,
subset reuse for NXVM and cold keys on a simulated tool change.
Test ed538102-2c1d-4095-9163-99f16872fc3c stopped in x64 specialized
checks at 53.329 s before scheduled batches. T18 firmware registers
process-lifetime ACPI data at install. fwcfg reset retains its bytes.
Classify the missing entry. The inventory has one runtime consumer,
verify_session_readiness.cmake. Prove that edits invalidate checks,
not compiled objects. Old fixed input proof cannot be retrofitted.
Rebuild with commissioned stamps and retain original receipts.

## PIC boundary failure

05114bc9 build 49.486 s, 24 configuration hits, 17 entry compilations,
22 links and 20 commissioned stamp hits. 81f6bed0 published in 11.298 s.
d19ee44d stopped after 22.477 s before batches. The original PIC gate
caught both T17 users of pic_bus.h outside pic_bus.c. Repair ownership
without exempting either file. Production inputs invalidate binaries.

## Archived S1 packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New M5 T602 S1 after T601 S19. |
| Admission And Approval | Owner request at ddeff5358 after RunOS T19 closure delivered d65a0693f. NXVM and Shared Windows delivery tooling. No exceptions. |
| Objective | Select the actual backend and ABI consumers for build, qualification and publication together. |
| Non-goals | No emulator or ABI changes, frozen edits, Linux, x87 work or matrix changes. |
| Reference Baseline | d65a0693f and T17 S4 427d72fc0 impact case. |
| Candidate Proposal | [Variant delivery](M5-T602-variant-delivery-proposal.md) |
| Files And ABI Surface | Shared tools, CMake, tool tests and instructions. NXVM ledger. No public ABI. |
| Applicable Rules | Guide, Contributing, Execution scope and Large exit, Documentation, Architecture and Coding. Keep controls in tools and release truth in binaries. |
| Verification | [Ledger](../history/M5-T602-variant-delivery.md). Replay selection without a control build. Check actual Windows delivery once for cumulative scope. |
| Expected Markers | Four WHP outputs on private replay. Preserve other hashes. Match selected tests and independent parity obligations. |
| Asset Needs | Coordinator owns build/t602s1. 256 MiB scratch, 45 min, 5 min without progress. Review space and remove own scratch after processes exit. Keep durable caches and receipts. |
| Reporting Requirements | Record selection, misses, cost, failures, cleanup, commits and remote. |
| Stop Conditions | Unproven narrowing, lost variant, stale proof, conflicting work or corrupted output. |
| Exit Criteria | Affected checks and artifacts pass, exclusions verified, governance and clean remote delivery. |
| Original Owner Request | Close RunOS T19 first, admit NXVM T602 for final build and test governance. |
| Similar-Issue Sweep | Both backends, shared and mixed roots, nondefault Apps, explicit layer selection and unreliable base. |

Coordinator refinement after WHP graph replay. Candidate declarations
are also the timestamp mechanism inputs and failed publication rows.
Qualify the one receiver identity end to end in S1, including per-output
proof and interrupted publication recovery, with a single repository
acceptance. Include PC110 and RunOS test bindings under their owners.
No reduction to the three proposal gates.

S1 delivery supplement to c3bbcf088. Shared owns the delivery tools, common CMake and regression fixtures. NXVM owns PC110 helper wiring and 15 PC outputs. MyNES and MyRaidenII each own two published variants. runos owns the Soft capability test and x64 preview. Each owner uses the same tested tree and an independent review, commit, push and remote check. Verify all affected units, integrations, governance, deployed identities and eight trees. No emulator or ABI edit.
NXVM additionally owns the ACPI state inventory. Shared owns evidence classification.

Shared also owns the nonfrozen x86-nxvm Board private PIC dependency
repair and manifest after d19ee44d. Preserve public interfaces,
registration order, failure cleanup and the verifier. Check the original
gate and complete the same Windows matrix for all five targets.

P1 admission, Shared selection and regression coverage, affected publication
by owner, NXVM evidence and review. Allocate actual P numbers at delivery.

## S1 acceptance and T closure

The receiver ledger above records the starting state. Final dispositions
supersede pending cells. Windows cached Release on 13f624940 plus reviewed
changes. Shared d429dddc6, NXVM 9e83c46d9, MyNES 7d440dfc3, MyRaidenII
a828883c5, runos 56c580553. Each push checked against origin/master.
Full-depth acceptance recorded at 56c580553. Documentation handoff 4ff2d1814.

- Build ec0c820c-0fd0-4e19-9baa-02c97b0d482a, 246.697 s, 24 configuration
  hits, 104 C compiles, 617 executable links including test consumers of
  the repaired Board. No initial pass. Publish 2a6bc302-4234-4e8b-88bd-67aa547f3ad1
  9.821 s. Verified all 20 hashes, 16 Soft, three WHP and RunOS.
- Test 3c536556-66f3-4d47-82cc-bf4f78fe98b4, 566.516 s. Both strict gates
  passed. 251 successful batches, 2605 executions plus 134 equivalent
  registrations, 2739 total, no historical test substitutions. Batch
  elapsed sum 2006.737 s across 507.312 s, about 3.96 slots occupied.
  Total final stages 823.034 s excluding handoff. Above four-minute
  challenge. First two failed attempts added 349.712 s of stage time.
  No extra benchmark. A warm build with unchanged products took 49.486 s
  during the failed readiness follow-up, not a full acceptance result.
- Private WHP graph linked four instead of sixteen product candidates.
  Soft-only, common, mixed PC110 and unreliable-base sets checked in
  repository.impact. Soft-only selection tested at policy level, not a
  second independent end-to-end release. Full exercised both providers,
  profile boots, SP2, firmware, desktop and capability diagnostic.
- Subset identity and changed tool probe used generated Ninja edges,
  without a second build. Publication fault injection exercises two
  failures then success, an interrupted install, foreign replacements
  and repair. Matching pending output bytes permit scope recomputation,
  never proof of a test pass. Resume unchanged publications through
  [delivery](../../../tools/README.md). Any changed build inputs need
  fresh publication. The first two failures preceded batch dispatch.

### Seven gates

1. Pass. The RunOS Soft path now requires the precise missing capability
   diagnostic, status and stdout. No synthetic guest success or runtime
   guard added. Foreign receiver bytes require conservative handling.
2. Pass. No ABI change. Board owns PIC attachment and cleanup before
   routing. I/O APIC has opaque state and never sees the private PIC.
   Identical objects can still link both providers. Frozen eight trees
   matched the pinned Git objects. No upstream changes or new assets.
3. Pass with maintenance cost. One receiver selection and one stamp
   recipe per selected output. No independent cache manager or production
   backend branch. Keep the native test classification in sync with
   CTest registrations when adding hardware probes.
4. Reviewed d65a0693f through P9. Lexical scores below, one plus
   branches, conditional and short-circuit operators, catch and loops,
   no block comments. Inline callbacks counted with enclosing function,
   file scope outside named functions separately. C manual. Dash denotes
   absent. Changed path decisions 311 to 380. Peak build_graph 45 to 54.
   Growth covers test-only graphs, cold target subset, mixed backends,
   transaction provenance and fault cases. Refresh lost two decisions.
   The build driver and discovery remain the main complexity risk.
5. Pass. Follow roots to candidates to actual hashes and receipt.
   Failed scopes preserve source and file identity. ACPI installation
   owns immutable-after-install buffers for one machine per process.
6. Measured above. No 75 percent wall-time claim from output count.
7. Pass. Ownership and recovery fixtures use the existing repository
   tests. Soft and WHP Board bindings, independent package contracts,
   negative checks and firmware behavior retain separate obligations.

Cleaned 231 temporary files (593967177 bytes) after exit and rechecked
all ten run directories. Retain receipts, failure logs, compact evidence
and persistent caches. Coordinator scratch removed after final delivery.
Next handoff is bounded VGA execution in the RunOS queue. No XP admission.

| Path | Function | Before | After |
| --- | --- | --- | --- |
| cmake/BuildProducts.cmake | build_graph | 45 | 54 |
| cmake/PublishProducts.cmake | file | 1 | 1 |
| cmake/PublishProducts.cmake | repository_publish_product | 15 | 17 |
| cmake/QualificationTargets.cmake | file | 24 | 28 |
| src/x86-nxvm/board-base/io_apic.c | x86_nxvm_io_apic_install | 4 | - |
| src/x86-nxvm/board-base/io_apic.c | x86_nxvm_io_apic_create | - | 4 |
| src/x86-nxvm/board-base/pic_bus.c | x86_nxvm_io_apic_install | - | 1 |
| test/app-mypc110/CMakeLists.txt | file | 43 | 45 |
| test/app-runos/CMakeLists.txt | file | 21 | 23 |
| test/tools/handoff.js | exercise | 1 | 1 |
| test/tools/impact.js | file | 4 | 4 |
| test/tools/publication.js | file | 2 | 4 |
| tools/shared/baseline.js | file | 1 | 1 |
| tools/shared/baseline.js | recordPublication | - | 4 |
| tools/shared/baseline.js | pendingOutputs | - | 16 |
| tools/shared/candidates.js | file | 2 | 4 |
| tools/shared/candidates.js | stampMechanism | 8 | 7 |
| tools/shared/candidates.js | refresh | 18 | 16 |
| tools/shared/candidates.js | proofKey | - | 1 |
| tools/shared/entry.js | graphFiles | 5 | 6 |
| tools/shared/entry.js | assemble | 9 | 10 |
| tools/shared/entry.js | build | 11 | 11 |
| tools/shared/entry.js | start | 9 | 13 |
| tools/shared/handoff.js | inputs | 14 | 15 |
| tools/shared/impact.js | receivers | 6 | 9 |
| tools/shared/impact.js | impact | 10 | 15 |
| tools/shared/layers.js | file | 3 | 3 |
| tools/shared/layers.js | affected | 16 | - |
| tools/shared/layers.js | roots | - | 16 |
| tools/shared/layers.js | selection | - | 4 |
| tools/shared/qualification.js | file | 3 | 3 |
| tools/shared/qualification.js | graphs | 18 | 29 |
| tools/shared/qualification.js | discover | 44 | 46 |
