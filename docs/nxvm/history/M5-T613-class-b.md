# M5 T613 Public class B

## S1 admission

Owner selected the [proposal](../proposals/m5-class-b.md) at 8842d231f3. See the [packet](../states/CURRENT.md#active-packet). P1 admission, P2 specifies receiving targets for the owner-approved INI and App changes. Shared implementation and tests precede separate NXVM, MyNES and MyRaidenII deliveries. Keep RunOS outside this isolated development branch.

## S1 branch verification

P3 1c7de28d6f owns the B trees and x86-nxvm adapters. P4 e35051919b
pins them, P5 9cbbbcf773 and P6 65d899c622 adapt NES and Raiden.
The local B pairs differ from SoftPC 2aba1cd4. Class A stays identical.
SoftPC adoption needs the three B pairs, a matching INI consumer review
and a guest access callback in place of its private search and transfer loops.
No edits to SoftPC, CPU packages, RunOS, tracked firmware or releases.

Windows CMake 4.4.1, tools/test.cmd component NAME unit, both widths.
Plans count shared obligations. XML counts executions, not additional coverage.

| Component | Plan | XML | Receipt |
| --- | ---: | ---: | --- |
| app-utils | 12 | 10 | run-4109a29c-dde9-4e2e-a0cc-14cd58e0a086 |
| x86-debug | 26 | 21 | run-df255fb4-dac2-43a7-b8f9-ef72e651bfdf |
| ibmpc-product | 22 | 17 | run-f41c0bb8-009e-40c7-8005-da820d5c5b26 |
| x86-nxvm | 456 | 445 | run-e1e5d49a-b117-4e5c-b1e3-de31bea77236 |

All passed. Checked ordered windows, overlap and partial bus failure,
invalid spans, drive A help and messages, malformed sections, literal
hash and semicolon and paired quotes. All seven tracked INIs already
fit the new syntax. MyNES inline comment fixture migrated.

tools/test.cmd --from app-utils unit selected all eight Apps. Initial
run-6dff3724-9562-4df1-b6fb-fc51722ead04 lacked ignored firmware.
Verified two local firmware copies by SHA-256. In
run-fd3a3c6b-6c48-49db-adc6-1c3e0f61417d runos.vhd lacked the media
junction and three x86 batches remained outstanding. Restored the
prescribed local junction. tools/test.cmd app runos unit passed in
run-4d8720ca-21fc-432a-ba97-d43ef469caf7. No temporary VHD remained.
Repeated the affected matrix to prove the incomplete plan.
Run-ad24948e-2db9-4b3d-b564-85dbc3fff2f1 passed 34 batches, 705
obligations, 688 XML cases in 50.411 s cached. Do not add these
counts to the component runs. Header checks and documentation passed.
No Linux build, publishing, integrations or master update. S1 remains
open for coordinated Large acceptance and delivery. T613 remains open.

## S1 suspended at owner-directed S2 admission

Branch proof at 28cb82cafb stands. No Large receipt or release claimed.

### M5 T613 S1 Public class B

P3 through P6 passed [branch verification](../history/M5-T613-class-b.md#s1-branch-verification). Large delivery remains open.

| Field | Required record |
| --- | --- |
| Identifier Mode | Numeric M5 T613 S1 following closed T612 S3. |
| Admission And Approval | Owner request at 8842d231f3 approves isolated NXVM class B changes and INI migration without legacy dialects. Scope exception to SoftPC freeze for B only. |
| Objective | Share linear debug operations, INI grammar and drive A help and messages. |
| Non-goals | No class A edits, CPU changes, hardware split, sibling writes, RunOS changes or Linux products. |
| Reference Baseline | origin/master 8842d231f3, SoftPC 2aba1cd4. |
| Candidate Proposal | [Class B](../proposals/m5-class-b.md) and [record](../history/M5-T613-class-b.md). |
| Files And ABI Surface | Shared owns B src/test, x86-nxvm adapters and selection. NXVM owns five PC link inputs and pins. MyNES and MyRaidenII own their INI consumers and fixtures. In-process C interfaces only. |
| Applicable Rules | [Guide](../README.md), execution, architecture, coding, documentation and UI. Keep private headers private, manifests exact, targets optional and A unchanged. |
| Verification | Windows x86 and x64 component positives and negatives, five PC, MyNES and MyRaidenII consumer builds and units, documentation, diff and remote tree checks. Large acceptance under active RunOS boundary before final integration. |
| Expected Markers | No duplicate parser or linear algorithms. Exact fault prefix, section errors and drive A help. No frozen A drift. |
| Asset Needs | Existing tracked configuration and isolated Windows outputs. No new media. |
| Reporting Requirements | Record changed contracts, test results, omissions, drift from upstream and branch HEAD. |
| Stop Conditions | Conflicting ownership, unsafe deployment or failed gate blocks integration. |
| Exit Criteria | Reviewed implementation, required Windows receipts and clean verified delivery. Keep open pending acceptance. |
| Original Owner Request | Implement public B first from latest commit in a new NXVM S worktree. Unify debugger and permit INI updates. |
| Similar-Issue Sweep | Inspect five PC apps, NES, Raiden, RunOS and SoftPC consumers, fixtures, link isolation and error paths. |

## S2 branch verification

P1 8cef79fbf7 admitted the branch. Shared P2 4fab01701d split Hardware,
Machine and Product. NXVM P3 6a644c2d60 binds five Apps and checks their
selected compositions. RunOS P4 7cc01264d6 uses Hardware directly. MyNES
P5 9f988d8dd4 and MyRaidenII P6 9147a55683 use directory build names.
Compared all 18 A/B/C trees with 28cb82cafb. No drift.

All 20 top-level src names resolve as native Ninja targets on Windows x64.
nxvm-machine belongs to the shared runtime. app-nxvm-machine is the
default App composition. The eight App entry targets retain published
filenames. Hardware owns the optional input and display adapter. Removed
the test-only default Set 2 wrapper and redundant frame declaration header.
Runtime and media point inward. Product retains composition and the INI
schema. Only Board and chip implementations drive the hardware core.
The package verifier rejects foreign build targets and reverse links.

Windows CMake 4.4.1. All three source and test packages configured
independently. Hardware also built with NXVM_HARDWARE_ADAPTER disabled
without KVM. Header, DAG, negative probes, ten preflight manifests,
19 boundary checks and all four documentation gates passed. Both
widths passed the strict direct compilation matrix with no deferrals.

Initial configuration exposed duplicate media test registration and
obsolete App target references. The preflight count and boundary probes
still assumed one package. Corrected the fixtures and verified rejections.
run-ac3eed49-7f45-4c9f-9b9e-ea40a81a759d failed the direct compile gate.
Use the public header to expose the IBM PC interface target and preserve
the sole entry compilation owner. run-20fee810-c648-4fb7-8fa5-8dcf18515483
failed registration-formats. Added both new CTest fixture directories.
tools/test.cmd unit passed in run-c26bab59-717c-4c37-824d-e7ba01678da0.
After final naming and package documentation review the same command
passed in run-742168e8-da64-48da-a285-5b8f44625e0b in 118.643 seconds.
The x86 and x64 plan contained 1423 unit and 38 check obligations,
1370 XML executions after reuse. Hardware, Machine and Product accounted
for 215, 14 and 9 obligations per width. Both RunOS link probes selected.

No Linux build, guest trials, integration runs, deployment or master
changes. The branch remains open pending coordinated Large acceptance.

## S3 ten-tree import

P1 5dc6d6044e admitted the import against 533dd65f0c. The upstream
advanced from 52dc86bd to b482d1c2c94dda83a551715b32e58d74811e16d3.
Shared P2 040b13755a imported all ten trees and removed the utility pair.
P3 8fc58f6a1a pins their Git tree IDs and adapts PC checks. P4 99fce7a7d2,
P5 c2d576f050 and P6 c9dcecf190 adapt NES, Raiden and RunOS. P7 2931d0e650
records the tested boundary fixtures. No upstream workspace dependency.

Lib INI owns lexical records. PC, NES and Raiden own field policies.
Only NES selects Emulator Snapshot. RunOS links neither. The local
CPU and board packages use renamed Lib targets and registration helpers.
The two stale-name negative probes remain byte-identical to upstream.
No forwarding aliases or duplicate parsing implementations.

The first run stopped on a stale CPU contract CTest slot. Preserved the
unleased old input in run-2ded1766-0329-4005-848e-beb164f2acfc.
Updating the owner-specific edge checker during the next build invalidated
run-38ad493d-4089-4218-8b0f-7c20f90f6485. Reran with stable inputs.
Windows tools/test.cmd unit passed in run-48dc9de6-4181-43d4-bfd1-1111e07bff67
in 137.894 seconds. 1415 unit and 38 check obligations, 1364 XML cases,
no failures or skips. Both widths executed lib.ini/ini and
emulator.snapshot/snapshot. Verified the new target graph, receiver links,
header policy, boundary probes and all ten shared tree hashes.

No Linux artifacts, guest installation, integration suite or deployment.
Large acceptance remains pending coordination with RunOS.

## S4 local declaration ownership

P1 cb1b2cc44b and Shared P2 be4d50ec81. Windows Small run-4c2f633c-0e27-4027-b9eb-6f1838b6c859
passed 1453 obligations in 108.601 seconds including build 23.667 and tests
73.358. Published and verified 18 Windows receivers through P6 098d1b17ca.
The CMD caller included literal outer quotes in P3–P6 subjects. Keep the
published history and remove redundant argument quoting on future calls.

1. No guest path changed. The verifier shares the include scan and file reads.
2. No C decisions changed. Lexical declaration parsing handles nested scopes
   separately from policy checks and is not compiler expansion evidence.
3. Repository tests own the checker and local pending inventory.
4. No production delta. Use a digest per nonempty root rather than copying
   15191 lexical records. These include declarations awaiting ABI review.
5. No product edges. All ten source/test directories unchanged from 980f942fd0.
6. Exact file and kind negatives, private helpers, main, macro, type, tag,
   enumerator and object probes passed. Checked linker wrap names in Ninja.
7. One Small run. Corrected PowerShell quoting on the documentation command.
   Four documentation checks and remote verification passed.
8. Preserve 50 entry/link bindings. Full subpath alignment follows by owner.
   Large pending S18. No Linux build or RunOS task change.

## S5 graph and slot checks

Shared P1 a53985487a. Preserve registration IDs, labels and scheduling.
Use a distinct stable scratch key for WHP contract subsets only. The
full, subset, full sequence proves separation and reuse and rejects
changes to leased CTest inputs. Verify root target names for registered
local receivers against Ninja in both widths, including an App negative.

Standalone coverage passed. Small run-1f16fc3e-783b-4f9f-835d-43119d857460 failed
because the new fixture reused a path from the standalone invocation.
Bound the simulated route to a stable location and ran the fixture twice.
Small run-52baa1ba-0676-476f-817f-572c889e96ff passed 1453 obligations in
88.138 seconds. Build 8.496, tests 68.484. P2–P5 published 18 checked
receivers through 818fd7cf83. Verified remote and clean tree.

No product source, C control flow, runtime allocation or layer changes.
The existing automation gate owns the target check. The existing coverage
fixture exercises the lease boundary without duplicating test execution.
No guest performance claim. Remaining S5 work includes historical smoke
targets, selector consumers and helper names. No unrestricted acceptance.

### S5 package routes and S4 recheck

P7 aa5f136a01 and P8 29f79b07f7. C callback typedef probes found a
return-type misclassification in S4. Corrected pointer precedence, added
an exact callback probe and recalculated affected keys. The pending count
fell by one because one callback already met its prefix. Binding list
unchanged. Macro-generated symbols still need actual compilation.

Migrated Hardware, Machine and Soft CPU driver targets and consumers.
Removed legacy suite naming. Retained separate observable and ordinary
diagnostic profiles after run-d320a919-bdb4-4acf-9e96-1969705f6133
caught a name collision. Run-7563a1ba-ee4f-4242-8979-9e6f69d292c1
caught the WHP auxiliary registration gap. Verify component executables
against the declared auxiliary list as well as primary targets. The
registration gate passed 319 routes and direct compilation retained all
393 rows. Compared Small selections by graph, translated ID and class.
All 1453 unique entries correspond in both directions. No test was removed.
Small run-6ae488a2-e2f6-49ce-a5a3-f7627fe018ef passed in 99.682 seconds.
P9–P12 published all 18 receivers through 5ace3236b4, remote verified.

No guest implementation or C control flow changed. The suite now derives
its dispatch entries from paths, without a second legacy case branch.
No new dependency or test invocation. Retain separate WHP and observable
contracts. S5 remains open for application names, helpers and verification.
Recheck the VBE helper with its RunOS consumer before cutover.

### S5 App targets and final audit

P14–P18 c7b712d4ca through 412d09b193 migrated App test targets and
local helpers. P19–P22 published 18 verified receivers through a834a021ab.
RunOS idle, active record unchanged. Checked the 17 formal and one preview
receivers, clean master and matching remote. Upstream pairs unchanged.

1. No guest code changed. New names invalidated per-target LTO caches once.
2. No C branch changes. Removed a duplicate PC scenario dispatch arm.
3. App targets belong to the App, including fixtures. Keep both observable
   CPU faults and both EGA profiles, which have distinct compile contracts.
4. Removed duplicate conditions. No extra test process for the graph check.
5. Checked the VBE and profile consumers. Run 58652c72 failed on the dynamic
   profile call. Updated the computed command and verified both widths.
6. The 1619 registrations retained their properties and arguments after name
   translation except for the new header checker graph input. All 1453
   Small selections correspond one to one. No integrations executed.
7. Small run-b3a603fd-915d-4cc9-8dc4-05d78eab9eda passed in 395.456 s.
   Replay exposed a floppy matrix lane difference. Repaired that selection
   and checked all 1530 scheduled entries with zero task or lock differences.
   Final run-a7bd0fb0-935e-4b73-801c-e0d19e6c1d08 passed in 102.594 s
   including build 18.072 and tests 72.225. Direct strict matrix 393/393.
8. All 181 App test object targets in x64 have the App test prefix.
   Both compiler graphs passed path checks. Local helper scan found no
   remaining owner mismatch. Wrong helper, foreign App target and path
   negatives rejected. Keep public App selector IDs where independent
   of the target. Profile-bound PC registrations keep their receiver IDs.

S5 Small complete. Integration behavior remains an S18 obligation.

## S6 Product audit

From 369e3af944. P1 Shared 5218dcfdcb, P2 NXVM 69dfb2c4d5,
then reviewed Windows candidates by owner. Checked the remote at each push.

1. Copy directory and leaf once. Count a separator only when required.
   No throughput claim. Kept the literal fixture join distinct from media
   path policy for drive and rooted names.
2. Static branch estimate over 11 production C/H files went from 192
   to 191 across 27 functions, peak 22 in INI parsing. Ten test files
   went from 520 to 523 across 61 functions, peak 73 in a test driver.
3. Composition owns joining and the request limit. Kept the factory
   release and startup save and retry contracts with their failure tests.
4. Removed the second join implementation, absolute wrapper, duplicate
   include and redundant empty-slot test. Sequential slot count and a
   zeroed request exclude a second write. Production grew by six lines
   including the contract, tests by seven with the new cases.
5. Matched five PC consumers, computed version readers and three App
   execution providers. Accounted for 113 Product test declarations,
   including 15 exact external bindings. No new package dependency.
6. Exact fit failed before repair. Exact fit and one-byte overflow now
   pass with invalid output cleared. Kept all four composition drivers,
   setup and product scenarios. Integration execution remains for S18.
7. Initial Small ea9593ad passed in 126.467 s. Deep naming exposed a
   candidate reader failure in dfe77194 and a separate App version
   mismatch in the targeted CMake probe. Repaired both. Artifact roots
   passed. Final Small run-8b9f5897-abe4-4e15-93ed-0fb3dc3e1d1a passed in
   116.561 s including build 19.002 and tests 83.815.
8. Require subdirectory names including setup and integration paths.
   Wrong-path and matching-path probes passed. Preserved App-owned
   guards and verified both manifests and the frozen upstream pairs.

S6 Small complete. S7 covers Machine runtime, media and test consumers.

## S7 Machine audit

From a0042dd0cf. P1 Shared 82c60528a0, P2 NXVM 17d9efa935,
followed by owner-specific Windows releases and remote checks.

1. Clear the response once at the request boundary. Avoid repeated
   watch conversion and checks of non-null private subobjects. No timing
   claim. Retain observation, lease and failure status semantics.
2. Same branch estimate over 37 production files fell from 960 to 950,
   160 to 161 functions. Dispatch peak 51 to 41 including operation
   labels. All 26 debug constants retained. In 32 test files the total
   rose from 1245 to 1249, 150 functions. The peak 97 is a sequential
   runner delivery scenario with distinct intermediate assertions.
3. Runtime owns execution and Media owns disk types and identifiers.
   Both use the same primary IDs. Keep board media provider contracts.
4. Removed five unused constants, two repeated IDs and duplicate response
   clearing. Production 3768 to 3750 lines. Tests 4026 to 4035.
5. Updated generator, five App consumers, Product, fixtures and boundary
   checks. Preserved eight exact injection macros and Product substitutes.
6. Debug mapping passed with null context, zero transfer and zero
   failure length checks. Kept all existing smoke drivers and strict
   compilation rows (393). No integration execution in Small.
7. f6fe4095 exposed the firmware generator. ac0cb971 exposed the stale
   keyboard fixture selector. Fixed both. Keyboard gate then passed.
   Windows Small run-22c770b4-119c-4f25-92fb-a50a6498ef17 passed in
   159.813 s with build 37.913 and tests 109.833.
8. Enforced paths on runtime, support and media declarations. Unwrapped
   C linkage blocks on migrated roots and verified a hidden typedef
   negative. Retired both Machine inventories without accepting drift
   elsewhere. Updated four manifests. Frozen upstream pairs unchanged.

S7 Small complete. S8 covers Adapter and input consumers.

## S8 Adapter audit

From f0dbb6f34c. Shared 9576973f98, NXVM 15f42b5961 and RunOS
consumer updates followed by verified owner releases.

1. Clamp signed 32-bit deltas before narrowing and inverting Y. Avoid
   negating the most negative 32-bit value. Traditional PC pays two
   bounded checks per axis. No measured performance claim.
2. Adapter production estimate 122 to 125 in eight to nine functions,
   peak 35 in keyboard mapping. Moving the three-point motion helper
   out of RunOS offsets that increase. Adapter test estimate stable at
   176 in nine functions, peak 82 in the frame scenario.
3. Coordinate conversion belongs to Adapter. Keep PS/2 encoding in
   the device and disabled reporting policy in RunOS. Preserve the
   public three-button result and null destination error.
4. Removed RunOS motion helper. Six production files grew from 442 to
   450 lines, RunOS lost seven lines. Tests grew by six. Keep both
   snapshot admission before publication and direct conversion checks
   because RunOS does not pass through the Machine cache.
5. Changed only the necessary consumers. RunOS session idle at review.
   No board or chip dependency on Adapter. No upstream diff.
6. New signed limits and just-outside-16-bit cases failed on old mapping
   and passed on repaired mapping. This reproduces the API defect only.
   Retained keyboard sets, frame conversion and negative cases.
7. Windows Small run-c6deb4e0-16b0-4bdb-8197-52a60b6b9a83 passed in
   139.566 s including build 40.509 and tests 88.256. Integration at S18.
8. Removed 20 source and 15 test Adapter inventory rows and one RunOS
   helper. Require full path on Adapter. Updated five manifests.

S8 Small complete. S9 covers boards and firmware.

## S9 Board and firmware audit

Started at 54551447e2. Four Windows Small rounds, each reviewed by
owner and pushed with verified release candidates and remote checks.

1. No guest loop or timing change intended. Compared generated VBE ROM
   bytes by SHA-256 before and after. Both profiles are 8192 bytes with
   zero byte sum modulo 256. RunOS digest
   461e322856fdda9fe1bb4583bb25fcc6d8d5fb9138abfb4cc4ad2021d5e2d43d,
   both fixture widths c2c2f897613c4928c695656da72e0a1d0a9dd650335e33300eb534ad802a770d.
2. Board-only branch estimate unchanged at 2260 for 441 production
   functions in 68 files, peak 39 in deadline observation. Retain clock
   and device arbitration order. Before the topology merge, 223 test
   files went from 1424 functions to 1423 and 14715 points to 14714,
   peak 244 in a scenario driver. No test assertions removed.
3. Separate base, AT, XT and firmware owners. Keep opaque core declarations
   and external substitutes by file. The generator emits the VBE owner name.
4. One AUX read implementation serves two targets. Further review found
   nine topology entries outside board support. Merged their two used
   probes into board support and removed two uncalled helpers. Two fewer
   files, one fewer object target and 31 net lines removed in that round.
5. Matched private I/O APIC tags, embedded parity access, timing defines,
   included drivers and board client calls. Kept the 8088 override and
   original 8086 defaults. Updated CMake positive and negative patterns.
6. VBE boot, both timing runner builds, AT keyboard fixture and both
   topology tests passed. Failures 979b5fde and 90a4c7cf exposed tag and
   parity mismatches. 4951eb37, b7600491 and 02e126f8 exposed timing
   and included test clients. Fixed the port rejection name collision
   found in the focused board build. Integration deferred to S18.
7. Small receipts and times excluding subsequent Git operations
   - P1–P6 run-50c2ce8e-81df-4cc3-b471-6017ae2d36e7 107.083 s
   - P7–P15 run-ddc7507e-ff63-4f2a-b69e-2b8c35449887 189.595 s
   - P16–P23 run-589246d5-97a9-416a-a893-05ec135d54cc 148.466 s
   - P24–P29 run-6a349f60-aca8-48c8-89bc-42b7377c7e49 97.652 s
8. Enforced board and VBE paths, checked the static assertion false
   positive and subsequent unowned declaration. Exact repeated macro
   bindings remain file-local. Only chips remain in the Hardware
   inventories (1780 source and 343 test). Frozen upstream pairs unchanged.

S9 Small complete. S10 covers chips and dependent declarations.

## S10 Chip audit

From 5663632efb. P1–P8 through 4987990083, then P9 4e7db986f9 and
qualified owner releases with remote checks.

1. Text color selection uses only the low nibble for both RGBI and EGA.
   Compute 16 entries and repeat to fill 256. Keep explicit blanking.
   Compute cursor skew once per capture. No measured frame rate claim.
2. Branch estimate stable at 4497 for 60 production files. Functions
   691 to 692. Text snapshot fell from 65 to 60. Peak now 62 in Xebec
   command dispatch. Test total 4580 to 4582, 327 functions, peak 280
   in a scenario driver. No assertions removed.
3. All 18 chip owners qualified. Retain distinct optical protocols,
   video modes and device-selective builds. No board dependencies added.
4. Removed repeated enhanced mode decision and redundant cursor bound
   since skew is nonnegative and promoted sum fits int. Production grew
   by eight lines with a separate palette helper. Tests grew by four.
5. Updated board, App, firmware layout reader, CMake gates and injected
   controller bindings. Rechecked S9 VBE image hashes. No frozen change.
6. Fixed embedded ECC reference, PIC parameter and FDC and HDC fixture
   field collisions found by targeted builds. 41/41 x64 chip tests
   passed twice including palette repetitions. Integration remains S18.
7. Small run-288a477b-9c8a-4665-9f07-a14997c1e929 passed in 260.832 s.
   cb7f5415 passed in 140.816 s. After breaking out text palette,
   run-9e11caf8-e54a-4461-abc0-f3eea6eec9dd passed in 130.062 s,
   build 27.117 and tests 91.996.
8. Removed remaining 1780 production and 343 test inventory rows.
   Verified exact allocator substitutions and all local D paths.
   No residual Hardware, Machine or Product ownership entries.

S10 Small complete. S11 covers CPU Base and its consumers.

## S11 Base audit

From 00ace437a7. P1–P5 through 4b920a3e2a and P6–P18 through 38cb654fb3 verified by
owner against the second Small receipt.

1. Preserve candidate order and one live query per selected provider.
   No new caches, copies or extra lookups. No speedup claim.
2. Static production estimate 1769 unchanged across 301 to 302 functions.
   Route resolver peak 55 to 51, shared query 4. Decode switch counts
   include opcode labels. Tests 549 to 559 across 71 functions, peak 37.
3. Keep policy in Base, separate software and WHP implementations.
   Base owns opaque execution types and the provider ABI.
4. Combine terminal provider outputs and failure handling. Preserve
   unsupported fallthrough, split spans, raw priority and alias order.
   52 production files 7764 to 7758 lines, 14 test files 1827 to 1839.
5. Reviewed backend definitions, substitutions, wrapped linker names,
   source predicates, generated contract probes and PGO workload.
   No changes to the five upstream pairs. RunOS callers only.
6. Used concrete Ninja targets after an absent aggregate. Base 17/17
   twice including raw and decoded query fault probes in the second run.
   Static boundaries and controller check passed. No Linux build.
7. First attempt run-39e7b8af-fa52-4d3a-951e-a01d5699e73a failed on
   missing profiles after function renames. Retrained both Windows
   widths for each new instrumented input with strict checks retained.
   Small run-785a7df8-6d7d-4db0-8b26-d05e133a57ab 559.956 s and
   run-b3e479d2-843f-4cb7-b928-4049f7ee3dee 672.929 s passed.
   Second build 550.356 s, tests 109.494 s. Integration remains S18.
8. Retired 650 production and 68 test inventory rows. Checked nested
   names and C linkage. Kept exact bindings for disabled trace macro,
   test allocators and contract implementations. No Base entries pending.

S11 Small complete. S12 covers software CPU and its consumers.

## S12 Software CPU audit

From 08bc96227f. P1–P8 through c78aefe0ea, P9–P15 through 420759b773,
then P16–P22 through f5cdee7666 under the last Small receipt.

1. No new execution branches or timing table walks. Trained both Windows
   widths on the renamed target and final instruction handlers with
   missing-profile and coverage-mismatch errors enabled. No throughput claim.
2. Static estimate unchanged for 861 functions at 8346 and 2303 test
   functions at 33870. Peaks 377 in primary instruction cost and 173 in
   cache task timing. Preserve explicit opcode and cost cases.
3. Root implementation is x86-core-soft, observation variant uses its
   suffix. Keep the final-link machine API independent of implementation.
4. Removed the empty path marker and the static void disguise. Production
   26935 to 26896 lines. Tests stable at 86481. No timing policy change.
5. Migrated FPU, CPU, Machine, generated handlers, manifests, PGO training,
   negative probes, software/WHP symbol checks and consumer targets together.
   Verified two test-only substitutions in preprocessed CPU interfaces.
6. Restored the bus timing test path after a type collision. Fixed negative
   fixture strings. Eight boundary and decoder checks passed. Fixed field
   collisions after run-95e17043-0632-4dbe-9a35-5f71e637de01 and reran
   SMM, prefetch and transaction tests 3/3. Fixed protected fixture checks
   after run-97c76811-9d02-4c9f-b0bc-4957bc1eae67. Both widths passed
   the 44-owner check. S11 test names retained, x64 195 and x86 194.
7. Windows Small passed run-c87feecd-8053-4d51-9f84-c257f2cbce6e
   207.972 s, run-e3069043-2b53-41f6-905d-162de0c042b0 555.671 s and
   run-a9aea65d-85a1-48d3-92e8-16ccb0506634 129.494 s after cached
   rebuild. No Linux build. Integration at S18.
8. Retired 1455 production and 3141 test inventory rows. Reviewed C linkage,
   48 conditional and 14 string handlers. GCC preprocessing exposed four
   declarations after macro calls. Added a negative pair and verified
   generated and following names. No software CPU entries pending.

S12 Small complete. S13 covers WHP and its consumers.

## S13 WHP audit

From b861c71f89. P1–P5 through 32d1b36813 verified against the Windows Small receipt.

1. Preserved register batches, translation caches, speculative read guards
   and interrupt scheduling. No new copies or measured speedup.
2. Unchanged static estimate of 1818 across 172 functions and 1100
   across 163 test functions. Peaks 81 in operand dispatch and 79 in
   reset scenarios. Preserve device side-effect and segment rejection paths.
3. Qualified private backend and fixture names, including nested
   enumerators. Retained platform imports within the existing WHP backend.
4. Removed a redundant instruction typedef. Production 4385 to 4384 lines,
   tests 4515 to 4527 after separating grouped counters for inspection.
5. Preserved Base-owned operations and Windows ABI hooks. Updated scheduled
   poll substitution and linker option together. No RunOS source change.
6. Corrected pending and hold field collisions found by syntax probes.
   Preprocessed production declarations clean. All eight integration
   executables linked. Five x64 unit and link probes passed. Same twelve
   package inventory names. Actual integration remains S18.
7. Small run-abb0c970-e713-4cfc-b1e4-8f93c149925e passed in 103.616 s,
   build 20.677 and tests 70.323. No Linux build.
8. Retired 245 source and 231 test inventory entries. Checked source and
   integration paths, store fixture, manifests and stable selectors.

S13 Small complete. S14 covers the five traditional PC Apps.

## S14 traditional PC App audit

From 863d175678. All three Windows Small rounds passed after corrections.

1. Firmware generated for both widths matched ten prior byte counts and
   SHA-256 values across default, XT, AT, DSTN and test inputs. No speed claim.
2. Static functions / summed complexity / peak remained unchanged.

   | App | Production | Tests |
   | --- | --- | --- |
   | NXVM | 12/80/25 | 278/2873/119 |
   | My5160 | 7/39/15 | 9/153/70 |
   | My5170 | 7/56/37 | 23/270/84 |
   | MyPC110 | 151/976/33 | 82/2446/617 |
   | MyOB300 | 76/343/20 | 41/275/40 |

3. Moved 57 tracked test files to their owners. Kept diagnostics, support
   and integration outside unit discovery. Preserved selectors.
4. Removed redundant unit path segments. Kept distinct hardware cases
   including long PC110 test sequences. No new runtime wrappers.
5. Link failure run-4bfc610e-c4ba-4204-a51e-2f8555d37e51 identified
   the shared pc-session-ini binding. Restored vm_app_machine for NXVM,
   My5160 and My5170. Checked six declarations and targeted linking.
6. Audio failure run-d43a38ee-e646-4f09-8b0f-84d5c9f32963 exposed
   seven renamed Lib substitutions. Restored and registered each exact
   binding. MyPC110 audio passed on both widths. All 38 inventories
   retained the same 1619 names as S13.
7. Paths run-0734b8ec-7721-490a-8fe0-20048324ae13 took 148.227 s,
   production run-b0ac6784-b2b0-41b2-a4d4-2309181f8ea0 took 134.602 s
   and fixtures run-ad26c06a-3f96-4811-814f-16af72c938b2 took 134.719 s.
8. Retired 664 production and 518 test inventory entries. Qualified
   generated firmware, App configuration, test and diagnostic symbols.

S14 App scope delivered. Owner requested separate T613 delivery parts
for the Td S212 compiler policy before S15. Integration remains S18.

## S14 compiler policy delivery

After e2e3ca02e8, applied Td S212 through 31d2dd292b and verified the
nine-file transfer against SHA-256
97B6C259FBB760E570AA7C0DCC7EA2EB52AAFE0CAD356C6ED2393F908DAC3B3A.
P20 removes ordinary feedback and duplicate Core builds. P21 adjusts
the NXVM dependency. P22 through P25 publish the four owner groups.

Both release caches originally selected training data. After regeneration
both caches omitted the selector. Both Ninja graphs and compilation
databases retained LTO and contained no PGO options. Profile injection
and training in either production tree failed as expected. Publication
positive and negative tests passed. Standalone training remains separate.
No user counters were removed.

Windows Small run-2b1f63f8-e536-46c8-97b1-d47bb479caec passed in
641.966 s including build 478.578 and tests 147.320. Verified 18 candidate
and installed SHA-256 pairs against the receipt. No Linux products.
S14 complete. S15 covers MyNES.

## S15 MyNES audit

From d1d384fb23. Windows Small passed after two corrections.

1. Kept deterministic Core dispatch, frame conversion, audio ownership
   and Machine callbacks. No new copies or measured speed claim.
2. Static branch estimate unchanged across 239 production functions
   (1999 total, 410 peak in machine step) and 246 test functions
   (1226 total, 112 peak in expected flags). Preserve opcode cases.
3. Mirrored 51 test files under Core, Machine and Product. Updated
   integration and diagnostic fixture references and CMake directories.
4. Production remained 6438 C/header lines. Separating two fixture
   counters added one test line. Kept path and battery failure checks.
5. Restored exact composition substitutions and text comparison macro
   after build failure run-85ff9bec-c5ce-4307-858c-bf8bed0af987.
   Registered the three name bindings without production aliases.
6. Both widths failed config parse in run-e91a3eee-145c-4fed-ad27-ea2d18499f78.
   Restored the two Lib process and storage bindings. Focused tests
   and all 44 MyNES units passed on both widths.
7. Small run-43e3dc9d-fb81-46b3-8efe-260dcf9772e8 took 105.165 s.
   Same 1619 names in 38 lists. Verified 18 installed digests.
8. Retired 547 production and 283 test inventory entries. Preserved
   the diagnostic ABI. No Linux build or gameplay qualification.

S15 complete. S16 covers MyRaidenII.

## S16 MyRaidenII audit

From e541bf2eb2. Windows Small passed after three corrections.

1. Preserved sound dispatch, board transfers, frame ownership and audio
   queue behavior. No performance gain claimed.
2. Static decision estimate unchanged. Production 286 functions, 1843
   total, peak 126 in sound execution. Tests 206 functions, 3023 total,
   peak 149 in board COP DMA and sort coverage.
3. Mirrored 17 files including the synthetic inventory test. Adjusted
   relative tool imports. Preserved the integration boundary.
4. C and header totals unchanged at 7663 production and 7608 test lines.
   Used machine_context for the opaque instance. No forwarding aliases.
5. Preserved nine prior link bindings and 28 Lib, KVM or Emulator substitutions.
   Link failure run-56f059fe-c0a3-4015-85a5-62b43f14f799 exposed another
   16 Core and Machine doubles. Matched the new production names and
   verified driver, audio and composition links on both widths.
6. Restored wake and callback fields after input FIFO compile failure
   run-427be6e7-8a65-42a3-9159-c867f3da604a. The declaration gate caught
   a destroy counter in run-fc5f5c5e-e03d-4a96-9c6f-5296e1960b80.
   Corrected the test owner without an exception.
7. Small run-b12fb25e-932f-4ff7-808d-1b0a9c5f3893 passed in 101.043 s.
   Same 1619 names in 38 lists. All 18 installed digests verified.
8. Retired 629 production and 278 test inventory entries. Rechecked
   1215 local C and header files, both Windows target graphs and foreign
   name rejection. Only RunOS remains in the pending declaration inventory.

Rechecked S4 through S15 Small receipts and the frozen upstream pairs.
S16 complete. Owner requested a pause before S17. No RunOS source,
test or packet edits in S15 or S16. Shared checks caused all receivers
to be republished. No Linux build. S18 unrestricted Large remains open.

## S17 RunOS review

From a4f56cbe20. Owner resumed the series after the isolated worktree
and master matched. RunOS session idle. No edits to the side checkout.

1. Preserved WHP pacing, IRQ and IDE transfer logic. No additional
   copies or performance claim. Identical SHA-256 for the five Windows
   add-on outputs including the driver, utility, test, INF and image.
2. Static estimates unchanged for 277 production functions (1384 total,
   45 peak in disk_value) and 126 test functions (700 total, 31 peak
   in switch_view). Preserve configuration and real UI error cases.
3. Qualified Board, Firmware, Machine, Product, Storage and guest add-on
   owners. Retained driver entry, freestanding starts and Windows macros.
4. C/header totals unchanged at 5525 and 2662 lines. No compatibility
   layer. Retained the existing direct unit and scenario directories.
5. Kept optical wrapper and firmware substitutions exact. Updated BAR
   payload emission and VHD fault selector with their consumers.
6. Syntax probes found IRQ and two field name collisions. Corrected
   all 54 compilation entries. Link failure run-86be6ea7-b646-4cdb-95ea-82b6ff7e54f2
   exposed the shared optical window check. Bound the Machine caller to
   Storage. Control, service, monitor and POST links passed.
7. Small run-b0a4b8f4-2d94-4ea7-a488-398096181c65 passed in 103.017 s
   (17.649 build, 72.983 tests). Same 1619 names across 38 inventories.
   Verified 18 installed digests. No Linux products.
8. Retired 594 production and 157 test inventory entries. Both target
   graphs and ownership scan passed. Pending inventory empty.

S17 complete. S18 covers cumulative Windows Large. Owner approved a
temporary main checkout hold on the RunOS packet for that gate only,
with exact restoration afterwards. T36 status remains open.

## S18 Windows Large

T613 S1–S18 closed on the combined Windows tree. Earlier pending
Large references below describe the state at admission or handoff.

1. Performance. At 53cad53382 delivery.cmd full completed in 246.768 s
   excluding Git delivery. Build 13.472 s, tests 219.252 s, publication
   0.381 s. Both cached widths retained LTO with no PGO. No guest
   throughput improvement inferred.
2. Complexity. Kept dispatch and protocol cases documented in S15 and
   S17. S18 introduced no control flow changes.
3. Boundaries. Reviewed S1–S3 consolidation and S4–S17 ownership of six
   local packages and eight Apps. All five frozen source and test pairs
   match 980f942fd0 by Git tree.
4. Simplicity. The previous sections record removed duplicates and
   retained ABI bindings. No extra wrappers or product changes at S18.
5. Dependencies. Both target graphs passed. Foreign ownership probes
   covered production and tests. No pending names across 1216 C/H files.
6. Symmetry. Verified Small evidence for each S4–S17. Reconciled 1415
   units, 38 checks and 166 integrations against JUnit. Established
   equivalences covered 88 non-integration registrations. All 1531
   executions matched expected names with zero failures, errors or skips.
   All 21 RunOS and 145 other integrations ran independently.
7. Delivery. CMake 4.4.1. Full run-ec7a74bb-2dab-4e3b-bd1b-725e4e66f63f
   passed first attempt. Publication run-ea9bc8f4-c537-4cd1-a134-db66ffabac66
   matched all 18 candidate and installed SHA-256 values. P1 b2bfa36554,
   P2 21cc945981, P3 49d7aa8065 and P4 73473018fd pushed in owner order.
   Verified origin master at P4 with a clean checkout after restoration.
8. Consistency. Restored the approved temporary RunOS heading change
   byte for byte (blob 52b58a13a6fd96c837b3ad332a0f0e3aa9daf196).
   T36 remains independent. No Linux builds or guest installation.
   No outstanding Windows acceptance failures.

## Archived task briefs before S18 closure

### M5 T613 S4–S18 ownership and symmetry

| Field | Required record |
| --- | --- |
| Identifier Mode | Numeric continuation after S3 P8 980f942fd0. S4–S17 delivered. S18 active. |
| Admission And Approval | Owner approved the series with Windows Small per round and unrestricted Large at S18. Carry S1–S3 Large forward. |
| Objective | Enforce local owner names and test symmetry, remove proven duplication and review the eight gates per surface. |
| Non-goals | No changes to the five upstream source/test pairs, Linux builds, guest installation or interference with RunOS. |
| Reference Baseline | NXVM 980f942fd0 and read-only SoftPC 6bfbb8dd App review. |
| Candidate Proposal | [T613 extension](../proposals/m5-class-b.md#local-ownership). |
| Files And ABI Surface | S4 rules and repository checks. Later local C/D, App, CMake, fixtures, manifest and verifier changes by owner. Preserve external bindings and product behavior. |
| Applicable Rules | Product guides, architecture, coding, execution, documentation and source policies. Review each owner before changes. |
| Verification | Windows delivery.cmd small each round, frozen tree comparison, focused positive and negative probes, documentation, diff and actual remote. S18 delivery.cmd full after RunOS coordination. |
| Expected Markers | No unclassified owner drift, no lost selectors or variants, all selected receipts and hashes verified. |
| Asset Needs | Local approved Windows fixtures and release destinations. Full requires available hardware, desktop and media. |
| Reporting Requirements | Record eight findings, changes, exceptions, elapsed time, coverage, failures, pending checks and remote. |
| Stop Conditions | Conflicting writers, frozen drift, unverified bindings, failed qualification or unavailable full window block affected delivery. |
| Exit Criteria | Each round reviewed and pushed. Close series only after unrestricted Windows coverage and clean remote reconciliation. |
| Original Owner Request | 准入 T613 S4–S18，冻结公共十目录，每轮小五件套，最终大五件套，不影响 RunOS，不构建 Linux。 |
| Similar-Issue Sweep | All six local packages and eight Apps, private declarations, test doubles, helpers, generated targets, selectors and slot reuse. |

[S4 Small](../history/M5-T613-class-b.md#s4-local-declaration-ownership) passed through P6. [S5 audit](../history/M5-T613-class-b.md#s5-app-targets-and-final-audit) closed at P23. [S6 Product](../history/M5-T613-class-b.md#s6-product-audit) passed Small. [S7 Machine](../history/M5-T613-class-b.md#s7-machine-audit) passed Small. [S8 Adapter](../history/M5-T613-class-b.md#s8-adapter-audit) passed Small. [S9 boards](../history/M5-T613-class-b.md#s9-board-and-firmware-audit) passed Small. [S10 chips](../history/M5-T613-class-b.md#s10-chip-audit) passed Small. [S11 Base](../history/M5-T613-class-b.md#s11-base-audit) passed Small. [S12 Software CPU](../history/M5-T613-class-b.md#s12-software-cpu-audit) passed Small. [S13 WHP](../history/M5-T613-class-b.md#s13-whp-audit) passed Small. [S14 PC Apps](../history/M5-T613-class-b.md#s14-traditional-pc-app-audit) passed Small. [Compiler policy](../history/M5-T613-class-b.md#s14-compiler-policy-delivery) passed Small. [S15 MyNES](../history/M5-T613-class-b.md#s15-mynes-audit) passed Small. [S16 MyRaidenII](../history/M5-T613-class-b.md#s16-myraidenii-audit) passed Small. [S17 RunOS](../history/M5-T613-class-b.md#s17-runos-review) passed Small. S18 covers all Windows integrations with the approved temporary packet hold.

### M5 T613 S3 SoftPC ten-tree refresh

| Field | Required record |
| --- | --- |
| Identifier Mode | Numeric continuation after S2 P8 533dd65f0c. |
| Admission And Approval | Owner requests main-tree import and complete consumer cutover. Suspend S2 Large pending joint acceptance. |
| Objective | Import five SoftPC source and test pairs unchanged. Retire the separate utility pair. |
| Non-goals | No upstream edits, guest trials, Linux artifacts or release replacement. |
| Reference Baseline | SoftPC b482d1c2 supersedes 52dc86bd. NXVM 533dd65f0c. |
| Candidate Proposal | [T613](../proposals/m5-class-b.md) extended to follow upstream consolidation. |
| Files And ABI Surface | Shared trees, D manifests and gates, PC, NES and Raiden bindings, build and test selection, pins and docs. |
| Applicable Rules | Product guides, source policy, architecture, coding, execution and documentation rules. |
| Verification | Ten Git trees, header and DAG probes, Windows x86 and x64 unit plans, documentation and remote review. |
| Expected Markers | Lib INI and Emulator Snapshot targets, no stale utility links or copied code. |
| Asset Needs | Local Windows test fixtures only. |
| Reporting Requirements | Record baseline, changes, negative results, checks and exclusions. |
| Stop Conditions | Conflicting edits, tree drift or failed checks block acceptance. |
| Exit Criteria | Verified receivers and coordinated Large acceptance. |
| Original Owner Request | Import latest ten shared directories on master and switch all consumers. |
| Similar-Issue Sweep | Source, tests, build targets, dependencies, ownership, checkers, manifests and pins. |

[S3 import verified](../history/M5-T613-class-b.md#s3-ten-tree-import) through P7 2931d0e650. Large acceptance pending.

### M5 T613 S2 Class D split

| Field | Required record |
| --- | --- |
| Identifier Mode | Numeric T613 S2 after S1 branch work through P7. |
| Admission And Approval | Owner directs S2 in the existing branch at 28cb82cafb. Suspend S1 pending integrated acceptance. |
| Objective | Split x86-nxvm into nxvm-hardware, nxvm-machine and nxvm-product. |
| Non-goals | No A/B/C changes, master edits, sibling writes, live guest trials or Linux builds. |
| Reference Baseline | nxvm-b-components at 28cb82cafb. |
| Candidate Proposal | [T613](../proposals/m5-class-b.md) extended by the owner to four classes. |
| Files And ABI Surface | Shared packages and gates, NXVM five Apps, cmake and docs, runos mechanical includes and links in this branch only. Include MyNES and MyRaidenII build references. Match every top-level target to its directory. Preserve product behavior. |
| Applicable Rules | [Guide](../README.md), execution, coding, architecture, UI, documentation and RunOS guide. Pin all eighteen frozen trees. |
| Verification | Windows dual width component tests and affected units, standalone graphs, header, negative and documentation gates. Large delivery requires coordinated integration. |
| Expected Markers | Three manifests per side, no legacy package, no reverse edges, RunOS hardware only. |
| Asset Needs | Local firmware and private unit fixture only. |
| Reporting Requirements | Record ownership, failures, receipts, exclusions and verified branch head. |
| Stop Conditions | Freeze drift, conflicting writers, unsafe media or failed checks block integration. |
| Exit Criteria | Verified split, independent gates and coordinated Large acceptance. |
| Original Owner Request | Implement the four-class twelve-component plan on this branch without interfering with RunOS. |
| Similar-Issue Sweep | Source, tests, fixtures, configuration, tools, target naming, impact selection, pins and documentation. |

[S2 branch verification](../history/M5-T613-class-b.md#s2-branch-verification) passed through P6 9147a55683. Await coordinated Large acceptance.
