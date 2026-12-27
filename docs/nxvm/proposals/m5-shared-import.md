# M5 T617 shared import

P1 admit and pin the source decision. P2 import SoftPC ca831d44 unchanged,
restore native coverage outside shared packages and isolate test work.
P3 update NXVM pins and publish PC profiles. P4 through P6 publish other
Windows products by owner. P7 close after full coverage and eight checks.
Preserve T616 scratch review, native locks, independent tests and WHP scope.

## Outer cleanup

Owner-approved follow-up from f864107e48. One active NXVM packet, serial
S reviews and one combined S6 qualification. Component assignments can run
in parallel. Main owns integration, docs, index, refs, all builds and
temp.ini current (10 GiB total, eight build slots). Three helpers edit
only assigned sources, inspect the shared contracts read-only, generate
no scratch and report at five minutes or on conflict. Stop writes before
cross-review. Preserve all S1 pins, isolation and negative coverage.

| Stage | Writer and scope | Required evidence at join |
| --- | --- | --- |
| S2 | gates, root test registration and boundary scripts, shared_boundaries | Portable checks plus local negative cases, fixture and link parity |
| S3 | nes, src/test app-mynes | Debug and battery byte order, independent readers, monitor and lifecycle |
| S4 | raiden, src/test app-myraidenii | One directory query, root and UNC behavior, invalid inputs |
| S5 | main, nxvm-product composition INI and corresponding tests | Directory, rooted media, capacity, separators, INI identity |
| S6 | main, combined review and publication | Independent cross-review, ten trees, full receipt, receiver hashes and cleanup |

Each component owns its test deltas. No public package writes or changes
to session scope. Retain exceptions where the existing contract differs
and record evidence in T617 history before closure.

## S7 local refresh

Audit the complete SoftPC b32db7db source and test set against ca831d44.
Check the Lib provider lists, graph consumers and diagnostic fixtures before
copying changed blobs. Update only the local baseline outside those trees.
Verify all manifests and the local CMake consumers without sibling inputs.
Defer release and delivery to a separately authorized round.

## S7 handoff

S7 was suspended for S8 at owner request to proceed to the next baseline.
Retain its seven imported Lib files and local pin, unstaged on 527b39eae1.
Ten trees, 428 files and 418 entries matched b32db7db. Lib layout,
KVM and Lib graph checks, all three standalone DAG negatives, manifests
and documentation passed locally. No unresolved local objection.
The [S22 delivery](../history/M5-T617-shared.md#s22-closure) completed the deferred checks.

### M5 T617 S7 Local SoftPC refresh

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T617 after S6. |
| Admission And Approval | Owner requested an audit, exact import and local adaptation. |
| Objective | Synchronize five source and test pairs and their pin. |
| Non-goals | No release, push, Linux product or RunOS session change. |
| Reference Baseline | NXVM 527b39eae1 and SoftPC b32db7db. |
| Candidate Proposal | [Local refresh](#s7-local-refresh). |
| Files And ABI Surface | Changed Lib checks, fixtures, manifests and shared baseline. No ABI change. |
| Applicable Rules | NXVM reading set, source policy, execution, coding, architecture and documentation. |
| Verification | Compare Git blobs, trees and manifests, run CMake layout, graph, selftest and documentation checks. |
| Expected Markers | Ten exact trees, all negative diagnostics retained, no drift. |
| Asset Needs | Existing Windows CMake 4.4.1 and isolated temp.ini current scratch. |
| Reporting Requirements | Changed paths, local results and remaining delivery scope. |
| Stop Conditions | Unrelated edits, behavioral drift or lost checks. |
| Exit Criteria | Locally verified import. Formal closure awaits full delivery. |
| Original Owner Request | Audit and import latest SoftPC ten directories verbatim and adapt locally. |
| Similar-Issue Sweep | Provider selection, KVM graph callers, standalone manifests and outer pins. |

## S8 baseline

Inventory all C and D production and test trees, direct consumers,
cross-package calls and callback bindings, build owners, outstanding
risk and repeatable cost samples. No fixes in this inventory.
Keep the S7 inputs frozen. Further work needs its own admission.

### Measurement plan

Use the S7 working inputs with CMake 4.4.1 on Windows. One serial warmup
and five serial samples per workload, no competing builds. A sweep checks
twelve manifests in fixed order or runs four production corpus scripts.
Require a zero exit and successful owner diagnostic for each invocation.
Budget 120 seconds. Report wall and process CPU milliseconds and ranges.
Mark spread above 25 percent of median noisy. Do not infer a speedup
from this single baseline. Recheck any future median slowdown above
five percent under matched inputs and alternate baseline/candidate.
No guest performance claim from build checks.

### Inventory results

Read-only source review at 527b39eae1 with local S7. All tracked files
under the twelve roots count toward Files. C/H lines exclude trailing
blank lines. Build lines count CMakeLists.txt and cmake scripts. API counts
headers ending in _interface.h. Static scores use one per named C definition
plus if, for, while, non-default case, ternary and short-circuit operators.
Exclude literals and comments. Count inline definitions, merge same names
within a file and do not expand macros or select a preprocessor branch.
These estimates select reviews. Confirm affected functions in each build.

| Root | Files | C/H | Lines | Build | API | Functions | CC | Peak | CC > 30 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| src/nxvm-hardware | 143 | 135 | 25839 | 480 | 54 | 1148 | 6919 | 62 | 13 |
| src/nxvm-machine | 42 | 37 | 3750 | 57 | 9 | 161 | 950 | 41 | 4 |
| src/nxvm-product | 19 | 11 | 765 | 127 | 5 | 26 | 187 | 21 | 0 |
| src/x86-core-base | 55 | 52 | 7773 | 37 | 34 | 309 | 1797 | 51 | 3 |
| src/x86-core-soft | 24 | 19 | 26896 | 207 | 2 | 872 | 8350 | 377 | 39 |
| src/x86-core-whp | 12 | 10 | 4502 | 21 | 0 | 178 | 1867 | 85 | 11 |
| test/nxvm-hardware | 283 | 276 | 66472 | 716 | 23 | 1768 | 19531 | 280 | 129 |
| test/nxvm-machine | 34 | 32 | 4035 | 99 | 6 | 150 | 1250 | 97 | 9 |
| test/nxvm-product | 12 | 10 | 1585 | 53 | 2 | 61 | 532 | 73 | 6 |
| test/x86-core-base | 16 | 14 | 1924 | 34 | 0 | 73 | 582 | 37 | 3 |
| test/x86-core-soft | 210 | 198 | 86481 | 569 | 0 | 2303 | 33879 | 173 | 322 |
| test/x86-core-whp | 11 | 9 | 4735 | 38 | 0 | 166 | 1149 | 79 | 6 |

### Consumer evidence

B, S, W, H, M and P denote Base, Soft, WHP, Hardware, Machine and Product
in that order. Each cell records h for an explicit package include, then
the number of distinct matching function names used with parentheses,
then r for other function-name references. Scan all production C/H files
including conditional paths. The last column records direct A/B includes.
A missing header marker with a call deserves review. The lexical screen
does not resolve function pointers, prove execution or identify all types.

| Consumer | B | S | W | H | M | P | Shared includes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| x86-core-base | - | - | - | - | - | - | lib |
| x86-core-soft | h78r3 | - | - | - | - | - | lib |
| x86-core-whp | h81r1 | - | - | - | - | - | lib |
| nxvm-hardware | h30 | - | - | - | - | - | kvm, lib |
| nxvm-machine | h30 | - | - | h38 | - | - | emulator, kvm, lib, x86-debug |
| nxvm-product | 1 | - | - | - | h8 | - | emulator, ibmpc-product, lib |
| app-my5160 | h | - | - | h4 | h3 | h1 | lib |
| app-my5170 | - | - | - | h4 | h2 | h1 | lib |
| app-mynes | - | - | - | - | - | - | emulator, kvm, lib |
| app-myob300 | h14 | - | - | h15 | h4 | h3 | kvm, lib |
| app-mypc110 | h16 | - | - | h52 | h3 | h3 | ibmpc-product, lib |
| app-myraidenii | h14 | - | - | - | - | - | emulator, kvm, lib |
| app-nxvm | - | - | - | h7 | h2 | h1 | lib, x86-debug |
| app-runos | h25 | - | - | h71r4 | - | - | emulator, ibmpc-product, kvm, lib |

Read only the two main Windows Release Ninja graphs. Count direct objects
and named libraries in the executable link rule. Exclude old profile trees,
test links and order-only targets. These cached rules predate S7. They show
planned link inputs, not extracted archive members or runtime coverage.

| Configuration | Target | EXE | Outer inputs |
| --- | --- | --- | --- |
| x64 | app-nxvm | vm-0-5-0600.exe | BSHMP |
| x64 | app-nxvm-whp | whp/vm-0-5-0600-whp.exe | BWHMP |
| x64 | app-my5160 | my5160-vm-0-5-0600.exe | BSHMP |
| x64 | app-my5170 | my5170-vm-0-5-0600.exe | BSHMP |
| x64 | app-mypc110 | src/app-mypc110/mypc110.exe | BSHMP |
| x64 | app-mypc110-whp | whp/mypc110-whp.exe | BWHMP |
| x64 | app-myob300 | src/app-myob300/myob300.exe | BSHMP |
| x64 | app-myob300-whp | whp/myob300-whp.exe | BWHMP |
| x64 | app-mynes | app-mynes-product/mynes_0_0_0044.exe | - |
| x64 | app-runos | src/app-runos/runos.exe | BWH |
| x64 | app-myraidenii | src/app-myraidenii/product/myraidenii_0_0_0007.exe | BS |
| x86 | app-nxvm | vm-0-5-0600.exe | BSHMP |
| x86 | app-my5160 | my5160-vm-0-5-0600.exe | BSHMP |
| x86 | app-my5170 | my5170-vm-0-5-0600.exe | BSHMP |
| x86 | app-mypc110 | src/app-mypc110/mypc110.exe | BSHMP |
| x86 | app-myob300 | src/app-myob300/myob300.exe | BSHMP |
| x86 | app-mynes | app-mynes-product/mynes_0_0_0044.exe | - |
| x86 | app-myraidenii | src/app-myraidenii/product/myraidenii_0_0_0007.exe | BS |

The final consumer selects one implementation through x86-core-machine-api
in cmake/MachineProvider.cmake. Soft is the default. Both providers bring
Base. Hardware board support and Machine use that API. Machine exports the
board and adapter and privately uses the linear Debug target. RunOS selects
WHP and directly links the adapter and board without Machine or Product.
Its software CPU fixtures do not change the published selection.

Product factory registers read_information at factory.c line 107. The info
extension calls it and line 136 invokes x86_core_base_cpu_profile_name,
declared by Base processor_interface.h and defined in profile.c. Product
gets the declaration transitively. Neither its direct link list nor
edges_composition names Base. Review whether to expose a display name via
existing Machine information or explicitly authorize the narrow Base edge.
Keep product formatting out of Base. Require info tests on both providers.
Do not widen the general allowlist to make the check pass.

### Measurement results

Windows, serial fresh CMake processes. Wall time includes process startup
and output collection. CPU sums child process time. Each cell is wall / CPU
in milliseconds. All 96 invocations succeeded and emitted verified markers.
Order B, S, W, H, M, P with src then test using test/lib/support/verify_manifest.cmake
and TEST_ROOT. For corpus use S, H, M, P with each src verify_corpus.cmake.

| Round | Manifest sweep | Corpus sweep |
| --- | --- | --- |
| Warmup | 1690 / 1265.625 | 1126 / 968.75 |
| 1 | 1650 / 1265.625 | 1086 / 1015.625 |
| 2 | 1533 / 1296.875 | 1120 / 984.375 |
| 3 | 1545 / 1250 | 994 / 781.25 |
| 4 | 1570 / 1187.5 | 1012 / 828.125 |
| 5 | 1520 / 1281.25 | 1000 / 921.875 |
| Median | 1545 / 1265.625 | 1012 / 921.875 |
| Range width | 130 / 109.375 | 126 / 234.375 |

Wall spreads meet the plan. Corpus CPU spread exceeds 25 percent.
Use wall medians for planning and repeat before any CPU claim.
S6 full delivery is historical only. No release or guest run in S8.

### Review dispositions

1. Performance. MMIO can try store_move then string_prepare on the same
   exit. Count decode attempts, register reads, fallback and guest results
   per exit before changing this path. Preserve VM86, width and REP checks.
   Base cache eligibility needs byte and line proofs for different providers.
2. Complexity. Inspect the production list below by owner. Soft primary
   timing includes 171 case labels in 377 points. WHP operand_op has none
   in 85. Separate data choices from state changes. No mechanical splitting.
3. Boundaries. Reuse Lib parsing and hashing after diagnostic parity.
   Machine and Product import Hardware corpus logic. Keep layer rules
   local and retain the WHP-specific platform boundary.
4. Simplicity. Check board display_ports layout before removing a write-only
   field. Machine display_kind mirrors latest_snapshot.kind and is read
   by tests. Keep pending and generation. Preserve invalid snapshot injection
   and PS/2 button contracts until separate adapter tests prove equivalence.
5. Dependencies. Resolve Product's indirect Base call above. Verify activated
   provider, callbacks, configured transitive targets and extracted objects
   again at delivery. Do not infer a runtime bug from the observed edge.
6. Tests. Retain independent expected timing, corrupt-frame, disabled device,
   missing-provider and partial initialization cases. Review shared PIC
   setup and CMPXCHG/XADD operands within their owners first. Test peaks
   below are prioritized, not an authorization to drop assertions.
7. Efficiency. The two serial sweeps measure entry costs only. Require
   old and new negatives, isolated package builds, no cross-repo dependency
   and existing workspace limits before consolidating gates.
8. Symmetry. Base and WHP lack a local production verify_corpus entry.
   Compare existing repository checks before filling gaps. Preserve the
   common runtime object contract, naming exceptions and paired manifests.

No code changes or delivery acceptance in S8. All items are review inputs.
Start with gate parity, then state and ownership, then measured CPU work.
Guest timings, final object extraction and independent rebuilds remain
outside this source and governance baseline.

### Production functions above 30

Names omit the package prefix. Review groups follow source ownership.

| Source | Function | CC |
| --- | --- | --- |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_primary_source_instruction_cost | 377 |
| x86-core-soft/cpu/cpu_timing.c | cpu_timing_select_v30 | 336 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_80486_nominal_instruction_cost | 291 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_control_stack_source_instruction_cost | 262 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_dispatch_primary | 260 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_80486_operand_cache_penalty | 231 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_source_timing_primary_shape | 168 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_legacy_source_instruction_cost | 154 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_80386_privileged_source_instruction_cost | 128 |
| x86-core-soft/machine/machine.c | machine_execute_budget | 104 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_instruction_metadata_get | 96 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_dispatch_0f | 93 |
| x86-core-whp/scalar.c | operand_op | 85 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_80286_system_source_instruction_cost | 78 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_nec_emulation | 72 |
| x86-core-whp/store.c | string_prepare | 69 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_exec_ins | 66 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_ser_task_transition_tss_plan | 65 |
| x86-core-whp/store.c | scalar_transfer | 64 |
| nxvm-hardware/chips/hdc/xebec.c | chips_hdc_xebec_complete_dcb | 62 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_80386_source_instruction_cost | 61 |
| nxvm-hardware/chips/video/video.c | chips_video_capture_text_snapshot_from | 60 |
| nxvm-hardware/chips/fdc8272/fdc.c | chips_fdc8272_execute | 56 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_kma_linear_logical | 55 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_80386_secondary_source_instruction_cost | 55 |
| x86-core-base/machine/memory.c | machine_memory_route_resolve | 51 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_exec_int | 51 |
| x86-core-soft/cpu/cpu_timing.c | cpu_timing_emulation_l2 | 51 |
| x86-core-base/cpu/decode_interface.h | cpu_decode_immediate_bytes | 50 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_kma_read_physical | 49 |
| x86-core-whp/store.c | begin_store | 49 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_instruction_lexeme_scan_with_options | 47 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_80486_l2_instruction_cost | 47 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_ksa_load_sreg | 46 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_prefix_lock | 45 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_emulation_form | 45 |
| nxvm-hardware/chips/keyboard/keyboard.c | chips_keyboard_write | 44 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_fpu_escape | 43 |
| nxvm-hardware/chips/hdc/hdc.c | chips_hdc_execute_command | 42 |
| x86-core-whp/store.c | store_observe | 42 |
| nxvm-machine/runtime/debug_adapter.c | runtime_debug_execute_request | 41 |
| x86-core-soft/machine/retirement_observation_interface.c | machine_retirement_observation_modrm_index | 41 |
| nxvm-machine/runtime/runner.c | runtime_runner_run | 40 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_execution_refresh_state | 40 |
| x86-core-soft/machine/cpu_bus.c | machine_cpu_external_cycle_trace | 40 |
| nxvm-hardware/board-base/board_deadline.c | board_base_deadline_observe | 39 |
| nxvm-hardware/board-base/machine_plan.c | board_base_plan_validate | 39 |
| nxvm-machine/runtime/machine.c | runtime_create | 39 |
| x86-core-base/cpu/decode_interface.h | cpu_decode_modrm_present | 39 |
| x86-core-whp/store.c | store_next | 39 |
| x86-core-whp/executor.c | run_interval | 38 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_source_timing_string_modifiers | 37 |
| x86-core-whp/scalar.c | stack_op | 37 |
| x86-core-whp/store.c | store_move | 37 |
| nxvm-hardware/board-base/vadp.c | board_base_vadp_configure | 36 |
| nxvm-hardware/chips/ct-vga/ct_vga.c | chips_ct_vga_capture_snapshot | 36 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_kdf_modrm_form_valid | 36 |
| nxvm-hardware/adapter/keyboard_mapper.c | adapter_keyboard_map_kvm_key | 35 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_8086_group3_model_cost | 35 |
| nxvm-hardware/chips/hdc/hdc.c | chips_hdc_write | 34 |
| nxvm-machine/runtime/preparation.c | runtime_require_service | 33 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_kma_prepare_physical_linear | 33 |
| x86-core-soft/cpu/cpu_timing.c | cpu_timing_capture_formula_inputs | 33 |
| nxvm-hardware/chips/keyboard/keyboard.c | chips_keyboard_track_native_byte | 32 |
| nxvm-hardware/chips/video/video.c | chips_video_register_read | 32 |
| x86-core-soft/cpu/cpu_instructions.c | cpu_execution_deliver_exception | 32 |
| x86-core-soft/cpu/cpu_timing_model.c | cpu_80486_source_instruction_cost | 32 |
| x86-core-whp/scalar.c | string_op | 32 |
| x86-core-soft/machine/retirement_observation_interface.c | machine_retirement_observation_capture_io | 31 |
| x86-core-whp/store.c | masked_loop | 31 |

### Test peaks by package

| Test source | Function | CC |
| --- | --- | --- |
| test/nxvm-hardware/chips/ct-vga/ct_vga_contract_smoke.c | main | 280 |
| test/nxvm-machine/runtime/support/runner_display_cadence_checks.c | nxvm_machine_test_runtime_support_runner_bound_delivery | 97 |
| test/nxvm-product/composition/factory_smoke.c | main | 73 |
| test/x86-core-base/machine/memory_routes_smoke.c | x86_core_base_test_machine_registration_atomicity | 37 |
| test/x86-core-soft/cpu/cpu_cache_smoke.c | x86_core_soft_test_cpu_cache_task_timing | 173 |
| test/x86-core-whp/integration/machine_smoke.c | x86_core_whp_test_integration_check_reset | 79 |

## S9 through S22 delivery

S8 inventory accepted as local evidence. Carry S7 publication and S8
delivery into the owner-approved single Windows full round. Keep the ten
trees at b32db7db and preserve all previous negative controls, T616 isolation
and product behavior. No Linux output. One coordinator and three concurrent
helpers at most, in two waves. Helpers own only their assigned src and test
pair including manifests. Read all contracts, do not alter other owners,
shared inputs, Git, tools, build trees or scratch. Stop for overlap,
contract changes or at five minutes. Main owns all evidence and commands,
eight slots, temp.ini current under 10 GiB. Join each component before
review, then independent read-only cross-check. Prepare dependent changes
in parallel, review in order. No intermediate official releases.

- S9 Shared verifier parity and reuse.
- S10 Package construction and symmetry.
- S11 Redundant display state.
- S12 Product composition and configuration.
- S13 Machine execution and lifetime.
- S14 Input ownership.
- S15 Display and VGA capture.
- S16 Storage controllers and board.
- S17 Base memory routes and decode.
- S18 WHP exit paths.
- S19 Soft CPU and FPU execution.
- S20 Soft timing models.
- S21 Test fixtures and complexity.
- S22 Joint Windows acceptance.

### S8 brief

### M5 T617 S8 Outer component baseline

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T617. [S7 handoff](../proposals/m5-shared-import.md#s7-handoff) suspended pending delivery. |
| Admission And Approval | Owner approved S8 from the six-component plan. |
| Objective | Record C and D consumers, eight review gates, static hotspots and comparable baseline workloads. |
| Non-goals | No production, test, tool, published artifact, Linux build or session changes. |
| Reference Baseline | NXVM 527b39eae1 with the local S7 b32db7db pin. |
| Candidate Proposal | [S8 baseline](../proposals/m5-shared-import.md#s8-baseline). |
| Files And ABI Surface | NXVM task records only. Inspect all six src/test pairs, no ABI changes. |
| Applicable Rules | NXVM reading set, shared architecture, coding, documentation and execution rules. |
| Verification | Inventory tracked files, trace callers, compare manifests, repeat CMake checks, verify docs and diff. |
| Expected Markers | Six owner rows, twelve valid manifests, all measured hotspots and explicit evidence limits. |
| Asset Needs | Existing Windows CMake 4.4.1, read-only caches, no guest media. |
| Reporting Requirements | Mark measured, inferred and unresolved items separately. |
| Stop Conditions | Concurrent changes, missing owners, shared drift or misattributed evidence. |
| Exit Criteria | Complete inventory, reviewed measurements and explicit follow-up dispositions. |
| Original Owner Request | Admit S8 for the proposed peripheral component baseline. |
| Similar-Issue Sweep | All Apps, package dependencies, CPU variants, fixtures, test-only state and gate duplication. |

## Component review packets

Serial review record for parallel work. Stopped both waves before the joint run.
Local reviews were accepted after S22 verification.

### M5 T617 S9 Shared verifier parity and reuse

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S8. S7 and S8 await joint qualification. |
| Admission And Approval | Owner approved continuous S9 through S22 and one final Windows delivery. |
| Objective | Shared verifier parity and reuse. Review against the S8 findings and preserve all applicable contracts. |
| Non-goals | No changes to ten frozen trees, RunOS session or Linux products. |
| Reference Baseline | NXVM 527b39eae1 plus the S7 SoftPC b32db7db import and S8 inventory. |
| Candidate Proposal | [Delivery ledger](../proposals/m5-shared-import.md#s9-through-s22-delivery). |
| Files And ABI Surface | Six C and D pairs and local gates. Preserve external ABI, products and test semantics. |
| Applicable Rules | NXVM reading set, shared coding, execution, architecture and documentation. |
| Verification | Focused checks and independent review, then tools/delivery.cmd full at S22. |
| Expected Markers | Negative parity, complete Windows selection and matching releases. |
| Asset Needs | Existing local inputs and isolated temp.ini scratch only. |
| Reporting Requirements | Eight gates per S, actual diff, receipts, remote and cleanup. |
| Stop Conditions | Scope conflict, unverified behavior, drift, lost coverage or resource limit. |
| Exit Criteria | Component checks, joint Windows proof and scoped verified pushes. |
| Original Owner Request | Complete S9 through S22 in parallel with frozen shared packages. |
| Similar-Issue Sweep | All six packages, eight Apps, CPU variants and fixture owners. |
| Assignments | Wave one Hardware, Soft and WHP. Wave two Base, Machine and Product. Each owns its named src/test pair except verifier and CMake files owned by main. Limits and join per ledger. |

S10 through S21 retain the same owners, verification, limits and stop
conditions. Each objective is the corresponding numbered ledger row.
The S22 packet owns joint qualification.

## S23 acceptance

Pin SoftPC 07079726 for the five shared pairs. Check parity and time the
Windows unit, integration and gate inventory alone and together. Preserve
T616 routing, the S22 stronger checks and all product receivers. Deliver
by owner after full Windows verification. Keep T617 open.

## S24 through S34

Owner approved the series at b4f39441fe. Freeze the ten AB trees.
One coordinator owns integration and the active packet. Parallel component
reviews may prepare changes for later steps. Each step retains the S24
packet fields with its own objective below and defers final qualification
to S34. Preserve all independent expectations, desktop locks, external
failure paths and T616. Stop for drift or lost coverage.

- S24 Baseline inventory.
- S25 V30 memory oracle.
- S26 Types scan efficiency.
- S27 In-memory negative checks.
- S28 WHP operand control flow.
- S29 Software CPU timing.
- S30 Hardware state ownership.
- S31 Base decode and cache.
- S32 Machine and Product lifecycle.
- S33 Gate ownership and symmetry.
- S34 Joint Windows delivery.

Soft owns V30 and timing. Native owns WHP and Base. Device owns Hardware,
Machine and Product. Coordinator owns verifier scripts, manifests, timing,
independent review, receipts and owner-specific delivery. Compare S23 XML
under the same Windows selection. Separate cumulative and wall times.
Include the actual dispositions and eight findings per step at closure.

### M5 T617 S24 Outer baseline

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue open T617 after S23. |
| Admission And Approval | Owner approved S24 through S34 at b4f39441fe for all five PC profiles, MyNES, MyRaidenII and RunOS. No exceptions. |
| Objective | Measure C/D sources, tests and gates. Execute the approved work packages in parallel with one S34 qualification. |
| Non-goals | No Linux products, RunOS session changes or public forks. |
| Reference Baseline | NXVM b4f39441fe with frozen ten AB trees at 07079726. |
| Candidate Proposal | [Import plan](../proposals/m5-shared-import.md#s24-through-s34). |
| Files And ABI Surface | Six C/D source and test pairs, necessary outer qualification and records. No runtime ABI change expected. |
| Applicable Rules | NXVM reading set, source policy, shared execution, architecture, coding and documentation. Check ownership, isolation and negative coverage. |
| Verification | Compare Git trees and manifests, focused parity, dual-width timing, tools/delivery.cmd full, review and verify pushes. |
| Expected Markers | Same S23 inventory or explained additions, Windows full depth, all receiver hashes match. |
| Asset Needs | Existing authorized Windows fixtures and temp.ini workspace. |
| Reporting Requirements | Eight gates, timing, failures, receipts, cleanup and remote IDs. |
| Stop Conditions | Drift, lost checks, unsafe resource contention, quota or scope conflict. |
| Exit Criteria | Verified Windows delivery, frozen AB trees, clean tree and remote parity. |
| Original Owner Request | Complete S24 through S34 with parallel agents and eight reviews per S. Freeze AB, preserve all coverage and RunOS isolation, Windows Large once and push. |
| Similar-Issue Sweep | Check launcher arguments, isolated probes, resource locks and dependencies across all six pairs and consumers. |

## S35 through S40

S35 correlate link logs and case costs. S36 group Soft tests by link contract.
S37 extend Hardware groups. S38 review the four remaining packages and
width equivalence. S39 advance integration prerequisites and measure
contention. S40 compare and deliver all work together. Preserve separate
processes, source audits, working directories, names, timeouts and locks.
Target at most 350 native images, 210 cumulative CD seconds, 185 test
seconds and 480 technical seconds. These are diagnostic goals. Compare
first use after linking and warm runs separately. Use S34 full and warm
records as baseline and one matched warm Soft and Hardware run after full.
Compare scheduling on identical inputs if necessary. Do not prewarm.

### M5 T617 S35 Windows test costs

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of open T617 after S34. |
| Admission And Approval | Owner approved S35 through S40 at 5552db3875 for all five PC profiles, MyNES, MyRaidenII and RunOS. No exceptions. |
| Objective | Reduce C/D test image count and long integration wait. One S40 qualification. |
| Non-goals | No Linux products, RunOS session changes or public forks. |
| Reference Baseline | NXVM 5552db3875 with frozen ten AB trees at 07079726. |
| Candidate Proposal | [Import plan](../proposals/m5-shared-import.md#s35-through-s40). |
| Files And ABI Surface | Six C/D source and test pairs, necessary outer qualification and records. No runtime ABI change expected. |
| Applicable Rules | NXVM reading set, source policy, shared execution, architecture, coding and documentation. Check ownership, isolation and negative coverage. |
| Verification | Compare Git trees and manifests, focused parity, dual-width timing, tools/delivery.cmd full, review and verify pushes. |
| Expected Markers | Same S34 inventory or explained additions, Windows full depth, all receiver hashes match. |
| Asset Needs | Existing authorized Windows fixtures and temp.ini workspace. |
| Reporting Requirements | Eight gates, timing, failures, receipts, cleanup and remote IDs. |
| Stop Conditions | Drift, lost checks, unsafe resource contention, quota or scope conflict. |
| Exit Criteria | Verified Windows delivery, frozen AB trees, clean tree and remote parity. |
| Original Owner Request | Complete S35 through S40 with independent goals and eight reviews per S. Freeze AB, preserve all coverage and RunOS isolation, Windows Large once and push. |
| Similar-Issue Sweep | Check launcher arguments, isolated probes, resource locks and dependencies across all six pairs and consumers. |
