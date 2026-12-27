# M5 T616 Windows temporary workspace

## S1 implementation and evidence

Baseline 43e3a7e86d. The [proposal](../proposals/m5-temp.md) covers all
eight Apps and component packages. P1 92367b5645 admitted the task.
P2 88260e7135 moved the shared coordinator, P3 9e09123659 moved MyNES,
P4 e664aabb50 moved RunOS and P5 df7fc55f9a moved PC consumers. P6
dad22dd63c records the test-only authorization. P7 01aa40bbf1 suspended
T41 for unrestricted integration. P8 1e97d55f46 updated the five test
trees. P9 71770b2c84 pins the revision. All five production tree IDs
still match SoftPC c7660ab136. P10 4cf86ba0ea added file review for
generated graph outputs after a real self-test left 56 files.

The first full attempt run-f218feaf-d8f5-402a-8dd9-6eb63362c3c4
published locally at run-aadd74e6-cec4-4177-9df1-1721d8f65830.
It failed after 276.309 s, including build 52.563, discovery 56.357,
publication 0.569 and testing through worker exit 157.916 s. One of
14 started batches failed the local declaration check. The owner of
the standalone D3D probe at 2ac216e7af must select the SDK C binding
in its compiler command. Strict recompilation and the unchanged
component-header checker passed. No production source change.
The fixed input set changed, invalidating the publication for continuation.
The first two desktop batches finished normally. Preserve their costs
as repeated work. Verified cleanup removed 142 files after all owners
exited. The failed chain remains under archive.

P11 26946afa96 fixed the standalone command. The second attempt
run-7cfa5880-2f0b-4965-9377-59ad0026ed4b published at
run-b90a21c9-45fc-4fd5-ae6c-3a9ef0cfc9c8. Build 12.373 s,
discovery 1.940 s, publication 0.544 s, testing through exit 157.874 s,
total 181.731 s. Two of 19 started batches failed. Nested environment
and publication CMake processes traversed the deliberate junction in
the concurrent cleanup negative. P12 04fd88d7bd restricts nested checks
to the coordinator's leased slot. Replayed those three registered
commands together in isolated slots, including forged path rejection.
All passed. Archived both failed chains, verified original Git blobs
and journal hashes before reverting the failed installs. Removed 165
second-attempt scratch files. Changed tool and CMake inputs invalidated
the second release proof. Neither failed attempt counts as acceptance.

## Windows Large

P12 full run-1b7b4a69-99cf-410c-bf50-ab6c0fdbb412 built both ABIs in
32.624 s. Preparation 4.331, candidates 1.166, preflight 0.006,
inventory reuse 1.733, verification 2.198, local publication 0.535,
checkpoint 0.178 and test work through exit 170.657 s. Wall 213.429 s.
Publication run-e158f339-4a34-4c20-8076-3f6093356e22. After the first
pause and resume, runos.console saw status 5 VP 7 at FFFFFFF0 instead
of Reset. This resembles the [T36 intermittent issue](../../runos/states/TODO.md).
No HRESULT was available. Do not infer a VM fix or a host cause.

Unchanged resume run-b99fd44b-8c5e-4032-8556-a225ebfcbf99 passed, including
the original reset assertion in 4.404 s. Preflight 4.539, discovery
2.249, tests 100.272 and finish 2.643 s, wall 109.705 s. P12 total
323.134 s excluding between-command gaps. No second build or publish.
In owners.json and scratch.jsonl, 101 batches carried 1141 cases
forward. 85 batches ran 397 cases on resume. Four additional x86
negative executions for Lib DAG and KVM naming replaced equivalence
where fixture identity changed. No previous-run verifier credits.
186 accepted batches, 1346 unit, 167 integration, 25 checks, 84
equivalent, total 1622. No skips or outstanding failures. RunOS
covered eight units, 22 integrations and one check.

Reviewed journal hashes and each staged tree through delivery. P13
9ba209d7d2 published 13 PC receivers, P14 182cfc3e60 two MyNES,
P15 5b9a31b5af two MyRaidenII and P16 d5b84bd869 one RunOS preview.
Final push receipt run-0dbb8ef4-b04a-44e5-8c81-f31186d31a24.
P17 b424cb2bc0 restored the RunOS packet. No T41 work in the releases.

## Final cache inspection

Fifteen receipts archived. Reviewed 2288 graph outputs by digest.
Removed 2441 managed files and the Git helper marker, 55248428 bytes
in all. Migrated 6349 legacy test files (60813222 payload bytes)
with a verified SHA-256 inventory under archive/legacy-fixtures.
The retained evidence and T41 tools share the budget. Review evidence
when its baseline is superseded and release T41 tools after use.

Found 42 MyNES files including fresh relative-path output. Reviewed
and removed 2009362 bytes. P18 16852e7f45 sets the machine and
integration working directories on both widths. The first scoped
run run-c7515def-87fe-4d6d-bd1c-6f580a7e8791 stopped at the active
RunOS scope guard after 29.432 s before tests. Suspended RunOS again
during run-e2751923-046a-46ec-ad1e-796bc5b8e96c. Passed 10 batches,
123 actual and one equivalent in 42.273 s including build 6.158 and
tests 22.772. This replaces MyNES test evidence only. No executable
input changed. Observed 36 generated files in graph scratch, none
in Ninja. Removed six prior and 45 final managed files (1949399
bytes final). Both caches remain. Empty current, 2150283027 bytes
retained, 10 GiB limit at gates, no OS quota. Restored T41 packet.

## Eight gates

1. Performance passed for workspace behavior. See Windows Large for
   release wall time and failed-chain costs. No product source or
   guest timing change. One workload per required evidence set, no
   historical rerun. Cache warmth and different failure points make
   speedup comparisons inappropriate.
2. Complexity reviewed below. Added decisions enforce external path,
   link, quota, lease and digest requirements. The publication path
   distinguishes same-volume identity and cross-volume byte transfer.
   Discovery recreates scratch on inventory hits. Cleanup selects
   archived evidence, active outputs and legacy runtime files separately.
   Independent component builds need a default without repository policy.
3. Cohesion passed. Shared temp owns parsing, byte accounting and archive
   lookup. Workspace owns slot lifetime. Product registrations own
   relative-file placement. No change in public production interfaces.
4. Simplicity passed. Production C delta zero. Test tree +152/-62,
   cmake +48/-31, tools +342/-80 through the corrective registration.
   The C probe only moved a binding define to its compiler invocation.
   One policy reader serves Node and CMake. Publication and cleanup
   tests exercise wrong bytes, recovery, rejected paths and active leases.
5. Layers passed. Orchestration reads the policy and calls the existing
   publication hash owner. CMake consumes the resolved directory.
   Standalone tests retain local defaults. No product links to test
   machinery or external checkout. Verified all ten pinned tree IDs.
6. Test ownership passed. See owners.json, scratch.jsonl and final
   receipts above. Tool contracts live under test/tools. Machine and
   integration writers use their own MyNES directories. No changes to
   assertion strength, timing limits, guest inputs or product coverage.
7. Efficiency passed with corrections. Reuse required a matching
   publication and inputs. Counted failed runs separately. Repeated
   only MyNES after the post-run cache inspection changed its registrations.
8. Symmetry passed. Both widths, five component test trees, both product
   staging and rollback paths use the same boundaries. Only user inputs,
   approved archives, final releases and genuine cache state persist.

### Decision inventory

Same lexical scan at 43e3a7e86d and P18. Count base one plus explicit
branch, loop, case, catch, ternary and short circuit tokens outside
quoted literals and whole-line comments. File includes top-level and
inline callback logic. Added or removed units marked with a dash.
This is a script decision proxy, not compiled control flow. Changed
units total 929 to 1031 decisions. Highest named function main unchanged
at 78. Offscreen C function scores unchanged, no function body edits.

| File | Unit and scores |
| --- | --- |
| cmake/BuildEnvironment.cmake | file 10→10 |
| cmake/BuildProducts.cmake | file 44→44, plan_profile 45→45 |
| cmake/Current.cmake | file 2→2, current_file 17→17 |
| cmake/Temp.cmake | file –→3 |
| cmake/nxvm/NxvmProduct.cmake | file 142→142, project_add_ini_boot_case 3→3, project_add_ini_integration_test 2→2, pc_identity_case 1→1, project_add_console_integration_test 3→3 |
| cmake/nxvm/NxvmRepositoryTests.cmake | file 2→2 |
| cmake/nxvm/NxvmTimingTests.cmake | file 8→8 |
| test/app-mypc110/CMakeLists.txt | file 46→46, app_mypc110_test_verify_firmware 1→1 |
| test/app-mypc110/integration/artifact_firmware.cmake | file 10→10 |
| test/app-mypc110/integration/artifact_firmware_negative.cmake | file 3→6 |
| test/app-runos/CMakeLists.txt | file 28→28 |
| test/emulator/CMakeLists.txt | file 7→7 |
| test/ibmpc-product/CMakeLists.txt | file 9→9 |
| test/kvm/CMakeLists.txt | file 11→11 |
| test/lib/CMakeLists.txt | file 13→12, lib_test_reject_dependency 1→1 |
| test/lib/component_dag_forbidden_include_smoke.cmake | file 6→8 |
| test/lib/support/register.cmake | file 1→2 |
| test/nxvm-hardware/CMakeLists.txt | file 4→5 |
| test/nxvm-machine/CMakeLists.txt | file 9→10 |
| test/tools/CMakeLists.txt | file 11→11 |
| test/tools/build_cleanup.js | file 11→14, run 2→2 |
| test/tools/build_environment.cmake | file 32→32 |
| test/tools/coverage.js | file 6→6, isolatedWriters 8→8 |
| test/tools/impact.js | file 4→4 |
| test/tools/publication.js | file 5→7 |
| test/tools/verify_automation.cmake | file 17→17 |
| test/x86-core-soft/CMakeLists.txt | file 10→11 |
| test/x86-debug/CMakeLists.txt | file 5→5 |
| tools/mynes/verify_shared_standalone.cmake | file 24→24 |
| tools/nxvm/verification_audit.js | underBuild 3→3 |
| tools/runos/firmware.cmake | file 10→10 |
| tools/runos/network.cmake | file 4→4 |
| tools/shared/baseline.js | file 1→2, selectBase 26→26, recordPush 14→14, recordPublication 4→4, pendingOutputs 16→16 |
| tools/shared/candidates.js | candidates 17→17 |
| tools/shared/clear_build.js | file 5→5, checkDirectories 8→8, inspect 17→17, clearBuild 32→40 |
| tools/shared/entry.js | file 2→2, checkpoint 1→1, prior 5→5, recover 3→3, main 78→78, start 15→15 |
| tools/shared/headless_run.cmake | file 11→11 |
| tools/shared/owners.js | file 1→1, equivalence 18→22, graphScratch –→4 |
| tools/shared/publication.js | file 1→1, sameFile 2→–, rollback 11→13, publish 14→13, identity –→2, install –→4, backup –→4 |
| tools/shared/qualification.js | file 4→4, discoverTree 6→6, discover 47→50, batch 3→3, verifierProofs 11→11, prove 10→10 |
| tools/shared/temp.js | file –→8, parse –→7, directory –→3, checkCache –→4, usage –→5, check –→2, prepare –→4, evidence –→4, retain –→6, spent –→4, graphs –→10, finish –→14 |
| tools/shared/train_core_pgo.cmake | file 36→38 |
| tools/shared/workload.js | file 2→2 |
| tools/shared/workspace.js | file 1→1 |
| test/app-mynes/integration/CMakeLists.txt | file 3→3 |
| test/app-mynes/machine/CMakeLists.txt | file 1→1 |

## S1 closure

T616 closed after the scoped correction. T41 remains independent.

### M5 T616 S1 Windows workspace migration

Identifier Mode: New after T615 S1. Owner requests the
[budgeted workspace](../proposals/m5-temp.md) across products.
Baseline 43e3a7e86d. P1 admission, Shared path policy and qualification,
Shared owns the cache, temporary paths, public test consumers and tools.
NXVM owns PC configuration, MyPC110 fixtures, audit and status. MyNES
owns standalone verification. MyRaidenII uses the shared path checks.
runos owns firmware, network and disk test routing only. Validate common
configuration and both ABIs, then affected products and release recovery.
Follow the guide, execution, coding,
architecture and documentation rules. Cover Node, CMake, launcher paths,
handoff and cleanup. No guest ABI or media writes.
Owner extends S1 after P5 to the temporary locations in the five frozen
test trees, their manifests and pin only. Retain standalone defaults.
Suspend RunOS T41 before unrestricted full Windows delivery, then restore
its packet and work. Check all App releases, integrations, cache purity
and eight review areas.
Preserve concurrent T41 work. Use the configured 10 GiB root with
verified evidence transfer and release recovery. Stop on unsafe links,
lost ownership, an active producer, insufficient space or policy failure.
Check real configuration, cleanup, publication and impact contracts,
document migration counts, performance, quality and any outstanding gates.

Migration evidence at P1 plus working changes. The coordinator archived
176637 files (4743922674 bytes) in 14 checked ZIPs (1754367459 bytes)
with a local migration index. Verified the original file digests before
retiring source copies. The baseline resolver verified 665aafa188 after
transfer. Preserve the tool and acceptance indexes for reuse and retain
the T41 tools until RunOS resumes and releases them. Only the two cache
directories remain directly under build. No guest disk moved.

Focused Windows runs, separate from release acceptance.

| Component | Run | x86 | x64 | Wall seconds |
| --- | --- | ---: | ---: | ---: |
| nxvm-machine | run-f004adf0-fd58-4f5f-87f0-fbd638e48231 | 10 | 14 | 38.702 |
| x86-core-base | run-eb85b184-4469-4d46-918b-21e5c219889a | 13 | 17 | 11.353 |

Both receipts are archived. The second reused inventory. A separate nested
CTest contract checked fresh discovery through a private slot. Configuration,
publication recovery, selection, ownership, cleanup and handoff fixtures
passed.
