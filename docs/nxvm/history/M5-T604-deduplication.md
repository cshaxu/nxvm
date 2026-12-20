# M5 T604 build and test deduplication

## Ledger

Owner approval after 269f875db. One integrated S1 under the
[proposal](../proposals/m5-build-test-deduplication.md).
Use the T603 receipt run-fb114f28-2c47-4664-b730-8040e8c04feb
and its build graphs. No control or archival run.

- Compile rows are source, ABI, target, flags, definitions, includes,
  generated inputs, dependency and instrumentation context. Trace all
  eight packages and nine Apps including PC profiles and standalone.
- Execution rows are all 2765 obligations by owner, context, command,
  input, properties, purpose and lifecycle, plus new regression checks.
- For each class record one producer with proof, a distinct obligation
  with reason or unresolved evidence. Preserve uncertain work. Check
  private and shared edits, missing output, changed input, recovery,
  coverage and publication before acceptance. No missing receiver may
  be discharged as a performance saving.

## S1 acceptance and T closure

One S with one Windows Large test run, using the T603 ledger as history.
Admitted at b0c8227fa, after 269f875db. No separate control, warmup, Linux
build, operational guest change or new product scope.

### Compilation ledger

Scan C_COMPILER edges in the 24 Release Ninja manifests by graph, input
path, ABI, ordered includes, definitions and flags. Keep the original
compiler, generated header context and directory. Reviewed families use
one OBJECT target, with transitive compile requirements from a named
original consumer. Consumers explicitly request the objects. The RunOS
fault harness retains its cleanup source and two linker wraps. Model 40
DMA keeps its own requirements. MyPC110 alone still owns its local
console source without the PC family producer.

Default x64, test/x86-nxvm unless noted. Each row now has one producer.

| Fixture | Old edges | Producer |
| --- | ---: | --- |
| board-base/composition/composition_fixture.c | 12 | pc-fixture-composition |
| board-base/support/composition_fixture.c | 18 | pc-fixture-support |
| board-base/support/kbc_state_fixture.c | 6 | pc-fixture-kbc |
| board-at/support/state_fixture.c | 6 | pc-fixture-at-state |
| board-base/board_binding_fixture.c | 3 | pc-fixture-binding |
| board-base/support/cmos_fixture.c | 4 | pc-fixture-cmos |
| board-base/support/controller_fixture.c | 9 | pc-fixture-controller |
| support/video_topology_fixture.c | 4 | pc-fixture-video |
| board-base/support/video_topology_fixture.c | 2 | pc-fixture-board-video |
| test/setup/console_process.c | 2 | pc-fixture-console |
| board-base/composition/composition_fixture.c | 2 | pc-fixture-d4 |
| board-base/support/controller_fixture.c | 3 | pc-fixture-hdd |
| setup/session_ini.c | 2 | pc-fixture-service |
| board-at/controller_fixture.c | 2 | board-fixture-at-kbc |
| board-xt/controller_fixture.c | 2 | board-fixture-xt-kbc |
| board-base/board_binding_fixture.c | 4 | board-fixture-binding |
| board-base/dma_competition_fixture.c | 2 | board-fixture-dma |

Across all graphs the C edge count changed from 10751 to 10222.
The 2575 distinct projected ABI/source/flag sets did not shrink.
Within-graph redundant edges fell from 529 to zero. This includes
declarations not requested in a particular hot build. It is neither
529 measured compiler cache misses nor a wall-time saving. The AT
and Model 40 profile use a specific INI observer producer. Model 40
shares console support with the matching PC console contract. Both
standalone Board graphs also share the four Board fixtures. RunOS
shares integration/product/probe.c and machine/probe.c between two
links, retaining the independent create, once and always cases.

Ninja query and deps on pc-fixture-support show one object with 75
valid dependencies including composition_fixture_interface.h, feeding
18 EXEs. A private nxvm_pcat_topology_smoke.c object feeds only
vm-pcat-topology-smoke.exe. The new object paths exercised missing
outputs in the actual build. Examined incremental edges without touching
source timestamps, removing working objects or making another test run.

Cross-tree disposition. Standalone source and test packages must build
without the aggregate graph. Keep a real compile and link in each
independent context. PC profiles and RunOS also own separately configurable
Ninja trees. Reading the x64 candidate commands for NXVM then XT,
Model 40, AT and RunOS gave 166, 143, 146, 142 and 146 compile commands
in their dependency closures. After omitting output/dependency paths
0, 135, 137, 137 and 122 looked alike to earlier commands. This is
not a proof of identical working directory, profile/PGO state, generated
inputs or producer freshness on independent rebuild. No sibling graph
imports, hardlinks or rewritten Ninja files. Retain their depfiles and
ccache. Cross-graph cold compile requests remain. Separate ABI,
instrumentation, selected backend, LTO and coverage contracts stay
independent. No claim of one physical compile across arbitrary trees.

### Execution ledger

Exact T603 comparison by graph and name. All 2765 registrations matched
in both directions including group, command and CTest properties.
owners.json maps each covered key to the actual execution by name.
267 native pairs checked with full file equality after independent
links (Lib 96, Emulator 30, Debug 12, IBM PC 4, Base 14, WHP 1,
Board 110). The other 176 are script proofs including 42 additional
absolute manifest checks. Zero historical test passes substituted.
Preserve distinct storage, lifecycle, integration, fault and ABI cases.
No Soft native pair passed the byte gate. Name or path similarity
cannot authorize reuse. No guest lifecycle was collapsed.

| Owner | T603 direct | x86 direct | x64 direct | Covered | T603 batch s | T604 batch s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| emulator | 80 | 19 | 25 | 48 | 12.538 | 14.622 |
| lib | 290 | 88 | 100 | 132 | 98.465 | 106.295 |
| my5160 | 8 | 2 | 6 | 0 | 57.369 | 58.183 |
| my5170 | 18 | 6 | 12 | 0 | 57.096 | 59.307 |
| mydeskpro386 | 63 | 28 | 35 | 0 | 175.878 | 184.988 |
| mynes | 124 | 62 | 62 | 0 | 65.896 | 99.608 |
| myob300 | 4 | 1 | 3 | 1 | 119.114 | 121.961 |
| mypc110 | 41 | 18 | 23 | 0 | 354.142 | 361.143 |
| myraidenii | 30 | 15 | 15 | 0 | 23.445 | 30.094 |
| nxvm | 128 | 61 | 67 | 0 | 165.903 | 202.366 |
| repository | 26 | 7 | 19 | 11 | 145.573 | 143.955 |
| runos | 28 | 0 | 28 | 0 | 85.847 | 90.496 |
| x86-core-base | 62 | 19 | 23 | 26 | 9.869 | 8.652 |
| x86-core-soft | 744 | 362 | 376 | 39 | 433.890 | 565.298 |
| x86-core-whp | 23 | 0 | 22 | 1 | 17.749 | 22.391 |
| x86-debug | 36 | 6 | 12 | 30 | 10.841 | 10.499 |
| x86-ibmpc | 28 | 6 | 12 | 22 | 7.235 | 8.463 |
| x86-nxvm | 898 | 385 | 397 | 133 | 267.655 | 366.724 |

### Acceptance

First build 06e2819f (344.209 s, 27 compile actions, 1136 executable
links) introduced deterministic test links. Its conditional source
substitution left private producers. Corrected at registration. Second
build 0fbb5a43 (137.260 s, 49 and 137) exposed further Model 40 and
RunOS duplicates. Neither went to publication or test. Kept both logs.

| Final phase | Receipt | Seconds |
| --- | --- | ---: |
| Build | run-f3ea89a1-1ce1-46b0-87e3-17a497ccb3bb | 128.252 |
| Publish | run-4b6eb36a-99c2-4434-a1b9-09e07e928804 | 7.344 |
| Full test | run-95b0620d-ccf8-4f54-9206-6465cfbec7a9 | 407.099 |

Final build 15 configuration hits, nine generations, 22 C object actions
and 29 executable links. Ninja actions include possible ccache hits.
Compiler misses not measured. 460 x64 and 435 x86 strict rows. All 20
published hashes match, including 19 releases and the RunOS preview.
Eight slots, 247 batches, 2111 units, 24 checks and 187 integrations
passed. 2322 direct versus 2631 previously, 443 equivalent versus 134.
No failed batch or retry. Total final stages 542.695 s versus 415.097 s,
including changed configuration inputs. Batch seconds rose from 2108.505
to 2455.045, especially Soft and Board. MyPC110 desktop took 157.89 s.
No elapsed speedup established. No controlled attribution to host load.

### Review and handoff

Diff 269f875db to c7189666b. P2 Shared f3e5f619f, P3 NXVM c967c78be,
P4 MyNES b688057e4, P5 MyRaidenII d2d9d3c3e, P6 RunOS c7189666b.
Each reviewed, committed, pushed and verified on master. P7 closes
records only. Frozen eight trees match ac7526e3. Removed 526 disposable
files (453650745 bytes) with no reviewed target left. Keep receipts and
Ninja, ccache and tool caches. Coordinator removes t604 scratch after P7.

Seven gates. No guest guards or fallback. CMake owns fixture wiring,
the planner owns test identity. No second runner or binary rewriting.
The new predicate separates ABI, command, property and private work
requirements. Native test images omit linker time only on registered
GNU test routes. Standalone Core and Board use section collection.
The owner regression changes argument, environment and content and
retains recovery tests for changed inputs, partial failures and damaged
logs. Unit and integration registrations stay with their original owners.
Performance and further cost limits above. Lexical decision proxy for
changed scopes below, one plus branches and boolean operators. File
rows exclude named functions. Aggregate decisions 251 to 280, peak
file scope unchanged at 156. New peak function 15 in nativeKey, a
maintenance cost of requiring positive proof.

| File | Scope | Before | After |
| --- | --- | ---: | ---: |
| cmake/BuildEnvironment.cmake | file | 10 | 10 |
| cmake/BuildEnvironment.cmake | repository_unit_images | - | 12 |
| cmake/nxvm/NxvmProduct.cmake | file | 156 | 156 |
| cmake/nxvm/NxvmProduct.cmake | nxvm_add_service_integration | 2 | 2 |
| test/app-mypc110/CMakeLists.txt | file | 45 | 46 |
| test/app-runos/CMakeLists.txt | file | 23 | 23 |
| test/register.cmake | file | 1 | 1 |
| test/register.cmake | test_fixture_object | - | 3 |
| test/tools/owners.js | file | 1 | 1 |
| test/tools/owners.js | check | 4 | 4 |
| test/tools/owners.js | checkNative | - | 1 |
| test/x86-nxvm/board_tests.cmake | file | 13 | 13 |
| tools/shared/owners.js | file | 1 | 1 |
| tools/shared/owners.js | partition | 6 | 7 |
| tools/shared/owners.js | nativeKey | - | 15 |

## S2 to S4 corrective delivery

After c78650a24 the owner rejected the scope of closure. S2 P1 a36c49587
admitted the correction. S2 P2 0b23d3136 owns shared producers and Board
composition. S3 owns CPU fixtures and discovery. S4 owns workload
reporting, combined qualification, publication and reconciliation.
One consolidated code boundary, no benchmark, warmup or historical build.

### Build evidence

Receipt run-9b695520-08e4-4f02-9985-07faac751281, 554.671 s including
544.436 s child, followed by run-8471e227-f24f-4b50-81b5-765f9e9e540e,
6.724 s. Changed target wiring required the two-link release clock proof
for 13 entries across both widths. MyNES and MyRaidenII kept prior proofs.
Actual actions: 114 C compilations on 30 input paths including potential
ccache hits and 714 executable links, including test programs. The
previous 128.252 s build had 15 configuration hits and 29 executable
links. There is no hot-build speedup claim.

Joint full qualification builds 41 library targets in the first graph
per ABI. File generation exports the actual object lists. Subsequent
profiles use external objects and compare target contracts before archiving.
No generated rules or frozen sources patched. No sharing of source-local
PGO counters, trained memory and instruction paths, or standalone package
obligations. Private product configuration clears the pool. Use the
repository entry point, which builds the producer before consumers under
the ABI lock. A direct Ninja invocation in a consumer alone cannot
refresh an external producer.

Both widths of XT, AT, Model 40 and the x64 preview compiled only their
entry twice. Their independent archives and LTRANS work remain. Observed
x64 default Board symbol audit: 17 of 193 linked binaries lacked the
PIC initialization symbol. This does not prove that all Board dependencies
can be dropped. Separated PIC and IO APIC from support and narrowed
two DMA probes. Eleven x64 default support-only links now avoid PIC
changes. Full composition continues to follow the Board archive.

### Source and test ledger

Each row shows distinct compiled C paths, actual compiler actions,
unique test names, selected registrations, direct starts per attempt,
batch count per attempt and cumulative batch seconds. S1, first attempt
and resume denote separate receipts. Hot unchanged packages show zero
compilations. Component inventories overlap by ABI and standalone contract.
The actual case list and alias mapping are selection.json and owners.json.
The exact commands and C sources are in the tagged build log and compilation
databases, joined by tools/shared/workload.js. All 52 discovery inventories
were cached in both attempts. Zero new CTest show-only invocations.
CTest still loads registrations for batch execution.

| Owner | C paths | Compiles | Names | Selected | Starts | Batches | S1 s | First s | Resume s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| emulator | 0 | 0 | 23 | 92 | 44 | 5 | 14.622 | 8.997 | 9.004 |
| lib | 0 | 0 | 80 | 320 | 188 | 31 | 106.295 | 90.569 | 87.467 |
| my5160 | 1 | 4 | 6 | 8 | 8 | 6 | 58.183 | 58.225 | 57.394 |
| my5170 | 1 | 4 | 12 | 18 | 18 | 8 | 59.307 | 57.105 | 53.437 |
| mydeskpro386 | 1 | 4 | 35 | 63 | 63 | 9 | 184.988 | 194.928 | 156.041 |
| mynes | 1 | 2 | 62 | 124 | 124 | 20 | 99.608 | 70.900 | 72.765 |
| myob300 | 1 | 4 | 3 | 5 | 4 | 4 | 121.961 | 119.824 | 119.171 |
| mypc110 | 1 | 4 | 23 | 41 | 41 | 23 | 361.143 | 529.829 | 344.419 |
| myraidenii | 1 | 2 | 15 | 30 | 30 | 4 | 30.094 | 22.739 | 20.798 |
| nxvm | 1 | 4 | 67 | 128 | 128 | 35 | 202.366 | 188.334 | 124.115 |
| repository | 0 | 0 | 19 | 37 | 26 | 24 | 143.955 | 126.046 | 129.217 |
| runos | 1 | 2 | 28 | 28 | 28 | 23 | 90.496 | 89.269 | 85.005 |
| x86-core-base | 0 | 0 | 17 | 68 | 42 | 4 | 8.652 | 4.466 | 3.817 |
| x86-core-soft | 19 | 76 | 195 | 777 | 738 | 17 | 565.298 | 302.761 | 306.302 |
| x86-core-whp | 0 | 0 | 12 | 23 | 22 | 4 | 22.391 | 16.909 | 16.968 |
| x86-debug | 0 | 0 | 12 | 48 | 18 | 3 | 10.499 | 7.651 | 8.434 |
| x86-ibmpc | 0 | 0 | 10 | 40 | 18 | 5 | 8.463 | 4.759 | 5.008 |
| x86-nxvm | 2 | 8 | 237 | 915 | 782 | 22 | 366.724 | 255.716 | 152.309 |

All 2765 registration keys, groups, properties and commands match S1.
The 443 equivalence mappings are within each plan. No prior run pass
was credited. The first test receipt run-a06c6dea-c012-42ee-b6a4-ace117dd749c
took 500.880 s. MyPC110 desktop reached POST 102 during cycle,
325.764 s, preserved as mypc110-post-102.png with the original log.
The same failure is documented under T601. No claim of firmware repair.

Resume run-0eacdb0a-9405-4508-ab94-e00e31c96467 passed in 329.309 s,
including MyPC110 desktop in 146.981 s. The 247 task input hashes
matched but system digests differed. The first launch included an
incorrectly quoted jobs assignment, reproduced as an extra variable
under the elevated CMD launcher. Both ran eight slots. The recovery
gate correctly refused the different environment. 2322 starts in each
attempt, 4644 total, including 2321 previously passing cases started
again. No rebuild or republish. Cumulative batch seconds 2149.027
and 1751.671. Use the same bare delivery entry and unchanged environment
for both stages. No bypass of environment checks.

### Review and open exceptions

S3 P1 57a03ef30. S4 P1 709971106, P2 fc79fcc0c, P3 f0d60a1cf,
P4 d4da7d70c, P5 8c5c483da. Explicit tree review and verified master
push per owner. All 20 release digests matched. Frozen trees match
ac7526e3. Removed 1003 temporary files, 848957104 bytes. Retained
receipts, workload.json in the final receipt, one POST frame and persistent
build caches. Coordinator removes t604 scratch after this record.

Seven-gate review. No guest engine guards, no new reverse component
dependency or duplicate runner. Restore CPU-owned initial state in the
fixture only, preserve V30 traits, transfers, exceptions and dynamic
state isolation. No vectors or assertions removed. Across 108 V30
cases S1 recorded 221.596 s, first attempt 182.502 s, resume 173.420 s.
Host load is uncontrolled. The changed JS/CMake decision proxy moved
from 252 to 288 decisions, peak file 69 unchanged. New producer helper
10, report functions 9 and 11. Added V30 warm path tests identity and
profile instead of reinitializing a prepared CPU. The discovery route
hashes CTest once per invocation and parses each registration JSON
once in the coordinator.

Functional delivery passed. Keep T604 open for the owner standard.
The 19 V30 cases and two Board sources have 42 additional compiler
calls under the independent package requirement. Retaining both ABI
and real standalone compile proofs cannot mean literally one action per
source. A shared producer for those calls needs agreement on the
independent compilation contract. Timestamp proof is separately
required on mechanism change. Resume must preserve its environment
or report invalidation before relaunching all tests. No App task admitted.

## S5 to S8 canonical delivery

S5 P1 1aefae774 after [Td S205](../../rules/EXECUTION.md#canonical-qualification).
One Windows Ninja producer graph per ABI. Keep the independent package
configuration and inspect the isolated all-target command graph when its
contract changes or on explicit request. All 1125 previous package rows
had a canonical registration at the same ABI, component and case name.
No standalone corpus rebuild or CTest execution.

S6 registers the four immutable PC bindings in function scope. Validate
each selected composition and link only its own firmware. Share neutral
console, INI status, floppy and linear probes. Retain per-binding INI
translation and separate probe links to the selected provider. RunOS
links test-specific object subsets from the production graph. Storage
faults keep a separate object. No guest changes, no modified manifests
in the eight trees and no change to execution timing or ABI.

S7 indexes each receiver once. One command owner for native tests and
explicit equivalent proofs only for reviewed script obligations. Keep
the receiver in the identity of integration routes. A different host,
tool or environment digest now stops continuation before the scheduler
can silently repeat all batches. S8 reconciles every producer and
executed action with the owner inventory. No control run.

### S8 recovery costs

- First build 4a8517af 414.500 s including fresh stamp qualification.
  117 compiler actions on 100 outputs, 15 archive links and 83 executable
  links. Repeated only 17 entries and 20 products for commissioning.
  Publish eb9325ec 7.741 s. Test be5f9b63 33.054 s stopped before
  scheduling at a registration gate that flattened profile identities.
- Build 74b7d497 213.696 s, 17 compiler actions, 43 distinct executable
  links including remaining fixture consolidation and isolated observer
  LTO caches. Publish a9bd06d8 7.114 s. Test d0af2b2c 52.231 s reached
  nine batches, six passed. Three failed on a removed object-pool script
  and a synthetic registration tree without a CMake cache. Check Git
  deletions explicitly and read configuration only for indexed trees.
  Both fixes changed fixed inputs. No recovery credit for earlier passes.
- Build e11b9a79 50.183 s, publish b2b3a231 7.337 s. 17 entries and
  22 distinct executable links. Test ffa1b8df 145.677 s reached 67
  batches including 1045 cases in 65 passing batches. Two Board route
  partitions found missing owner labels on object-only observers.
  Resolve the main object's source and qualify route identities by
  their CTest directory. Preserve the route and label checks. The
  graph change invalidated the prior publication. Keep these costs
  separate from successful execution and retain all failed receipts.
- Build 17167064 78.050 s, publish 1ebd6749 7.429 s, 17 entry actions
  and 22 links. Test e9ea3ae2 215.930 s. MyOB300 and MyPC110 desktop
  probes exited 3221225786 and x86 console broker reported INTERRUPT
  within 323 ms. Source of interruption unknown. Resume c96299c4
  198.021 s reused 127 batches and 1467 direct cases, no rebuild or
  publication. Both desktops and console passed. Memory and ACPI failed
  because the old firmware helper populated only the separate RunOS
  directory. Keep provisioning in assets. Stage the same pair as explicit
  dependencies of RunOS and the memory fixture in the selected tree.
  Both SHA256 values match the provisioner. This changes fixed inputs
  and requires a new delivery. No historical comparison builds.

### S8 Windows acceptance

Build e4171df1, publish 3503382f, test ec8cd436-ec30-41cb-b862-a89e39216d8c.
Final chain 68.117 + 6.629 + 285.188 = 359.934 s. Summing the stages
across the failed and resumed attempts gives 1790.897 s, excluding
editing, diagnosis and Git time. No standalone timing experiment.
The 3 to 4 minute full acceptance challenge remains unmet.

2 producer trees vs 9 product trees and 15 additional package builds.
15 cached isolation checks remain, with no build or test in those trees.
34 inventories vs 52, 33 reused, one fresh RunOS inventory. Exactly
1640 obligations after normalizing the S4 selection by ABI, owner and
case name. Zero lost or added. 1570 direct, 70 equivalent, zero prior
passes credited in the final chain. 209 batches, 1540.327 cumulative
batch seconds. S4 had 2322 direct actions, 443 equivalent and 2765
selected before removing aliases. Final logs record 18 compiler calls,
23 executable links, no static archive links. 17 unique objects and
22 unique EXEs. One additional RunOS entry and link for newly wired
firmware timestamp proof. No other repeated object or link output.
The two non-release links are monitor and Soft provider checks.

Per-file evidence in workload.json under the final test receipt includes
all 1081 source paths, producer flags, actions, links and case origins.
Normalize only the object output argument. Zero identical producer
contracts per tree. 61 x64 and 49 x86 paths have multiple compile
variants. Keep different ABI, model, test entry, observation, fault,
assertion, firmware binding, trained and untrained code or LTO inputs.
This is not a claim that differing commands always emit different bytes.

File counts use source ownership, inventory counts use test ownership.
Generated suite files under .ninja and common setup are separate.
Times sum batch wall intervals and overlap across eight slots.

| Owner | Paths | x64 rules | x86 rules | Compiles | Inventories | Direct | Equivalent | Batch s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| .ninja | 33 | 17 | 16 | 0 | 0 | 0 | 0 | 0.00 |
| emulator | 27 | 27 | 27 | 0 | 2 | 40 | 6 | 9.52 |
| lib | 103 | 106 | 106 | 0 | 2 | 148 | 12 | 66.52 |
| my5160 | 9 | 8 | 8 | 2 | 2 | 8 | 0 | 55.89 |
| my5170 | 14 | 13 | 12 | 2 | 2 | 18 | 0 | 48.87 |
| mydeskpro386 | 44 | 46 | 42 | 2 | 2 | 63 | 0 | 143.31 |
| mynes | 77 | 77 | 77 | 2 | 2 | 124 | 0 | 73.13 |
| myob300 | 11 | 11 | 10 | 2 | 2 | 4 | 1 | 116.63 |
| mypc110 | 39 | 39 | 36 | 2 | 2 | 41 | 0 | 330.97 |
| myraidenii | 29 | 29 | 29 | 2 | 2 | 30 | 0 | 21.39 |
| nxvm | 74 | 74 | 67 | 2 | 2 | 128 | 0 | 123.28 |
| repository | 0 | 0 | 0 | 0 | 2 | 26 | 11 | 131.95 |
| runos | 41 | 42 | 0 | 2 | 1 | 28 | 0 | 81.84 |
| setup | 1 | 1 | 1 | 0 | 0 | 0 | 0 | 0.00 |
| x86-core-base | 29 | 52 | 36 | 0 | 2 | 30 | 4 | 4.01 |
| x86-core-soft | 190 | 197 | 197 | 0 | 2 | 376 | 13 | 166.26 |
| x86-core-whp | 15 | 15 | 0 | 0 | 1 | 12 | 0 | 9.81 |
| x86-debug | 10 | 10 | 10 | 0 | 2 | 18 | 6 | 8.74 |
| x86-ibmpc | 8 | 9 | 9 | 0 | 2 | 14 | 6 | 5.29 |
| x86-nxvm | 327 | 363 | 356 | 0 | 2 | 462 | 11 | 142.92 |

### S8 audit and closure

Reviewed all 20 release hashes, including RunOS preview. All eight frozen
tree IDs equal ac7526e3. Each commit has its own reviewed tree, explicit
paths and remote readback. Removed 1382 temporary files (891462117 bytes)
after processes exited. Keep qualified Ninja, ccache and LTO state, logs,
failure receipts and the machine-readable workload under the final test
ID. Remove the coordinator's t604 scratch after this record.

Seven gates. No guest guards, production fallback or inverted dependencies.
The canonical graph removes the object pool and native rerun matcher.
No parallel test executor. Changed JS and CMake decision proxy 708 to
700, peak file scope 156 to 154, build_graph 59 to 53. The per-file
audit grew from 9 to 15 to check commands and record links. Separate
App fixtures still consume the matching production objects. Source checks,
negative paths, private desktop execution and integration deadlines stand.
Build and test counts above measure actual work, including exceptions.

Close T604 under Td S205. Fixed graph or verifier changes still prevent
cross-publication reuse, and resumed runs repeat static gates. The
interruption source remains unproven. Carry these limits and the two
RunOS relinks caused by consuming the stamped entry into the
[App cost review](../proposals/m5-app-acceptance-performance.md).
No next task admitted.

```text
b6d8998d8 Shared M5 T604 S5 P2: Select canonical Windows targets and inspect isolated package dependencies
dccd2de58 NXVM M5 T604 S6 P1: Bind all four fixed PC compositions and share observer objects
c3d7030f4 MyRaidenII M5 T604 S6 P2: Consume the shared console fixture
75659f2a4 runos M5 T604 S6 P3: Link guest checks against the production object groups
9c9ac496a Shared M5 T604 S7 P1: Discover each owner once and reject inconsistent resume environments
5f66b611a Shared M5 T604 S8 P1: Account for producer contracts and link actions
7c2528b14 NXVM M5 T604 S8 P2: Publish PC variants after canonical graph qualification
4c2f75ece MyNES M5 T604 S8 P3: Publish both variants after shared qualification
262cb652e MyRaidenII M5 T604 S8 P4: Publish both variants after shared qualification
a4aae57b9 runos M5 T604 S8 P5: Publish preview after shared qualification
```

## S9 orchestration

Owner reopened T604 after S8. Supersede 04415055f without rewriting
history. T605 has no technical delivery and remains pending. Bind the
eight packages and nine Apps in the ledger to S8 ec8cd436. Review
SoftPC ee9f5c6f for single command qualification, CTest selection and
batch cleanup. Minimize shared discovery, tool launches, input scans,
resource stalls and retry cost across both ABIs. Keep publication,
frozen packages, App tests, timeouts and guest workload intact.
One Windows Large after implementation. Use historical receipts only
for comparisons. Separate wall time from aggregate process and case time.

### S9 Windows evidence

One fresh delivery.cmd full on 7e7c8a38f with Shared changes.
Evidence d3215942-14e8-4ee5-8e24-bd637550f957. Publication
1dcd8007-b455-4f0c-9f9f-3e2bf5a8e829. No warmup or control run.
All 1640 (inventory, name, group) keys equal S8. Direct 1570,
equivalent 70, historical passes 0. Both producer configurations,
15 package checks and 34 inventory reads hit cache. No CTest
rediscovery. workload.json audits 1081 sources, 17 entry compiles,
22 distinct links including two RunOS check programs, no duplicate
producer contracts. All 20 published digests match.

| Wall seconds | S8 staged | S9 single command |
| --- | ---: | ---: |
| Through publication checkpoint | 74.746 | 63.040 |
| Remaining tests and final binding | 285.188 | 251.289 |
| Total excluding Git and cleanup | 359.934 | 314.332 |
| Scheduled interval within tests | 237.418 | 205.727 |

S9 preparation 5.545, build 50.716, candidate checks 1.813, preflight
0.009, discovery 1.412, input verification 2.796, publication 0.445,
checkpoint 0.304, tests 248.544 and final binding 2.745 seconds.
Specialized gates inside tests took 22.486 and 13.714 seconds.
S8 needed an extra RunOS timestamp proof. The total delta cannot
be attributed solely to scheduling. Eight slots, not a four-slot
measurement. Even at eight the 240 s challenge remains open.

| Owner | Batches S8/S9 | Direct | Equivalent | S9 case seconds | S9 wrapper seconds |
| --- | ---: | ---: | ---: | ---: | ---: |
| lib | 17/17 | 148 | 12 | 59.03 | 4.43 |
| emulator | 3/3 | 40 | 6 | 6.91 | 0.73 |
| x86-debug | 3/3 | 18 | 6 | 5.38 | 0.68 |
| x86-ibmpc | 3/3 | 14 | 6 | 2.24 | 0.64 |
| x86-core-base | 2/2 | 30 | 4 | 2.14 | 0.43 |
| x86-core-soft | 9/9 | 376 | 13 | 158.18 | 2.56 |
| x86-core-whp | 2/2 | 12 | 0 | 7.56 | 0.43 |
| x86-nxvm | 14/14 | 462 | 11 | 117.74 | 3.63 |
| repository | 24/24 | 26 | 11 | 141.63 | 6.78 |
| mynes | 20/20 | 124 | 0 | 67.40 | 4.13 |
| myraidenii | 4/4 | 30 | 0 | 19.94 | 0.90 |
| nxvm | 35/25 | 128 | 0 | 108.99 | 5.25 |
| myob300 | 4/4 | 4 | 1 | 120.90 | 1.06 |
| mypc110 | 23/15 | 41 | 0 | 340.73 | 3.93 |
| my5160 | 6/6 | 8 | 0 | 53.33 | 1.22 |
| my5170 | 8/8 | 18 | 0 | 47.01 | 1.69 |
| mydeskpro386 | 9/9 | 63 | 0 | 131.94 | 1.97 |
| runos | 23/14 | 28 | 0 | 77.64 | 3.55 |

Batch elapsed 1540.327 to 1522.897 cumulative seconds. CTest wrapper
gap (batch elapsed less CTest wall) 51.537 to 44.017. JUnit case sum
1479.846 to 1468.682. Neither sum is a wall saving. Average active
batches 6.49 to 7.40. S9 had sufficient runnable work to keep CTest
at one slot per batch. Isolated owner grouping and spare-slot leasing
were exercised by the scheduler regression only. No isolated App
delivery timing is claimed. Repository checks increased. Cleanup
contract 13.559 to 20.238 s includes a new 51-directory boundary
case. Initial focused check caught CMD marker whitespace, corrected
before qualification. No failed or resumed Large test.

Seven-point review. Reuse publication, graph and recovery checks
at boundaries. Keep receipt orchestration above owner selection.
Share independence logic with partial recovery. Isolate checkpoint
and directory scan logic from the scheduler. Keep phase names and
documented retry IDs. Track cases separately from wrapper costs.
Tool tests cover scope, owner ordering, bounded slots, cleanup
and negative paths without modifying App fixtures. S8 registrations
show only linked timing dependencies, retained in one lease.
Desktop start 80.78 to 5.72 s. Firmware cross-width exclusion retained.
SoftPC ac7526e3 eight trees unchanged. Shared 0d4c487a3, NXVM
4691c165e, MyNES f2b1838be, MyRaidenII 2a13b9d09 and RunOS 6fc73dc6a
pushed with verified remote. Git review, commit and push receipts
are separate from qualification.

Five handoffs add 21.050 s review, 27.698 s commit and 47.750 s push.
Cleanup removed 522 files (453713720 bytes), all 80 targets absent.
Coordinator keeps receipts and source audit for the next delivery,
Ninja and ccache for incremental work. No guest disks retained here.
S9 delivered. Keep T604 open for remaining shared costs including
nine Ninja launches on two trees, serial specialized gates and repeated
handoff scans. Retain separate ownership and verified push boundaries.
T605 remains pending for App workloads only.

## S10 final shared overhead and closure

One fresh Windows delivery 1ac8d866-50fa-4e2e-88a3-0f86efb4f3a9,
publication 31924bfa-56be-4775-bfb6-58574a8cd0c7 on 5622062a4 with
Shared edits. No control, warmup, retry or archival rerun.

| Wall seconds | S9 | S10 |
| --- | ---: | ---: |
| Preparation | 5.545 | 5.051 |
| Build | 50.716 | 33.106 |
| Candidates and preflight | 1.822 | 2.070 |
| Discovery | 1.412 | 1.219 |
| Verification before publication | 2.796 | 2.462 |
| Publication and checkpoint | 0.749 | 0.757 |
| Tests including specialized gates | 248.544 | 242.004 |
| Final binding | 2.745 | 3.072 |
| Command total | 314.332 | 289.744 |

Both used eight slots. The S8 staged chain took 359.934 s. S10
still exceeds 240 s. No four-slot timing, isolated App timing or
unchanged warm-build estimate inferred. S10 specialized gates took
22.846 and 22.841 s concurrently, versus 36.200 s serial.
Scheduling occupied 212.749 s, up from 205.727. Cumulative batch
1542.693 s, JUnit 1488.590 s, outer less CTest 46.483 s (S9 44.017).
Average active batches 7.25. PC110 desktop 150.526 s and OB300
119.777 s. Preserve guest routes and timeouts. App workloads remain
in the [next proposal](../proposals/m5-app-acceptance-performance.md).

The entire S9 owner table carries forward by exact equality of
1640 graph/name/group keys across all eight packages and nine Apps.
182 batches, 1570 direct executions, 70 equivalent obligations, no
historical passes. Both producer graphs and 15 isolated package
configuration keys reused. No new enumeration among 34 inventories.
workload.json covers 1081 sources and no duplicate compile contract.
Two final Ninja invocations replace nine. Two additional commissioning
passes were necessary for changed verifier identity. 34 entry compiles,
42 links, including 17 compiles and 20 links for first timestamp samples.
The remaining two non-release links consume the stamped RunOS entry.
Two recipe queries replace 20. Verified each stamp, compile and link
command against the S9 records. All 19 releases and preview verified.

Seven gates. Reject invalid cleanup targets before enumeration without
dropping path or reparse checks. Keep per-ABI planning above Ninja.
Share direct recipes by output without aliasing distinct targets.
Split profile selection from execution. Textual branch token count
in changed JS and CMake 582 to 586, including the new push path.
Keep explicit phase and commit receipts. Separate measured application
cost from tool costs. Tool tests remain under test/tools. Cleanup test
20.238 to 9.303 s. Handoff 17.513 to 24.308 including the added real
commit-push fixture. Impact 25.959 to 26.358 with unchanged test.
No separate experiment attributing variation to a specific cause.

Shared afbedea2c, NXVM 7ea11a476, MyNES 1a0a91dd1, MyRaidenII
a0c32f772 and RunOS 9964e2d3c. Verified each exact remote ID.
Five reviews 23.901 s plus five commit-push calls 60.088 s vs
96.498 s staged total in S9. Exclude coordinator staging, documentation
and cleanup. Keep owner review, fresh binding and remote readback.
Verified automatic baseline 9964e2d3c. Eight tree IDs match ac7526e3.
Removed 540 files (482802348 bytes), all 100 targets absent.
Keep logs, command proofs, receipts and audit for baseline and review,
Ninja, ccache and LTO state for reuse. Remove coordinator scratch after P7.
Close T604. T605 remains pending for App workloads only.

## S11 producer audit

Reopened by owner at c67c56d7c. Admission 57ded7b17 combined S11 and
S12 before one coordinated Windows qualification. No control runs.
S10 1ac8d866 and current compile_commands plus object SHA-256 give the
following same-ABI inventory. Rules are possible producers, not cache misses.

| ABI | S10 rules | Current | Extra before | Extra now | Equal before | Equal now |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| x64 | 1136 | 1097 | 76 | 37 | 42 | 3 |
| x86 | 1039 | 1007 | 55 | 23 | 35 | 3 |

Removed 71 equal producers. By x64/x86 the reductions are x86-nxvm
source 21/21 and fixtures 11/8, core-base 2/0, DeskPro source and
fixture 3/3, PC110 1/0 and RunOS 1/0. The object libraries feed the
existing archives. Trace-neutral code stays shared. Each PC links its
actual binding and keeps its own profile assertions. No new runtime
dispatch, ISA, ABI or guest behavior. Unknown board link targets still fail.

The remaining 60 extra producers comprise core-base 28 and Soft 14
for LTO/profile, observable and substituted scheduler paths, board advance
2 for trace, board tests 6 for timing inventory, diagnostic and assertion
variants, EGA 2 for distinct INT10 mode and frozen inputs 8. Six equal
objects remain inside the pin, lib base/input.c and kvm-console/console.c
and x86-ibmpc product/entry.c per ABI. Refer these to SoftPC. The
lib kvm-base input test substitutes the keyboard mapper. No missing
objects. Kept all 54 differing variants.

## S12 test audit and closure

S10 and S12 have the same 1640 registration keys and groups across
34 inventories. Direct/equivalent went from 1570/70 to 1558/82.
Three absolute-input checks, four scratch-only differences and five
generated negative inputs account for the twelve savings. Match command,
owner, properties and relative fixture paths with file hashes. The mutation
regression changes one generated input and requires separate execution.
One selection path and no new fallback. All 171 integrations remain.
Different MMC3 ROMs, cold/reset/recovery and distinct disk, firmware
and display assertions retain their own runs. Registration equality
cannot prove equal instruction streams. App-internal work stays in T605.

Failure ledger and recovery under the original assertions and deadlines

- run-d63a066f-4995-4974-b8ac-98cee726b266 took 739.349 s, including
  529.684 s build, 83 C steps and 602 executable links to 601 outputs.
  RunOS alone needed an initial timestamp proof after its wiring changed.
  Shared archive migration relinked hundreds of tests. Cleanup enumerated
  build while handoff created a sibling. Move seven scratch producers
  under NXVM_TEST_OUTPUT. Keep link refusal and all checks.
- run-1c1fe5b6-9f79-4d69-bfe4-c69825ed050b took 117.199 s. Carried
  8 batches with 26 starts worth 319.014 cumulative seconds. Cleanup passed.
  The board graph verifier rejected the new support target. Classify both
  new targets as board-base. The fixed verifier and source manifest
  invalidate the publication binding, requiring fresh qualification.
- run-c919085e-5d33-4631-ae9f-9677ac614203 took 400.000 s. All 34 inventories
  reused, 17 C steps, 22 distinct executable links including two RunOS
  checks, 19.869 s build. MyPC110 desktop alone failed at cycle POST 102
  after 332.220 s, CRC d92cec49. See mypc110-post-102.png with that receipt.
  Same signature as T601. No timing or firmware change and no repair claim.
- run-fb25b7dc-9a12-40e8-9201-f12e12d4c4eb took 277.375 s. Only desktop
  ran again and hit the same POST during fresh. Launch f0e54c79 aborted
  at tool discovery in 1.304 s near a Windows resource error. Rechecked
  CMake 4.4.1. The two publications agreed on PC110 code and data sections,
  INI, media and CMOS. Eight bytes differed in PE headers and build time.
- run-d24687fd-20cc-4c15-9c91-718f84bce688 passed in 195.640 s, carrying all
  178 valid batches from the same publication and running desktop in
  147.283 s. Original cold, input, lifecycle, isolation and CRC checks
  passed. Both failed screens retained. Intermittent POST remains open.
  The fixed-input recovery limit and 26.728 s checks on this retry remain
  costs. These attempts measure failure handling, not a clean speedup.

Final workload.json covers 1081 source paths, 2104 producer rules,
22 unique links and 1640 obligations with no duplicate contract.
179 passing batches total 1617.388 JUnit seconds. No earlier qualification
credited. Windows dual ABI checks, full integrations, frozen ac7526e3
and all 19 releases plus the preview verified by digest.
Seven-point review retained the original dependency direction and
per-App tests, removed duplicate compilation and test execution, used
explicit targets and named input groups, kept existing negative checks,
avoided extra runtime branches and recorded costs above. No control,
guest change, Linux build or T605 admission.

S11 delivery 2acb03078, 9fdf1023c, 6f79ffd69. S12 b4685a435,
9954186b9, 63a5df481, 7874767c9 and 58efb8ebd pushed and checked.
Baseline verified by run-24fd674f-1769-4a9f-87f6-74d998fc78bb.
Removed 1233 temporary files (605055063 bytes), zero of 145 targets
left. Keep receipts, failure frames and persistent caches. Close T604.

## S13 shared test producer repair

Owner-approved corrective after S12, admitted 3476d5eed. The narrow
freeze exception covered two test build files and their manifests.
[Eight-tree pin](../../../tools/nxvm/shared_baseline.json) records both the
SoftPC source ac7526e368b64cca326df4df96b13a76a6d57551 and the standalone
NXVM export 8413f55437732e579f4fb6d486d9ad59837582da. All eight paths
are frozen again. The other six trees retain their original IDs.

SoftPC can import the four changed files verbatim from that export.
The parent matched SoftPC 80e7e8c9 on all eight paths. Git apply --check
--index passed against the sibling without applying changes. After import,
compare each path's Git tree ID to the pin. Only test/lib
8df6ffd03ca6bbaf2b61819a84b99a79cb8a85b9 and test/x86-ibmpc
0e79b6c025c91b47fd0fd5a6d5ec52f44ac936c5 change. SoftPC build and
acceptance remain with the receiver. No Linux artifacts or license change.

The keyboard test links base with an explicit Linux adapter on Windows.
The retirement barrier keeps its worker and component substitutes and
links kvm-console. The entry fixture keeps its session stubs and links
x86-ibmpc-product-entry. Existing archives supply the production functions.
Both widths passed all three probes and native keyboard decoding.
Reviewed symbols, source ownership and assertion flags. No new target,
runtime check, production branch, API or ABI. The only new conditional
placement uses the existing WIN32 block. No duplicate fixture logic.

Windows Large run-22664a3a-a113-4034-b0be-16e591be8b59 passed once in
286.001 s with 41.564 s build, 1.905 s discovery, 0.499 s publication
and 227.235 s tests. No controls, retries or historical passes.
158 batches, 1536 direct, 67 equivalent and 1603 total obligations.
All 171 integrations retained. Only the two unchanged repository tool
inventories (37 obligations) were outside the selected layers.
JUnit work 1362.272 s. No claim of a wall time gain from six rules.

The receipt's workload.json covers 1081 paths. Rules fell from
1097 to 1094 on x64 and 1007 to 1004 on x86. SHA-256 of same-source
objects within each ABI found zero equal extras and zero missing.
The 34 and 20 differing variants retain the S11 reasons. All 28 EXE
links distinct. Verified all 19 releases and preview against receipt
digests. P3-P6 c08d9cd63, a4845ad1a, 799857aa8 and 6ee1253be pushed
and checked. Post-delivery pin d4a06e1b7 verified against all eight trees.
Removed 532 files (453453497 bytes) across 80 targets with zero left.
Keep receipts, audit and persistent caches. T604 closed. T605 pending.
