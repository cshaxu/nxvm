# M5 T600 Component quality

[Proposal and coverage rows](M5-T600-component-quality-proposal.md) · [Current](../states/CURRENT.md)

## S1 admission

The owner requested three batches on 2026-12-16. T599 closed and Td S193
updated verification policy before admission. P1 establishes the inventory
and plan. All 18 rows enter open. Only S1 is active.

At 242e3b256 the directory inventory comprises 1,211 tracked files in
13 component roots paired with their tests. RunOS has its own root.
Count shared helpers and external registrations separately by consumer.
Keep x87 queued independently.

S1 covers nine source and build files, two unit sources and one integration
registration. Record review findings and their disposition here before
acceptance. Admission changes only NXVM records. No production, executable,
media, version, interface or test changes and no runtime qualification.

## S1 implementation

[Seven gates and execution evidence](../etc/evidence/t600-s1.md).
Only the first batch is approved for autonomous execution. Keep later
rows pending owner review. No change to the frozen eight directories.

## S1 acceptance

P6 accepts implementation through bb1e28c77. Shared 40a6b8e61, MyNES acd90f3de, MyRaidenII 88c607c1e and NXVM bb1e28c77 delivered atomically. 19 verified releases, 737 and 731 units, 65 default integrations and three XT checks passed.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S2 admission

Audit all 17 My5170 source and test files. Unify AT memory materialization, validate 640 KiB CMOS and preserve real Setup and board checks.
Shared test/x86-nxvm Machine fixture and manifest. NXVM owns src and test app-my5170, cmake/nxvm registration and My5170 pair. No new production API. No other build consumer of new fixture yet.
GCC x64 O3 unprofiled plan construction, 512 and 1536 KiB, 128 warmups, discarded pair then five alternating pairs of 150000, 120 s per child. Check CMOS, topology and checksum. Investigate median regression above 5% outside baseline spread. Verify 640 separately. Large both Release widths and all My5170 units, x64 registered AT integrations, manifest, boundaries, strict links and deployed identity.

## S2 implementation

[My5170 seven gates and release checks](../etc/evidence/t600-s2.md).

## S2 acceptance

P3 accepts implementation through 519eae7ce. Shared 92608cf2f and NXVM 519eae7ce passed six AT units and five fixture gates on both widths plus all five x64 AT integrations. Both releases verified.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S3 admission

Review the 58 DeskPro 386 files, D4 selection, parity, attachment lifetime, failure handling and Model 40 boot.
Shared test/x86-nxvm Machine and video fixtures and manifest. NXVM DeskPro production, tests, CMake including D4 and consumers, both releases. No new production API.
Large Windows DeskPro both widths including D4 and Board composition consumers, console, firmware, Setup and diagnostics. Compare x64 O3 App source before PGO with identical archives, 64 create/destroy and 1048576 reads, warmup and five alternating pairs. Require 925 cylinders and byte 0x8f. Review median regression over 5% beyond spread, 120 s per process.

## S3 implementation

[Review](../etc/evidence/t600-s3.md) and [receipts](../etc/evidence/t600-s3.json). P1 Shared stopped Machine and video test support. P2 NXVM D4 construction, direct test links, failure checks and both DeskPro releases.

## S3 acceptance

P3 accepts implementation through 918465256. Shared 4ce5f50be and NXVM 918465256 verified. Each width passed 25 App, 24 overlapping Board, four additional consumers, five fixture gates and two diagnostics. Six x64 integrations passed.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S4 admission

Review the 101 MyNES production and test files including input, snapshot and media lifetimes across Core, Machine and Product.
MyNES source, tests, cmake/mynes and both 0044 assets. NXVM evidence. Keep the Emulator ABI and snapshot bytes.
Large MyNES Windows build and tests on both widths, x64 integrations and ROM diagnostics. Compare x64 O3 Machine before PGO for four million input pairs and 4096 state writes with fixed archives. Warmup then five alternating pairs, require identical totals. Investigate median slowdown over five percent beyond spread, 120 seconds per run.

## S4 implementation

[Review](../etc/evidence/t600-s4.md) and [receipts](../etc/evidence/t600-s4.json). P1 MyNES sources, tests, registration and 0044 pair. P2 NXVM records actual diagnostics and qualification.

## S4 acceptance

P3 accepts implementation through 12b6c160f. MyNES bd88a7a80 and evidence 12b6c160f. Both 0044 releases, 44 units per width, 12 x64 integrations, four ROM diagnostics and the independent x86 stack case passed.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S5 admission

Review the 21 MyOB300 source and test files for Board, Card, chipset and Product ownership.
MyOB300 production and tests including native probes. Three MyOB300 assets. No Shared API edits.
Large Windows MyOB300 dual width plus WHP, board units and native desktop probes. Compare x64 O3 untrained App objects over identical libraries with synthetic planar 640x480. One warmup pair and five alternating pairs of 256 captures, eight warmups per sample, equal pixels and geometry. Investigate over five percent beyond spread. Limit each sample to 120 seconds.

## S5 implementation

[Review](../etc/evidence/t600-s5.md) and [receipts](../etc/evidence/t600-s5.json). P1 Board and Card boundaries, staged registration failure unwind, matching tests and three verified MyOB300 releases.

## S5 acceptance

P2 accepts implementation through f98d9c552. MyOB300 f98d9c552. Verified three releases, both board and data units plus Soft linkage on both widths and Standard x64 Soft and WHP desktop cycles.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S6 admission

Review all 59 MyPC110 production and test files, including chipset configuration, power controls, media and POST ownership.
Shared test/x86-nxvm stopped session fixture and manifest. NXVM MyPC110 production, test and three assets. No Shared production changes.
Large Windows MyPC110 x86 and x64 unit and owner checks, x64 integration, fresh and lifecycle desktop runs for Soft and WHP. Compare x64 O3 untrained config owner with identical libraries, 8192000 writes, 2048 warmups, five alternating pairs each for unrelated and unchanged selections. Check checksum and pending state, 120 s per child. Investigate above five percent beyond spread.

## S6 implementation

[Review](../etc/evidence/t600-s6.md) and [receipts](../etc/evidence/t600-s6.json). P1 Shared Machine test support. P2 NXVM PC110 register side effects, firmware and test boundaries, all three releases.

## S6 acceptance

P3 accepts implementation through bd8cb8a4a. Shared 916d2dc14 and NXVM bd8cb8a4a. Per width ten PC110 units, five fixture gates and Soft contract passed. Twelve x64 integrations and four desktop runs passed. Three releases verified.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S7 admission

Review 58 MyRaidenII source and test inputs for V30 binding, Board, frame, PCM, controls and Product lifetimes.
MyRaidenII source, registration, tests and two 0007 assets. NXVM evidence. Keep software-only V30, guest timing and real image checks.
Large Windows dual-width builds, unit inventory, standalone x64 registration and selected-set startup and Console on both widths. Compare untrained x64 O3 two million stereo blocks, 128 warmups, one discarded pair then five alternating pairs. Require 1030000000, 120 s per child. Investigate over five percent beyond spread.

## S7 implementation

[Review](../etc/evidence/t600-s7.md) and [receipts](../etc/evidence/t600-s7.json). P1 MyRaidenII snapshot observations, PCM staging, test build and both 0007 releases. P2 NXVM audit and selected-set evidence.

## S7 acceptance

P3 accepts implementation through dccfebf84. MyRaidenII f2b21a7d2 and evidence dccfebf84. Both 0007 releases, 14 cases per width, x64 standalone graph and both selected-set and Console runs passed.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S8 admission

Review all 102 default NXVM production and test inputs, AT assembly, generated BIOS, display, diagnostics and restart.
Shared x86-nxvm test support and manifest. NXVM production, tests, root PC registration and three default releases. Preserve S6 consumers.
Large Windows default NXVM and affected profiles. Dual-width App units, gates, x64 integration, CMOS seeds and Soft and WHP product diagnostics. Compare default and 32 MiB plan materialization with x64 O3 before PGO using identical inputs and synthetic BIOS hash. Investigate over five percent beyond spread.

## S8 implementation

[Review](../etc/evidence/t600-s8.md) and [receipts](../etc/evidence/t600-s8.json). P1 Shared test helpers and manifest. P2 NXVM firmware bounds, plan creation, owning fixture links and three default releases.

## S8 acceptance

P3 accepts implementation through 692167efb. Shared 5f5b02dd4 and NXVM 692167efb. Both widths passed 36 units, owner gates and contract. Passed 25 x64 integrations, four combinations, two seed checks, specialized gates and both Standard probes.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S9 admission

Review all six RunOS files including the colocated source placeholder and actual governance test registration.
runos App CMake, test registration and governance command only. NXVM evidence. No runtime or Shared edits.
Large RunOS governance scope. Check opt-in and disabled graphs, execute the registered case and LF, test missing and directory inputs. Compare direct checks on copies, warm up then alternate five pairs, 60 s per process, investigate over five percent outside spread.

## S9 implementation

[Review](../etc/evidence/t600-s9.md) and [receipts](../etc/evidence/t600-s9.json). P1 runos local governance registration and input checks. P2 NXVM verification. No release executable exists for this owner.

## S9 acceptance

P3 accepts implementation through 5d36d5e1b. runos acfb88645 and evidence 5d36d5e1b. Enabled and disabled inventories, registered governance, LF and both negative inputs verified.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S10 admission

Review the x86-core-base source and test pair for mapping batches, allocation failures, port ownership and shared contracts.
Shared x86-core-base and matching tests, manifests. Receiving releases across products. No ABI change.
Large cached Windows release and regression. Verify 19 artifacts, both unit graphs and x64 integrations plus selected profiles, both arcade starts, native WHP and RunOS separately. Untrained x64 O3 500000 map, port and release cycles. Warm up 128 plus one pair then five alternating pairs. Require 3000000 and investigate regression over five percent beyond spread. Limit 120 seconds per process.

## S10 implementation

[Review](../etc/evidence/t600-s10.md) and [receipts](../etc/evidence/t600-s10.json). P1 Shared Base changes and tests. P2 MyNES, P3 MyRaidenII and P4 NXVM releases. [Per-S entry and exit](../etc/evidence/t600-first-batch.md) includes cross-directory totals.

## S10 acceptance

P5 accepts implementation through c25858a06. Shared a9b1b21fd through NXVM c25858a06. Verified all 19 releases, 736 and 730 units, 65 plus three integrations, RunOS and native probes.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S11 admission

Audit the 231 Soft source and test inputs, including CPU, FPU, instruction boundaries, timing, allocator injection and profile registration.
Shared x86-core-soft and corresponding tests, move profile closure to the correct test owner and update x86-nxvm tests. NXVM physical checks and test registration. Refresh all Windows products.
Large cached Windows release and regression. Verify 19 artifacts, both unit graphs and x64 integrations plus selected profiles, both arcade starts, native WHP and RunOS separately. Compare x64 pre-PGO Soft reset at 2 and 16 MiB and a million fixed guest operations over both revisions. Warmup, alternate five pairs, identical results. Investigate over five percent outside spread.

## S11 implementation

[Review](../etc/evidence/t600-s11.md) and [receipts](../etc/evidence/t600-s11.json). P1 Shared removes duplicate test hooks, warning exceptions and duplicate registrations. P2 MyNES, P3 MyRaidenII and P4 NXVM deliver 19 artifacts and record the verification including one MyPC110 exact-frame miss and isolated pass.

## S11 acceptance

P5 accepts implementation through 1b51afd08. Shared 48b5aab1b through NXVM 1b51afd08. 19 releases, 734 and 728 unit tests, 65 plus 3 integrations and product probes. MyPC110 cycle passed separately after a documented CRC miss.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S12 admission

Review all 18 WHP production and test inputs, VP service loop, GPA edits, budget and failure order.
Shared x86-core-whp and tests, manifest. Refresh all Windows releases.
Large cached Windows release and regression. Verify 19 artifacts, both unit graphs and x64 integrations plus selected profiles, both arcade starts, native WHP and RunOS separately. Real VP non-PGO poll comparisons using five alternating pairs. Check guest assertions and investigate over five percent outside spread.

## S12 implementation

[Review](../etc/evidence/t600-s12.md) and [receipts](../etc/evidence/t600-s12.json). P1 Shared centralizes budget accounting and separates the poll fixture host guard from simulated ticks. P2 MyNES, P3 MyRaidenII and P4 NXVM deliver 19 artifacts. Original-order MyPC110 resume misses remain documented alongside the complete split-suite pass.

## S12 acceptance

P5 accepts implementation through e294a01d2. Shared 3ee4fd5c1 through NXVM e294a01d2. 19 artifacts, 734 and 728 units, all 65 integrations split 1 and 64 after two MyPC110 misses, 3 XT checks and native probes.
The frozen eight trees match 242e3b256. Origin agreed and the tree was
clean before recording acceptance. No later batch authorized.

## S13 admission

Review 488 production and test paths in x86-nxvm and reconcile vertical production, test, configuration, link and runtime ownership for batch one.
Shared x86-nxvm and tests, My5170 test consumer and NXVM root checks and wiring. Refresh all Windows releases.
Large cached Windows release and regression. Verify 19 artifacts, both unit graphs and x64 integrations plus selected profiles, both arcade starts, native WHP and RunOS separately. Compare x64 pre-PGO chips, board and Machine with alternate pairs. Investigate over five percent outside spread. Check final graph for every provider and owner.

## S13 implementation

[Review](../etc/evidence/t600-s13.md) and [receipts](../etc/evidence/t600-s13.json). P1 Shared consolidates chip, board, Machine, Product and test paths. P2 MyNES and P3 MyRaidenII publish the receiving pairs. P4 NXVM includes root wiring, My5170 and two DeskPro negative expectations, PC releases and the [vertical graph](../etc/evidence/t600-s13-graph.json).

## S13 acceptance and batch one pause

P5 accepts Shared 62ccacbdf through NXVM 5b6993eea. Remote master
matched and the checkout was clean. All eight frozen trees match
242e3b256. [Per-S measurements](../etc/evidence/t600-first-batch.md)
include intermediate edits. The direct baseline comparison over src,
test, app-runos, cmake and CMakePresets.json totals 407 files,
+8504/-9525, net -1021. Excludes governance and published binaries.

The final Windows batch verified 734 x64 and 728 x86 unit cases,
65 x64 integrations in original order plus three XT profile checks,
RunOS separately and the selected product probes. Preserve the S11
capture and S12 resume exceptions in their original records.
No Linux or manual desktop qualification claimed. T600 remains open.
Stop here for the owner's review before either remaining batch.

## S14 admission and implementation

On 2026-12-16 the owner inserted Windows automation cleanup after S13.
Move the former layer and final reviews forward by one to S15–S19.
P1 aligns the NXVM vocabulary inventory with authorized launcher types.
P2 owns the Shared CMD menu, cleanup tool and repository checks.
See [scope, seven gates and timings](../etc/evidence/t600-s14.md).
No product delivery or admission of the next batch.

## S14 acceptance

P3 accepts NXVM 9507e31ac and Shared f7b82ab6a. Reviewed the published
diff, remote hashes and clean checkout. Repository tests passed 11/11
on x64 and 9/9 on x86. Four documentation checks, LF and frozen identity
passed. Cleanup preview and apply agreed on 17 task files, 25,483 bytes.
No unrelated archive or cache removed. Pause T600 pending S15 approval.

## S15 admission and implementation

From 917878fe8. Check all nine Apps. Share AT plan projection and ports. Split profile-specific INI observers from common test setup.
P1 Shared, P2 MyNES, P3 MyRaidenII, P4 NXVM.
[Seven gates](../etc/evidence/t600-s15.md) and [receipts](../etc/evidence/t600-s15.json).

## S15 acceptance

P5 accepts 711ccb1ef, b8087876d, ff1219031, 6f622e720.
Reviewed the published changes, verified each remote revision and clean checkout.
Windows 735 x64-unit, 729 x86-unit, 65 x64-integration, 14 additional profile cases,
RunOS governance and 19 release identities checked. Both final CMOS observers passed. PC110 cold WHP reached target on the documented rerun. POST 102 remains open.
Next authorized layer is S16.

## S16 admission and implementation

From 3c1a405c3. Audit the PC layer and consolidate board predicates and instruction setup. Keep provider calls live.
P1 Shared, P2 MyNES, P3 MyRaidenII, P4 NXVM.
[Seven gates](../etc/evidence/t600-s16.md) and [receipts](../etc/evidence/t600-s16.json).

## S16 acceptance

P5 accepts 1fc46f346, 3c9acbbaa, 1c4cafec7, 43e200ee4.
Reviewed the published changes, verified each remote revision and clean checkout.
Windows 735 x64-unit, 729 x86-unit, 65 x64-integration, 14 additional profile cases,
RunOS governance and 19 release identities checked. The x64 negative check timed out under load and passed in isolation. See the retained first-run record.
Next authorized layer is S17.

## S17 admission and implementation

From cc793c857. Reconcile Soft and WHP ownership. Keep backend selection at link time.
P1 Shared, P2 MyNES, P3 MyRaidenII, P4 NXVM.
[Seven gates](../etc/evidence/t600-s17.md) and [receipts](../etc/evidence/t600-s17.json).

## S17 acceptance

P5 accepts 3a5015658, c38276103, fb19aa17f, 7f95f2d81.
Reviewed the published changes, verified each remote revision and clean checkout.
Windows 735 x64-unit, 729 x86-unit, 65 x64-integration, 14 additional profile cases,
RunOS governance and 19 release identities checked. The controlled repeat did not reproduce the initial Soft timing regression.
Next authorized layer is S18.

## S18 admission and implementation

From d006faff0. Consolidate configuration and state checks. Index the final route set once. Review the failed batch and prior owner.
P1 Shared, P2 MyNES, P3 MyRaidenII, P4 NXVM.
[Seven gates](../etc/evidence/t600-s18.md) and [receipts](../etc/evidence/t600-s18.json).

## S18 acceptance

P5 accepts e165a2b1b, 00bc53245, acaf9f745, d9c990619.
Reviewed the published changes, verified each remote revision and clean checkout.
Windows 735 x64-unit, 729 x86-unit, 65 x64-integration, 14 additional profile cases,
RunOS governance and 19 release identities checked. The x86 Lib self-test passed in isolation after the recorded timeout. All 14 native probes passed.
Pause before S19 for owner review.

## S19 admission and implementation

Owner resumed the final batch at e2e7ac2be. Reconcile all earlier rows,
the root aggregates and the release boundary. See the [seven decisions](../etc/evidence/t600-s19.md)
and [receipts](../etc/evidence/t600-s19.json). P1 Shared fixture and
publication contracts, P2 MyNES pair, P3 MyRaidenII Console caller and
pair, P4 NXVM registrations, receiving callers and fifteen PC files.
One Large run covers the identical executable inputs for S20.

## S19 acceptance

Accepted at c10b11cca after remote and clean checkout verification.
Shared f921e9d1c, MyNES fafd5ab6f and MyRaidenII 3e8537645 precede
the PC delivery. Both unit inventories, 79 integration cases, RunOS,
diagnostics and 14 receiving probes reconciled. No skipped cases.
Removed 355 isolated probe files after review. Retain the same graph
receipts for S20. Frozen identities unchanged.

## S20 admission

Start at 10a96c218 after S19. The owner authorized cumulative review
and closure. Check all 20 ledger rows against 242e3b256 and verify
S19 Large input identity against c10b11cca. Keep all eight frozen
trees. Reconcile release hashes, actual links, registrations, residual
limits, documentation, remote master and workspace. No planned code
or asset delta. Requalify if those inputs change.

## S20 final review and T600 acceptance

Entry 10a96c218. Admission 4e6d547cc. The owner requested completion of
both integrated stages. No new code, test, build or release input in S20.
1,730 files at entry and exit, no changed function, entry or exit point.
The [archived plan](M5-T600-component-quality-proposal.md) covers every
row above. S1–S13 reviewed paired sources, tests and RunOS. S14 covered
automation. S15–S18 reconciled layers. S19 checked the combined graph.

Compared with 242e3b256 the source, test, tools, cmake, app-runos
and root build inventory grows from 1,700 to 1,730 files. Excluding the
302 frozen files, 1,398 become 1,428. Final counts are 439 src, 822 test,
40 tools, 120 cmake, five app-runos and two root files. Git recognizes
the PE verifier move. Across these roots 492 files changed, +9,856
and -11,780, net -1,924. Restricted to src alone +1,422/-2,399 and
test alone +8,027/-8,787. Do not add path-restricted totals because
the move crosses roots. The only changed assets are the 19 releases.

1. **Accepted, preconditions.** S1–S13 owner reviews and S15–S19
   negative and lifecycle checks preserve actual host, input, guest and
   partial construction failures. Common admission and publication now
   reject missing mandatory inputs at their owner. No fallback backend.
2. **Accepted, direction.** All eight initial tree IDs match. S19
   [graph and PE receipts](../etc/evidence/t600-s19.json) trace both
   final Windows graphs. Keep Base neutral and select Soft or WHP at
   link time. Host matrices are tests. No sibling product dependency.
3. **Accepted, reuse.** S15 AT and CMOS work, S16 board media and
   instruction fixtures, S17 CPU lifetime and S18 route indexing each
   have one owner. S19 removed 40 duplicate executions across widths.
   Keep the trace pair. The [digest question](../etc/evidence/t600-s15.md)
   is a possible future frozen Lib capability, with no compatible inner
   implementation to call today. Do not introduce an App dependency.
4. **Accepted, complexity.** Use individual round deltas, since the same
   functions recur across layers. S17 production decisions 134 to 119,
   S18 198 to 169. S19 test decisions 851 to 844. Peak 68 remains in
   the touched test set. No general claim that every function shrank.
5. **Accepted, clarity.** S14 kept a single automation order. S19
   resolved the S18 handoff items, including guard and setup ownership,
   profile identities, strict inventories, aggregate reachability and
   publication checks. Review scope includes tools and diagnostic paths.
6. **Accepted, measurements.** S20 compares committed file and release
   identities, with no new runtime work to time. Keep individual
   implementation comparisons and raw samples rather than summing
   unrelated workloads. The [S19 checker results](../etc/evidence/t600-s19.md)
   show a lower median despite wider coverage. No emulator speed claim.
7. **Accepted, cumulative Large.** Compared every non-document input
   with c10b11cca. Verified committed bytes and deployed SHA-256 for
   all eight software pairs and three x64 WHP products. The combined
   run covers 715 and 709 units, 65 plus 14 x64 integrations, RunOS,
   two diagnostic self-checks and 14 receiving probes. No missing
   cases. The automation index failure and single pass after staging
   remain recorded. Retain historical MyPC110 timing and POST observations
   in S11, S12 and S15. Passing endpoints do not establish absence of
   intermittency. No Linux or new hardware qualification.

Close T600 at S20. Preserve the queue and existing TODO limits.
No subsequent task admitted.

## S21 corrective admission and T600 reacceptance

On 2026-12-17 the owner authorized one replacement of the eight frozen
trees, interface naming in all components and Windows-only Large after
RunOS T6 S4 paused at ebcf79ba2. No new product behavior or version.
Reviewed the guides, source policies, S20, queue, shared rules and this
correction. Td S196 set the rule. S21 P1 69a8706d6 admitted the work.
P2 8246784ab Shared, P3 21695865c PC family, P4 9c01f7dba MyNES,
P5 f4bbfcee4 MyRaidenII and P6 bd9e60bb4 runos form one receiving
set. Use the combined revision for builds. Each push was checked against
remote master. The coordinator reviewed the actual changes in a separate
pass in the same session. See [S21 receipts](../etc/evidence/t600-s21.json)
and the [pinned trees](../../../tools/nxvm/shared_baseline.json).

1. **Preconditions.** Kept existing guest ranges, allocation, storage
   errors and teardown. New probes exercise actual failures or invalid
   dependencies. No change to guest execution or native platform selection.
2. **Direction.** Replaced the P57 freeze with exact SoftPC 0ff23afa
   trees, including tests and manifests. Compared 306 file blobs and all
   eight Git tree IDs. Checked 1,448 C files, headers and input templates.
   Renamed 80 headers across the refresh and consumers. A suffix never
   grants backend access. The portable Machine test excludes the two
   representation contracts that bind Base to Soft and WHP. Only the
   owning unit fixture inspects PC110 card and audio internals or MyNES
   cartridge, controller and rendering state. Production uses no fixture.
3. **Redundancy.** Production src and RunOS src changed by +263/-280
   lines. Combined src, test, tools, cmake and RunOS changed by +3550/-3003,
   including manifests and imported tests. No forwarding headers or
   duplicate math facade. Upstream Types math.h is optional and still
   lacks the suffix. Four implementation files use the exact ISO C
   functions that its macros name. The new Node check resolves Git paths,
   comments, continuations and consumer identity across package roots.
   Existing package gates retain responsibility for provider policy.
4. **Decisions.** Against the handoff, all 77 changed production C
   translation units have identical bodies after removing includes and
   expanding the four math aliases. No changed production branches.
   The receipt gives changed test functions before and after, null for
   absent functions, using lexical C decisions including short circuit
   operators and one entry per function. Changed test bodies have 301 to
   316 decisions. Peak 36 to 37 in the controller diagnostic. Its one
   new branch propagates trace-copy errors. The performance diagnostic
   adds one audio read status check. Counts include relocated upstream
   probes, fixture operations and assertions, without macro expansion.
5. **Failure review.** Initial PC110 fixture compilation lacked file and
   PCM declarations. A concurrent MyNES fixture edit left a stale object.
   The Machine glob also collected a trace-only backend symbol. Fixed
   direct includes and portable selection and rebuilt both widths. The
   deliberate duplicate-source rejection inside the specialized gates
   is expected. Two boundary selftests timed out during parallel builds.
   An empty diagnostic selection was discarded. Idle rerun passed in
   28.70 and 15.72 s before both complete suites passed unchanged.
6. **Measurement.** Retain S20 cumulative findings. No changed runtime
   algorithm to benchmark. For the new whole-tree gate, one warmup and
   five serial checks on the Windows host, identical inputs, no discarded
   samples, 60 s CTest limit, zero violations and all rejection probes
   required. First baseline median 404.38 ms wall (373.03–423.33),
   266 ms Node CPU median excluding child Git. Raw pairs in the receipt.
   MyNES text and graphics conversion checks also passed.
7. **Coverage.** Matched distinct CTest plans, logs and XML. Release
   x86 710/710 and x64 716/716 units, default x64 integration 65/65,
   Model 40 6/6, AT 5/5, XT 3/3, both Model 40 diagnostics and RunOS
   15/15 plus two link checks. No skips. Each width added one graph
   check. MyNES six owner ROMs in both modes on both widths and both
   input modes passed. Verified 19 published PE identities, backends,
   revisions, INIs and hashes plus stripped RunOS 0.1.0006 with unchanged
   import libraries. DOS overlay, direct persistence, restart and native
   interaction passed on disposable media. Preserved original inputs.

All 14 receiving probes passed after correcting two harness mistakes.
Legacy PC installers need the Setup prompt instead of a DOS shell.
MyRaidenII uses Window with Console control. Both widths passed startup
and interaction. NXVM passed three Window checks and WHP Console.
MyOB300 WHP reached 302f07c5. MyPC110 WHP fresh boot passed. Two
lifecycle attempts stopped at a1363b2c at the 235 s observation limit.
Equal input digests and unchanged criteria yielded 68a22286 on frames
23, 44 and 66 of the third run. Preserve both misses and the
[known variation](../etc/evidence/t600-s11.md). No claim of a fix.
No Linux build, physical hardware or new elevated VHD mount qualification.
The initial read-only inventory used the default PowerShell host before
the CMD rule was identified. Subsequent work used CMD, CMake and Node.

Four documentation gates, RunOS governance, LF, indexed links and Git
allocation checked. Close S21 and T600 again. Queue and TODO unchanged.
Return the clean worktree to RunOS for its own next admission.

## S22 SoftPC refresh

On 2026-12-17 the owner requested a new corrective S after S21 and
RunOS T9 S3 acceptance at 303367481. P1 3a2f33427 admitted exact import,
receiving repairs and Windows Large. Accept P2 8eefd0db5 Shared,
P3 3f4b45d45 PC and evidence, P4 a0337b4d1 MyNES, P5 439b344f1
MyRaidenII and P6 36e6e64d7 RunOS as one buildable delivery. Each push
matched remote master. The single writer reviewed the combined result
again as coordinator. Retain S20 and S21 findings for unchanged paths.
From the parent of 2367a7dda through P6 the cumulative src, test, tools,
cmake and app-runos diff covers 1,132 files (+19,062/-14,956).
See [S22 receipts](../etc/evidence/t600-s22.json) for plans, actuals,
function scores, timing, failures and deployed identities.

1. **Preconditions passed.** The receiving Machine checks byte counts,
   window bounds and wrap at the request boundary. The paused Core owns
   access, translation and faults. Preserve ordered reads, interleaved
   pairs, descending moves to higher addresses and stop on first failure.
   The mapping test covers both overlap directions, bit 31 and bad ranges.
2. **Direction passed.** Replaced the S21 pin with SoftPC 05ced949.
   All 312 blobs including eight manifests and all eight staged tree IDs
   match. SoftPC 6c21b2c3 has identical trees. Base selects Windows
   SHA-256 through Types. No sibling dependency or new backend access.
   Reviewed callback, pixel, audio and storage consumers and other debug
   providers. Header, dependency and specialized gates passed.
3. **Redundancy passed.** S22 src +640/-565 and test +370/-45.
   One batch path uses existing Core calls without shadow state. The
   shared stream digest has fallible creation and completion. Converting
   existing application-local one-shot hashes would change error handling
   beyond this import. No additional digest implementation in the adapter.
4. **Complexity passed.** Same lexical C count as S21, null marks absent
   functions. Changed-body decisions fell 1,219 to 1,193, peak score 76
   to 73. Dispatch 46 to 54 covers five opcodes, range and routing.
   Search and transfer score 7 and 14. Mapping 58 to 60 invokes two new
   checks (16 and 4). Other increases cover overlay spans, PCM state,
   publication and callback contracts, register and batch semantics and
   corresponding fault and order assertions. No local fork of the pin.
5. **Failure review passed.** The initial focused link lacked the added
   digest object. Regenerated all three CMake graphs and passed mapping,
   both Release builds and ten standalone builds. Expected negative
   registration diagnostics and serial LTO notes required no suppression.
   The x64 boundary selftest timed out without diagnostic output at 60 s.
   Alone on unchanged inputs it passed in 31.40 s at the original limit.
   Cause unconfirmed. MyPC110 fresh boot first reached 00173/00163 but
   missed the expected whole-frame CRC (7c4464e6, 235 s limit). Only
   row zero columns 328 to 639 differed from the handoff prompt. One
   identical-input repeat recognized both prompts and reached 68a22286.
   Three further lifecycle checkpoints passed at frames 28, 52 and 74.
   Retain this variability. No guest or probe workaround.
6. **Measurement passed.** First integrated x64 Release workloads with
   expanded assertions, one warmup then five serial samples each on CPU 2.
   Keep all, require successful assertions within 30 s and the mapping OK
   marker. Wall includes launcher. Median wall/CPU ms for mapping
   230.95/31.25, linear 225.45/31.25, digest 209/31.25, clean and mixed
   reads 210.54/15.625, frame copy 210.65/15.625. Audio ring wrap via
   CMake 639.72/78.125 measures wrapper CPU only. Raw pairs include
   warmup, timer quantization and tails. Sixteen clean pages require one
   file read. The earlier suite lacks these operations or assertions.
   No comparable speedup claim.
7. **Coverage passed.** Matched verbose plans to unique XML and log cases.
   Units 713 x86, 719 x64 including one recovered timeout. Digest and
   storage read added on both, none removed. Integration 65 default and
   6/5/3 Model 40, AT and XT plus both Model 40 selftests. RunOS 17.
   No final failures or skips. Each standalone inventory maps 342 unit
   and four integration names to root coverage without duplicate suites.
   Checked 19 Windows receivers plus RunOS 0.1.0013, native DOS, graphics,
   text, three WHP products, ten native probes and 24 owner ROM runs
   with controller checks. Restored default profiles. Elapsed from main
   build start through media 3,013 s including investigation and overlap.
   No Linux builds, physical hardware or new elevated mount qualification.

Removed only S22 scratch (679 files, 243,635,034 bytes). Retain stable
caches and the pre-handoff stash. Close S22 and T600 again. Return to
RunOS with the candidate order unchanged.
