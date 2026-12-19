# M5 T603 owner-local registration

## S1 inventory

Owner request after Td S204 at a106b59ee. The
[proposal](../proposals/m5-owner-local-registration.md) governs scope.
Separate registration before discovery. Object deduplication and App
budgets retain separate queue entries.

Historical Windows receipt run-3c536556-66f3-4d47-82cc-bf4f78fe98b4
contains 21 CTest lists with 5288 entries. The 251 owners.json batches
assign 2605 direct cases and 134 coverage references. Their union by
tree and name has 2739 distinct keys, matching every selection.json
entry. The other 2549 list entries were outside selection. These are
historical assignments, not current executions or savings.

| Registration receiver | x86 direct | x64 direct | Covered by receiver |
| --- | ---: | ---: | ---: |
| emulator | 38 | 42 | 12 |
| lib | 140 | 150 | 30 |
| my5160 | 2 | 6 | 0 |
| my5170 | 6 | 12 | 0 |
| mydeskpro386 | 28 | 35 | 0 |
| mynes | 62 | 62 | 0 |
| myob300 | 1 | 3 | 1 |
| mypc110 | 18 | 23 | 0 |
| myraidenii | 15 | 15 | 0 |
| nxvm | 61 | 67 | 0 |
| repository | 7 | 19 | 11 |
| runos | 0 | 28 | 0 |
| x86-core-base | 18 | 20 | 6 |
| x86-core-soft | 366 | 378 | 33 |
| x86-core-whp | 0 | 21 | 0 |
| x86-debug | 16 | 20 | 12 |
| x86-ibmpc | 12 | 16 | 12 |
| x86-nxvm | 444 | 454 | 17 |

## Convergence ledger

Every row starts open. Expand by graph, ABI, variant, test name and
purpose from the old registration. Retain the source, command, working
directory, environment, labels, deadlines, skip rules, dependencies,
fixtures, serial and resource requirements. Check new registrations
since this receipt against current CMake before migrating. Include
unselected entries and report their actual owner or exclusion reason.
Historical selected DEPENDS edges stayed within x86-nxvm. Recheck
generated dependencies and host resource conflicts independently.

- S1 reconcile current sources and historical coverage. The default
  graphs span 17 x64 and 16 x86 owners. x64-at, model, xt and runos
  selected 6/663, 7/664, 4/661 and 28/606 respectively.
- S2 assign registration at source for packages, Apps and repository.
  Preserve standalone and composition obligations, including WHP,
  Soft and link parity. Escalate frozen blockers with the exact edge.
- S3 compose owner discovery, selection, coverage and recovery without
  aggregate parity or unrelated inner enumeration.
- S4 reconcile each key to direct evidence, proven equivalent coverage
  or justified exclusion. Block on unresolved differences, missing
  proof or unassigned cases. Record costs and recovery using normal
  Windows gates, 19 releases and RunOS preview. No control runs.

## Source review

P1 3f7ce69b2 reconciled the historical keys. P2 checked CMake source
boundaries against receipt backtraces. Native test subdirectories
already separate the eight packages, portable and console Apps and
RunOS. Keep those registrations. MyNES spans four populated leaves.
Move the MyOB300 data check out of the repository list. Root PC units
derive ownership from project_test_app_label, PC integrations from
the configured machine, media from the consuming product, timing from
Board and link probes from the provider. Preserve explicit RunOS link
ownership. Keep the fifteen standalone ABI contexts separate.

S1 accepts the source inventory only. All migration rows remain open.
The root registration and separation gates read generated root lines.
Qualification checks embedded versus standalone parity after global
discovery. Replace both assumptions together. Retain independent
target, command, route and automation checks. Follow the owner's
single acceptance direction by consolidating S2 through S4 into one
implementation S2 with normal Windows delivery after code completion.
No frozen or executable edits. Documentation, links, diff and receipt
ownership reviewed without new workloads.

## S2 acceptance and T closure

Owner approved a single implementation and combined acceptance. P1
b299db874 admitted it after S1. Reviewed the cumulative diff from
a106b59ee through P6 f851877f4. P2 1e3921000 Shared, P3 a9e9e14d7
NXVM, P4 0fe4b127e MyNES, P5 c64a736bb MyRaidenII and P6 RunOS each
used explicit review, commit, push and remote verification.

### Final Windows evidence

| Phase | Receipt | Seconds |
| --- | --- | ---: |
| Build including input and link checks | run-95834bb8-8389-473f-aa9d-0c9a4948f6b5 | 51.871 |
| Publish | run-7b0ae30c-e483-4d2e-ba0b-3b356fc6ada7 | 7.225 |
| Test full | run-fb114f28-2c47-4664-b730-8040e8c04feb | 356.001 |

All 24 configuration hits. Build child 41.101 s. Verified all 19
release hashes and the preview after delivery. Both widths passed
specialized checks (13.155 and 13.321 s), including 538 x64 strict rows.
251 successful JUnit batches, no skipped or failed cases. The final
415.097 s stage sum uses eight actual delivery slots despite an intended
four. No four-slot inference. Batch seconds total 2108.505. No control
build, independent warmup or repeat guest suite.

### Disposition of the S1 inventory

Accepted all 18 receivers. Compare selection.json by build ID before
the owner suffix and case name. Match group, command and full CTest
property array against S1 receipt 3c536556. All 2739 match exactly.
The 26 additional direct obligations are ALU, Address, Control, Data,
String and Decode on both widths plus WHP store on x64 in embedded
and standalone contexts. No aliases added for the same context.
owners.json supplies direct and covers relationships for every key.

52 native lists held 2801 entries versus 5288 historically. Of those,
2765 selected, 2631 executed, 134 proven equivalent, zero historical
test passes reused. Full delivery assigns PC units to default-build
owner directories. XT, AT and Model 40 expose 6, 12 and 35 own cases,
of which 2, 6 and 28 units are therefore excluded on the profile side.
RunOS exposes just 28. Other historical unselected registrations are
unrelated receivers no longer discovered in these builds. Selection
also preserves fifteen independent package contexts.

| Receiver | x86 direct | x64 direct | Equivalent | Batch seconds |
| --- | ---: | ---: | ---: | ---: |
| emulator | 38 | 42 | 12 | 12.538 |
| lib | 140 | 150 | 30 | 98.465 |
| my5160 | 2 | 6 | 0 | 57.369 |
| my5170 | 6 | 12 | 0 | 57.096 |
| mydeskpro386 | 28 | 35 | 0 | 175.878 |
| mynes | 62 | 62 | 0 | 65.896 |
| myob300 | 1 | 3 | 1 | 119.114 |
| mypc110 | 18 | 23 | 0 | 354.142 |
| myraidenii | 15 | 15 | 0 | 23.445 |
| nxvm | 61 | 67 | 0 | 165.903 |
| repository | 7 | 19 | 11 | 145.573 |
| runos | 0 | 28 | 0 | 85.847 |
| x86-core-base | 30 | 32 | 6 | 9.869 |
| x86-core-soft | 366 | 378 | 33 | 433.890 |
| x86-core-whp | 0 | 23 | 0 | 17.749 |
| x86-debug | 16 | 20 | 12 | 10.841 |
| x86-ibmpc | 12 | 16 | 12 | 7.235 |
| x86-nxvm | 444 | 454 | 17 | 267.655 |

### Recovery and limitations

- d3dc714f failed in 62.372 s with outdated T20 S6 PGO after shared
  decode changes. Trained both default Release graphs with the repository
  tool. Retain active core-pgo-t603 counters until next training.
- c85e6e10 failed in 958.038 s on a remaining Model 40 property call.
  Preserved Ninja output and routed the original 210 s property to its
  owner. Both widths and the real setup and boot passed. Corrected
  recursive MyRaidenII counting and the WHP peer link fixture.
- f2515e99 built in 365.442 s and 53399b6a published in 11.277 s.
  172957a3 stopped at 121.285 s before scheduling because the old PC
  gate classified the OB300 data check as missing a test class. Added
  explicit checks-only repository validation. The fixed input change
  required rebinding the build and publication. Registration caches
  reused all 52 lists. The final test phase alone ran the guest suite.
  These earlier costs are additional to the final stage sum.
- Repository application and owners checks cover private selection,
  both backend directions, failed-case continuation and invalidation
  by changed commands, host input or damaged evidence. This is fixture
  proof. No additional live failure or private benchmark was induced.

### Seven-gate review

1. Pass. Validate owner, directory count and route where consumed.
   Removed embedded versus standalone list parity. Retained independent
   target and label checks and the negative registration fixtures.
2. Pass. Root CMake owns composition, product CMake supplies PC and
   console bindings, delivery reads native directories. No reverse
   dependency or public ABI change. All eight trees match ac7526e3.
3. Pass. Reuse native tests, commands and slot leases. Direct CMake
   routes share generated owner directories. Distinct compilation
   producers and standalone costs pass to the [deduplication proposal](../proposals/m5-build-test-deduplication.md).
4. Pass with increased maintenance cost. Same lexical count on both
   Windows sources below. One plus branches, loops, catch, conditional
   and short-circuit tokens excluding comment lines. Nested callbacks
   count with outer functions. File scope separate. Dash means added.
   Decisions 448 to 512. Peak function discover 46 to 48. Growth handles
   owner resolution, nested registrations, preserved route deadlines,
   private backend contracts and independent missing-owner detection.
5. Pass. Trace registrations.txt to generated roots, owner lists,
   selection, batch and JUnit. Repository automation and its recovery
   key consume the same selected command set. Legacy CMake direct
   targets reviewed statically, not separately timed.
6. Pass for scope. Fewer irrelevant registrations, no speed claim for
   all tests. Initial x64 Soft list alone took 64.151 s. First discovery
   and guest costs remain with [App performance](../proposals/m5-app-acceptance-performance.md).
7. Pass. Existing test/tools/application.js covers shared selection.
   Closure relies on the single executed suite and original failure
   records. No changes to guest timing, assertions or timeouts.

Removed 565 files (511625081 logical bytes) from 122 reviewed targets
including test drives, slots and completed publication scratch. No
selected path remained. Keep receipts, journals, caches and active
counters. Coordinator removes build/t603 after the governance push.
No successor admitted.

| File | Function | Before | After |
| --- | --- | ---: | ---: |
| CMakeLists.txt | file | 69 | 69 |
| cmake/CommonTests.cmake | file | 8 | 8 |
| cmake/OwnerMedia.cmake | file | 13 | 13 |
| cmake/OwnerMedia.cmake | owner_media | 2 | 2 |
| cmake/OwnerRegistration.cmake | file | - | 1 |
| cmake/OwnerRegistration.cmake | owner_test | - | 3 |
| cmake/OwnerRegistration.cmake | owner_properties | - | 4 |
| cmake/OwnerRegistration.cmake | register_owners | - | 2 |
| cmake/OwnerRegistration.cmake | registration_count | - | 2 |
| cmake/OwnerRegistration.cmake | index_registrations | - | 11 |
| cmake/mynes/MyNesProduct.cmake | file | 5 | 5 |
| cmake/nxvm/NxvmProduct.cmake | file | 156 | 156 |
| cmake/nxvm/NxvmProduct.cmake | project_add_test | 4 | 5 |
| cmake/nxvm/NxvmProduct.cmake | project_add_ini_boot_case | 4 | 4 |
| cmake/nxvm/NxvmProduct.cmake | project_add_ini_integration_test | 2 | 2 |
| cmake/nxvm/NxvmProduct.cmake | project_add_console_integration_test | 3 | 3 |
| cmake/nxvm/NxvmRepositoryTests.cmake | file | 2 | 2 |
| cmake/nxvm/NxvmTimingTests.cmake | file | 8 | 8 |
| cmake/nxvm/ReadOwnerTests.cmake | read_owner_tests | - | 3 |
| cmake/nxvm/run_test_aggregate.cmake | file | 12 | 18 |
| cmake/nxvm/verify_unit_test_registration.cmake | file | 27 | 27 |
| cmake/nxvm/verify_unit_test_separation.cmake | file | 17 | 22 |
| cmake/registration/CMakeLists.txt | file | - | 3 |
| test/app-mydeskpro386/integration/register.cmake | file | 1 | 1 |
| test/register.cmake | shared_register_machine_link_check | 4 | 6 |
| test/tools/CMakeLists.txt | file | 11 | 11 |
| test/tools/application.js | file | 6 | 8 |
| tools/shared/entry.js | graphFiles | 7 | 8 |
| tools/shared/owners.js | file | 1 | 1 |
| tools/shared/owners.js | owner | 10 | 10 |
| tools/shared/qualification.js | file | 3 | 3 |
| tools/shared/qualification.js | discoverTree | 5 | 7 |
| tools/shared/qualification.js | discover | 46 | 48 |
| tools/shared/qualification.js | batch | 4 | 4 |
| tools/shared/qualification.js | prove | 14 | 14 |
| tools/shared/qualification.js | receivers | - | 12 |
| tools/shared/qualification.js | ownerTrees | - | 12 |
| tools/shared/recovery.js | session | 32 | 32 |
