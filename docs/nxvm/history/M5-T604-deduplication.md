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
