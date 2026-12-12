# T594 S55 tooling migration evidence

This record preserves the chronological experiments below, including failures
and intermediate pending items. Later qualification supersedes earlier counts;
an intermediate paragraph is not current task status. The active packet owns
acceptance. Delivery is one coordinated batch of target-scoped P commits, not
one mixed-target commit. Publication uses direct copy, as explicitly requested.

The [complete disposition table](t594-s55-script-dispositions.tsv) covers all
207 baseline script paths, all 21 resulting JS implementations/helpers/tests,
the retired native Bochx validator, and the verified CMake cache helper. Columns identify the old and current
entry, disposition, reason, callers and validation. The retained CMake caller
index includes textual references; four CPU checks additionally resolve the
`foreach(check)` registrations in `test/x86-core/CMakeLists.txt`.

The final language inventory is 175 standalone CMake files, one CMD entry and
21 JS files. CMakeLists registration/configuration files were also inspected as
callers. No extant tracked Python, PowerShell, SH, BAT, VBS, Perl, Ruby, Lua or
AWK scripts, shebang entries or executable-mode Git entries remain. There are
no tracked CI YAML workflows. Historical evidence citations are preserved.

Read-only reference review used win16style commit `4b879c08`, specifically
`docs/proposals/headless-run-and-theme-tools.md`, its S1/S2 acceptance in
`docs/states/CURRENT.md`, and `tools/headless_run.cmake`. The pinned v2.0.0
identity and local verified-cache boundary are retained. Its publication
transaction is deliberately excluded by the owner's later direct-copy
instruction. No build/test entry invokes the sibling repository or depends
on its working files. Owner-supplied media remain explicit existing inputs.
The existing `tools/build.cmd` and `cmake/BuildProducts.cmake` continue to own
the fixed build route; no competing build entry or template was introduced.

The native `tools/shared/core_pgo_workload.c` remains the actual GCC-instrumented
workload. The firmware assembler remains product-native code. The two new
private diagnostic fixtures retain Win32 observations not exposed by JS or
headless-run; their capabilities and native comparisons are recorded below.
They are neither alternate product implementations nor published tools.

Baseline cb1d0d4b6. The first migrated entry is `tools/nxvm/VerifyFacadeOwnership.ps1` -> `cmake/nxvm/verify_facade_ownership.cmake`; its sole active registration is `cmake/nxvm/NxvmProduct.cmake` target `verify-facade-ownership`. CMake is sufficient for this fixed static check. It scans all source C files and preserves word-boundary matching and the eleven forbidden groups.

Both old and new checks passed on the current source. On an isolated synthetic source tree, both rejected each of eleven representative forbidden forms and accepted four boundary/clean forms. The real x64 Release build target reconfigured and ran the new gate successfully. These focused results do not qualify the remaining migration or the complete repository test suite. Scratch `build/t594-s55/facade` is task-owned and retained until cleanup through the repository procedure.

The full script and caller inventory, disposal decisions, supervision, all product gates, artifact hashes and final delivery remain outstanding.

The executor-closure static gate now uses `cmake/nxvm/verify_executor_closure.cmake`, registered by `verify-executor-closure` in `cmake/nxvm/NxvmProduct.cmake`; the old PowerShell entry is retired. It retains case-insensitive checks and the allowed Core source paths. Old and new gates passed on current source and agreed on eight isolated source cases plus a duplicate-header case. The x64 Release build target reconfigured and ran the new gate. The dedicated `build/t594-s55/executor` fixture remains task-owned pending final cleanup.

The product-session static gate now uses `cmake/nxvm/verify_product_session_manager.cmake` via `verify-product-session-manager`; its old PowerShell entry is retired. Both versions passed on current source and agreed on seven isolated vocabulary/case cases and one obsolete-file case. The x64 Release build target reconfigured and ran the new gate. Its task-owned fixture is `build/t594-s55/session`, pending final cleanup.

The live-machine authority static gate now uses `cmake/nxvm/verify_live_machine_authority.cmake` via `verify-live-machine-authority`; its PowerShell predecessor is retired. Old and new gates passed on the current tree and agreed on nine isolated declaration, case, array and non-match examples. The x64 Release target reconfigured and passed. Its task-owned fixture `build/t594-s55/live` remains pending final cleanup.

The C-facade header gate now uses `cmake/nxvm/verify_c_facade_headers.cmake` via `verify-c-facade-headers`, replacing its PowerShell entry. Old and new checks passed on the current tree and agreed on five inclusion/case/comment examples and excluded-directory examples. The x64 Release target reconfigured and passed. The task-owned `build/t594-s55/headers` fixture remains pending cleanup.

The session-readiness inventory gate now uses `cmake/nxvm/verify_session_readiness.cmake` via `verify-session-readiness`; its PowerShell predecessor is retired. Old and new outputs matched the seven current mutable declarations, and both agreed on seven isolated classified, const, unclassified, stale and invalid-inventory examples. The x64 Release build target passed. Task-owned fixture `build/t594-s55/readiness` awaits cleanup.

The public raw-borrow and interface gate now uses `cmake/nxvm/verify_public_raw_borrow_closure.cmake` via `verify-public-raw-borrow-closure`; the PowerShell predecessor is retired. CMake expands opaque type rules individually to preserve matching typedef names without regex backreferences. Both versions passed on current sources and agreed on ten isolated forbidden/allowed cases; the x64 Release target passed. Task-owned fixture `build/t594-s55/raw-borrow` awaits cleanup.

Added `tools/shared/headless_run.cmake` as an explicit offline installation and verified lookup for headless-run v2.0.0 x64, SHA-256 `e3758a557a20fcfce2d7555f624ba76c4e233eaac059212235c875ce23d5d0d8`. An independently hash-checked owner-local offline copy populated the ignored repository tool cache; an intentionally bad file was rejected and the cached valid file passed. Ordinary lookup does not download. This only establishes tool identity and cache behavior: no runner has been switched, and raw argument, stream, working-directory, exit and three process-tree cleanup tests remain required. Task fixture `build/t594-s55/headless` awaits cleanup.

The verified headless-run cache passed an isolated real-process test of empty/space/quote/trailing-backslash/Unicode arguments, cwd, stdin/stdout/stderr, child exit 77, timeout 124, descendant cleanup after direct child exit, and descendant cleanup after supervisor termination. The first timeout run exposed a test-fixture bug (the waiting child exited early); after correcting the fixture, all cases passed. `test/tools/headless_run_behavior.js` retains the asynchronous process-tree test, with opt-in CTest registration `REPOSITORY_ENABLE_HEADLESS_RUN_TESTS`; JS is needed for exact argument arrays, independent process handles and asynchronous supervision. The ordinary build does not install or download headless-run. Existing aggregate runner has not yet been switched.
The opt-in `repository.headless-run-behavior` CTest was configured and passed on x64 Release (1/1, 2.94 s). The initial stdin test also exposed a fixture control-flow bug; after correction the stdin case passed along with the other cases. Both fixture errors occurred before any production runner change.

The aggregate test chain now uses `cmake/nxvm/run_test_aggregate.cmake` with verified headless-run. Both `run-unit-tests` and `run-integration-tests` retain their existing labels, parallelism, deadlines and dependencies; `verify-unit-aggregate` runs the retained JS tree-behavior test via CMake. The four old PowerShell entries (`RunTestAggregate`, `Invoke-NxvmBoundedProcess`, `VerifyTestAggregate`, `TestBoundedProcessChild`) have no remaining live callers and were retired. In an isolated path containing spaces, the new aggregate passed the selected unit case, rejected a failing integration case (CTest exit 8), and reported its one-second deadline. The real x64 `verify-unit-aggregate` build target passed. Full suite and both architecture qualification remain outstanding.

On 2026-12-11 the owner explicitly removed the publication transaction and recovery requirement and directed direct-copy publication. Existing cmake/PublishProduct.cmake remains the publication owner; no transactional deployment is planned.

Shared documentation governance now uses `tools/shared/verify_documentation_governance.cmake`; the old PowerShell entry is retired and both shared normative instructions and the NXVM build target use CMake. Both versions passed for NXVM, MyNES and MyRaidenII; isolated clean, unordered queue, missing link, missing required file and private-rule cases agreed. Initial unquoted PowerShell invocation split CMake `-D` arguments and failed; quoted whole arguments passed. The x64 build target passed. The task fixture `build/t594-s55/governance` awaits cleanup.

The fixed M1 DOS probe generator is now `tools/nxvm/new_dos_probe.js` via `generate-m1-probe`; the PowerShell predecessor is retired. JS is necessary for deterministic binary NUL/byte emission. Before migration the old baseline COM and JSON were frozen (SHA-256 `c7564dde5d4bff0fb02a276d33f5134bdcc35ae32bdd2cf3c044f28cf0531112` and `568341fd8d2504c240dea1a490aa3551e9ab8180816a863f4c02d837a96846b5`). New baseline and three boundary/quoted cases match both old files byte for byte; an independent PowerShell reader verified instruction fields, marker and manifest hash, and four invalid inputs were rejected. The x64 `generate-m1-probe` target passed. Scratch `build/t594-s55/dos-probe` awaits cleanup.

Retired `tools/nxvm/Verify-Model339CallbackClockLedger.ps1`: the tracked current build, CI, tests and current operating documentation contain no caller; its remaining mentions are historical evidence. A direct run against current sources fails at the VADP cadence because the current valid expression crosses a line boundary, which the script's line-only pattern cannot match. This is not reported as a production failure or a replacement for current Board timing tests. The historical evidence remains unchanged.

Retired `docs/nxvm/etc/evidence/t561-s2/inventory.py`: its own historical review explicitly states that it checks the pre-split frozen baseline, stops matching after extraction, and is reproducible through Git rather than a permanent gate. There is no current caller. The frozen Git history and the generated inventory evidence are retained; the historical review is not rewritten as a current instruction.

Removed the former PowerShell-availability guard around the eight migrated CMake verification targets; the still-unmigrated dependency-DAG target remains guarded. In the existing x64 Release graph, configured `POWERSHELL_EXECUTABLE=OFF`, executed all eight CMake targets successfully, and restored the original cached PowerShell path afterward. This verifies only those targets, not an entire PowerShell-free project build.

Dependency-DAG source checking now uses `cmake/nxvm/verify_dependency_dag.cmake`; its PowerShell predecessor is retired and the existing negative fixture invokes the CMake gate. Both versions passed on current sources; the original and migrated negative fixture rejected both forbidden edges, and six additional isolated allowed/forbidden/unknown/comment cases agreed. The real x64 Release target passed. `build/t594-s55/dag-cases` is task-owned scratch pending cleanup.

MyNES independent Shared-package verification now uses `tools/mynes/verify_shared_standalone.cmake`; its PowerShell predecessor is retired. The only current caller is the manual tool guide. The CMake entry retains four configure/build passes, compiler-width and compile-command checks, serial CTest selections and JUnit output; it refuses an already-existing output directory to preserve user files. Invalid architecture and output collision were rejected. Both x64 and x86 passed lib and emulator builds, 76 Lib tests, one types-layout selftest, and 23 Emulator tests. Logs and JUnit are in task-owned `build/t594-s55/standalone-x64` and `standalone-x86`, pending cleanup. No real-game, RDP or hardware claim follows.

The manual later-CPU timing manifest checks now share `tools/nxvm/verify_later_cpu_timing_manifest.js`; invoke it with `80286` or `80386DX` and an optional manifest path. JS is required because the 80386 manifest selectors use negative lookahead, unsupported by CMake's regex engine. The retired PowerShell entries have no current build/CI callers. Both actual manifests produce exactly the old summary counts; ten synthetic schema, missing-field, duplicate, base-count and context-count negatives were rejected by both old and new checks. Original historical tracker references remain historical. Task-owned `build/t594-s55/timing-manifest` awaits cleanup.

The existing CPU catalog generator was frozen twice at SHA-256 `47c3ed04b94661a68015f01aad3c866b6c3f54dcd8732f72f5c7fdd3145ae789` (4,906 records). A draft JS expansion in task scratch generates the same multiset of lines and byte length, but its SHA-256 is `0080ff22321bbcc4dfb3679840f79ce080379433662217e3e0d27ce4095c4e41`: context records are ordered differently because the original enumerates PowerShell hash-table values. The byte-equivalence gate is therefore not met; no existing manifest contract, exporter or consumer has been switched or retired. This draft is diagnostic only and needs exact-order resolution, negative tests and independent readback before adoption.

A full key-indexed comparison of the old and draft canonical JSON exposed an additional existing behavior: all 1,053 derived 8088 records have an empty status in the PowerShell output when `status_overrides` is absent. PowerShell wraps the missing value in an array and the empty match selects an empty override. The first JS draft inherited parent status instead, so all 1,053 records differed. A scratch-only compatibility adjustment then made all 4,906 complete records equal by key; generated catalog byte order still differs. This observation is not yet a diagnosed product defect, and no behavior or check was changed. The old exporter and consumer remain active pending an explicit disposition, exact output comparison and receiving tests.

The repository build-environment test now uses `test/tools/build_environment.cmake` and is registered independently of PowerShell. The wrapper creates and checks its own fresh scratch path, runs the inner test, checks for links and resolved location, then removes only that owned scratch. The old x64 PowerShell test passed as a control; the CMake test passed separately on x64 and x86, including disabled/enabled cache routing, unchanged incremental build and two invocation-local cache hits. The registered x64 CTest passed (1/1). The broader cleanup tool remains unchanged pending an equivalent reparse-point-safe implementation.

The shared JS timing-manifest checker now also handles 80186, including its `L2:midpoint` and per-key status overrides; `Verify-80186TimingManifest.ps1` is retired. Old and new actual summaries agree (279 base, 248 contexts, 89 combinations); six malformed schema/field/duplicate/count/status cases were rejected by both. The previously migrated 80286 and 80386DX manifests were rerun successfully. The full canonical catalog generator remains unchanged due to the separately recorded ordering and derived-status issues.

The common JS timing-manifest checker now also handles 8086 and its context and combination tier counts, per-group counts, statuses and required metadata. It replaces the manual `Verify-8086TimingManifest.ps1` entry. The three summary lines matched the old output exactly, covering 246 base keys, 406 contexts and 401 combinations. Both implementations rejected five altered manifests with invalid context tier counts, group counts, defaults, template metadata or status. All four supported profiles passed with the repository manifests. One negative-fixture setup attempted to assign absent JSON properties and was corrected and rerun before retiring the old entry.

The repository LF gate caught mixed line endings left by earlier Windows writes. The affected S55 files were normalized, and the standalone LF gate and git diff --check passed. Both Release trees passed the combined rebuild of nine ownership/governance gates, the aggregate supervisor selftest and DOS probe generation. Focused CTest passed line endings and build environment on both widths, plus the opt-in headless-run test and existing direct-copy publication test on x64. These results cover the migrated targets, with full units and integrations still outstanding.

The shared timing-manifest JS also replaces the manual 80286 and 80386DX task-partition PowerShell checks. All four partition markers matched exactly for the repository manifests (771 and 1,413 canonical keys). Both implementations rejected altered base counts, duplicate keys and context counts for both CPUs. The four manifest verification modes also passed. Historical audit citations retain their original command names.

Core PGO training was ported to CMake using Windows argument parsing and a fixed two-object build. Both fresh Release trees generated the same two expected counter names and sizes as Python. GCC 16.1 gcov-dump read every counter. Differences were confined to compilation stamps and four IOR value lines per file on both widths. Repeating the original Python command on x64 produced the same pattern of differences and different SHA-256 values for both counters. Invalid tree/destination, existing destination and profile-enabled tree tests were rejected. Locally staged counters and profiles are outside the release directory. The SHA-256 inventory of all 16 formally released executables was unchanged after these tests.
Both GCC widths then rebuilt the original timing and memory objects and their libraries using the CMake-produced profiles, with strict missing-profile and coverage-mismatch checks enabled. GCC itself remains the binary producer; only the driving script changed. The Python entry and its manual invocations were retired after those checks.

## Verified script dispositions

| Old entry | Current entry | Caller | Reason and verification |
| --- | --- | --- | --- |
| `Verify-80186DecoderLedger.ps1` | `verify_80186_decoder_ledger.js` | Manual 80186 audit; `repository.decoder-80186-ledger` contract fixture | JS axis/regex/byte-mask audit. All 279 opcode/ModR/M/kind recipes match; five output markers and 17 positive/negative cases agree with the old entry. |
| `Verify-80286DecoderLedger.ps1` | `verify_protected_decoder_ledger.js 80286` | Manual 80286 reconciliation contract; `repository.decoder-protected-ledger` | JS structured context/recipe/escaped-mask audit. All 286 complete recipes, three markers and sixteen positive/negative cases agree. |
| `Verify-80386DecoderLedger.ps1` | `verify_protected_decoder_ledger.js 80386DX` | CPU timing index and 80386 reconciliation contract; `repository.decoder-protected-ledger` | Same JS audit owner with profile-specific rules. All 451 complete recipes, four markers and thirteen positive/negative cases agree. |
| `Verify-CpuTimingManifestContract.ps1` | `cpu_timing_manifest.js` | Manifest-result contract; catalog generation; `repository.cpu-timing-manifest` | Structured profile joins and lookahead require JS. All 4,906 complete records and sixteen input cases agree. |
| `Export-CpuTimingManifestCatalog.ps1` | `cpu_timing_manifest.js --catalog` | CMake `cpu-timing-manifest-catalog`; five native consumers | Consolidated generator, stable key ordering; exact row bytes preserved. Both widths rebuilt and all 9,812 native result records agree by key. |
| `Measure-Performance.ps1` | `tools/mynes/measure_performance.js` | MyNES tooling guide; explicit diagnostic invocation | JS owns selected matrix, paired CSV and digest evidence. A native diagnostic fixture preserves pre-execution affinity and completed process CPU time; headless-run owns deadlines. Eight synthetic comparison cases and both native workload matrices passed. |
| `test/app-myob300/integration/desktop_probe.py` | `desktop_probe.js` and `myob300-desktop-native` diagnostic | NXVM tooling guide; explicit private-desktop observation | JS owns staging, hashes, PNG and observation plan; native fixture preserves owned Win32 desktop/Console/GDI behavior. Dual-width baseline, checkpoint, Enter endpoint, runtime/preflight negatives and input preservation compared. |
| `test/app-myob300/integration/host_samples.py` | `desktop_native.c` optional `sample` operation | JS desktop observer's `--sample-rip` | Native thread selection/context observation belongs to the same owned-child fixture. x64 sampling and resume/exit passed; no context writes or arbitrary PID input. |
| `VerifyFacadeOwnership.ps1` | `verify_facade_ownership.cmake` | `verify-facade-ownership` | Fixed source gate. Current tree and 15 comparison cases passed. |
| `VerifyExecutorClosure.ps1` | `verify_executor_closure.cmake` | `verify-executor-closure` | Fixed source gate. Current tree and nine comparison cases passed. |
| `VerifyProductSessionManager.ps1` | `verify_product_session_manager.cmake` | `verify-product-session-manager` | Fixed source gate. Current tree and eight comparison cases passed. |
| `VerifyLiveMachineAuthority.ps1` | `verify_live_machine_authority.cmake` | `verify-live-machine-authority` | Fixed source gate. Current tree and nine comparison cases passed. |
| `Verify-CFacadeHeaders.ps1` | `verify_c_facade_headers.cmake` | `verify-c-facade-headers` | Fixed header scan. Current tree and synthetic inclusion/exclusion cases passed. |
| `VerifySessionReadiness.ps1` | `verify_session_readiness.cmake` | `verify-session-readiness` | Fixed vocabulary inventory. Seven declarations matched and seven comparisons passed. |
| `VerifyPublicRawBorrowClosure.ps1` | `verify_public_raw_borrow_closure.cmake` | `verify-public-raw-borrow-closure` | Fixed interface gate. Current tree and ten comparison cases passed. |
| `Verify-DependencyDag.ps1` | `verify_dependency_dag.cmake` | `verify-dependency-dag` and its negative test | Fixed graph gate. Product targets and preserved negative suite passed. |
| `RunTestAggregate.ps1` | `run_test_aggregate.cmake` | `run-unit-tests`, `run-integration-tests` | Fixed CTest selection, timeout and parallelism. Focused pass, failing test, and deadline passed. |
| `Invoke-NxvmBoundedProcess.ps1` | Verified headless-run 2.0.0 | `run_test_aggregate.cmake` | Process-tree supervision. Raw invocation and three cleanup scenarios passed. |
| `VerifyTestAggregate.ps1` | `verify_test_aggregate.cmake` | `verify-unit-aggregate` | CMake arranges the selftest. Both width targets passed. |
| `TestBoundedProcessChild.ps1` | `headless_run_behavior.js` | Aggregate selftest and opt-in CTest | Asynchronous process handles and exact argument arrays. Supervisor behavior passed. |
| `Verify-DocumentationGovernance.ps1` | `verify_documentation_governance.cmake` | NXVM build target and shared documented procedure | Fixed documentation gate. Three products and five comparisons passed. |
| `New-DosProbe.ps1` | `new_dos_probe.js` | `generate-m1-probe` and probe template guide | Binary emission. Eight files byte-identical, independent readback and four negative cases passed. |
| `Verify-Model339CallbackClockLedger.ps1` | Retired | Historical evidence | No live caller. Manual run identified an obsolete line-only pattern. |
| `t561-s2/inventory.py` | Retired | Historical evidence | Baseline-only evidence generator with no live caller. Git retains the historical implementation. |
| `verify_80286_unallocated_publishers.cmake` | Retired | Historical evidence only; no build/test/manual live caller | Final caller sweep confirmed the T593 S2 record of this unregistered obsolete gate. Direct invocation still fails on a removed timing lookup anchor. Current CPU tests and source manifest remain the qualification owner. |
| `Verify-SharedStandalone.ps1` | `verify_shared_standalone.cmake` | MyNES manual verification | Fixed build and test matrix. 100 tests per width, collision and architecture rejection passed. |
| `build_environment.ps1` | `build_environment.cmake` | `repository.build-environment` | Fixed configuration and cache checks. Both widths passed. |
| `Verify-8086TimingManifest.ps1` | `verify_later_cpu_timing_manifest.js 8086` | Manual timing audit | Shared manifest expansion and advanced regex selectors. Exact current output and five negative comparisons. |
| `Verify-80186TimingManifest.ps1` | `verify_later_cpu_timing_manifest.js 80186` | Manual timing audit | Shared manifest expansion and advanced regex selectors. Exact current output and six negative comparisons. |
| `Verify-80286TimingManifest.ps1` | `verify_later_cpu_timing_manifest.js 80286` | Manual timing audit | Shared manifest expansion and advanced regex selectors. Exact current output and five negative comparisons. |
| `Verify-80386TimingManifest.ps1` | `verify_later_cpu_timing_manifest.js 80386DX` | Manual timing audit | JS regex supports negative lookahead. Exact current output and five negative comparisons. |
| `Verify-8086DecoderLedger.ps1` | `verify_8086_decoder_ledger.js` | NXVM CTest | Shared structured evidence readers. Exact 1,053-key and XLAT markers, plus three negative comparisons. |
| `Verify-8086TimingResults.ps1` | `verify_cpu_timing_results.js 8086` | NXVM CTest | Structured provenance and input masks. Exact 1,053-key marker and three negative comparisons. |
| `Verify-8088TimingResults.ps1` | `verify_cpu_timing_results.js 8088` | NXVM CTest | Paired 8086/8088 result and transfer calculations. Exact 1,053-key marker and three negative comparisons. |
| `Verify-80186TimingResults.ps1` | `verify_cpu_timing_results.js 80186` | Manual CPU audit | Exact 616-key marker and three negative comparisons. |
| `Verify-80286TimingResults.ps1` | `verify_cpu_timing_results.js 80286` | Manual CPU audit | Exact 771-key marker and three negative comparisons. |
| `Verify-CpuTimingResults.ps1` | `verify_cpu_timing_results.js all` | Manual cross-profile audit | Retains CPU and MCP checks. Exact 1,413-key 80386DX marker and three negative comparisons. |
| `Verify-80286TaskPartition.ps1` | `verify_later_cpu_timing_manifest.js --partition 80286` | Manual ownership audit | Reuses manifest expansion. Exact markers for 771 keys and three negative comparisons. |
| `Verify-80386TaskPartition.ps1` | `verify_later_cpu_timing_manifest.js --partition 80386DX` | Manual ownership audit | Reuses manifest expansion and advanced regex selectors. Exact markers for 1,413 keys and three negative comparisons. |
| `Verify-RomInventory.ps1` | `verify_rom_inventory.js` | MyRaidenII manual tool and startup wrapper | Bounded ZIP parsing and binary member digests. Old and new verifiers agreed on 18 synthetic cases. |
| `rom_inventory_smoke.ps1` | `rom_inventory_smoke.js` | MyRaidenII CTest | Binary fixture headers with malformed lengths and duplicates. All 18 cases passed on x64 and x86. |
| `Invoke-SelectedSetStartupProbe.ps1` | `selected_set_startup_probe.js` | MyRaidenII manual probe and receiving guide | Exact arguments, verified input snapshot and visible observation. All three synthetic native modes passed. |
| `prepare_ob300_disk.py` | `prepare_ob300_disk.js` | MyOB300 asset guide | ZIP metadata and FAT16 binary layout. Image byte comparison, independent readback and negative fixtures passed. |
| `bochx_manifest_check.c` | `bochx_manifest_check.cmake` | Optional research guide | Fixed local text and signature checks. Seven old/new comparison cases agreed. |
| `Clear-Build.ps1` | `clear_build.js` | Execution guide and cleanup contract | Structured preflight, exact hashes and Windows reparse attributes. Old and new contracts passed. |
| `build_cleanup.ps1` | `build_cleanup.js` | Repository CTest | Tests the real cleanup entry with ordinary files, junctions and reviewed digests. Passed on both widths. |
| `train_core_pgo.py` | `train_core_pgo.cmake` | Core PGO build guide | Fixed training recipe with Windows argument parsing. Both widths generated and used new profiles. GCC readback found the same categories of nondeterministic fields as a repeat legacy run. |
| PC `deploy_artifact.cmake` and MyNES link-time copy | `PublishProduct.cmake` | Explicit `publish-<app>` targets, including `tools/build.cmd` | Single direct copy with input PE-width verification and output SHA-256. Both widths passed in temporary destinations. |
| `verify_current_artifact_target.cmake` | Same CMake gate, repaired | `verify-current-specialized-gates` | The baseline gate searched for a hard-coded target although the baseline source already derived it from version.h. It now checks version/header/graph agreement and the current declaration. Real positive plus wrong-version, duplicate-target and removed-declaration negatives passed. |

## Aggregate qualification and existing releases

| Route | x64 | x86 |
| --- | --- | --- |
| Unit | 717 passed, 123.81 s | 716 passed, 167.07 s |
| Integration | 48 passed, 162.52 s | 48 passed, 176.67 s |

There were zero failures or reported skips in the 1,529 registered runs. The opt-in supervisor case accounts for the additional x64 unit. The final x64 reconfigure and focused rerun of the unconditional DAG registration, line endings, direct-copy publication and headless-run behavior passed (4/4). The new PGO trainer also rejected a destination that routed outside its selected tree through a junction. Both task-owned diagnostic PGO trees were removed; the normal build and tool caches were preserved.

The first full regression pass invoked the pre-existing PC link-time deployment hook. It overwrote two NXVM EXEs with the exact newly built bytes. Both overwritten digests were matched to their task-built files before restoring the verified baseline blobs. The old PC hook and the redundant MyNES copy were then removed. The PC identity test now receives the newly built counterpart directly and still makes its own isolated copy; console integration retains the deployed executable beside its owner INI. Explicit publication validates PE width then calls the normal direct-copy script. No transaction or journal was added.

The first focused rerun used stale CTest registration data and omitted the architecture argument. After regenerating both build trees, all eight focused cases passed, including both widths of the temporary direct-copy contract and the PC executable/INI identity smoke. Both widths also rebuilt the default NXVM, MyPC110 and MyNES binaries and passed the artifact-root and INI-boundary gates. The full aggregate figures above precede this publication correction.

Before/after SHA-256 of the existing release files after correcting the build route and rerunning focused tests:

| Release path | SHA-256 |
| --- | --- |
| `assets/my5160/my5160_0_5_0594_x64.exe` | `127365fd61c32186682196c6cb1e12a7b8cb469edea83edd6b898ba85b27fcef` |
| `assets/my5160/my5160_0_5_0594_x86.exe` | `ecc5d8ab9c69237febf444889ea4a45cc6554da3348230e82a1f452c6db83f58` |
| `assets/my5170/my5170_0_5_0594_x64.exe` | `f41d2fddc202a820751bccb85f9f0a1596f1892412c9d0e32ec1e665a691fac7` |
| `assets/my5170/my5170_0_5_0594_x86.exe` | `12ce31ed5ba5ead41fd393df15e53b51255e90bffc77c55d5ae9afeedf162349` |
| `assets/mydeskpro386/mydeskpro386_0_5_0594_x64.exe` | `9ad7daab2838fd9ebe2224c1c1315da9edc1bbf6c8ba96f1cf6ec661c09d6103` |
| `assets/mydeskpro386/mydeskpro386_0_5_0594_x86.exe` | `0747787a8701f0d222edf236b80a6894fe3ce99e2a4cd3b848dc8d75cee03f03` |
| `assets/mynes/mynes_0_0_0044_x64.exe` | `d003a27976165ee6e88b0fe0edcdaa517a762c85a6505784178d6e14edc09a96` |
| `assets/mynes/mynes_0_0_0044_x86.exe` | `3ac9aca28eeb571945034244c816d438f63211d0f2b6e6ec003dbb3e54187ada` |
| `assets/myob300/myob300_0_5_0594_x64.exe` | `a1a2dfc29c1406d3918a3da918311b05192ec684fd0fa5cf1fb722cdb816c10f` |
| `assets/myob300/myob300_0_5_0594_x86.exe` | `b07041106cbef19e5b261c2696a236746a249316b1339dddd53d2930e4422766` |
| `assets/mypc110/mypc110_x64.exe` | `246f5f32a51c53339866e0f955e61b72803fbf9282ec23d28f98a97e42c990fc` |
| `assets/mypc110/mypc110_x86.exe` | `4623f23cf57f9a3a1955ddbf39d648b02c2ec0409892d85681f188c4201a13be` |
| `assets/myraidenii/myraidenii_0_0_0007_x64.exe` | `5052a341f6f79881da8a69c5b91b19fa629f8dd0a13eb753cdd5ba0d753fa4d4` |
| `assets/myraidenii/myraidenii_0_0_0007_x86.exe` | `a50896286cd5f9df0661528b32f981b2cfb6b8739f3a41161e9b231f23c3beb2` |
| `assets/nxvm/nxvm_0_5_0594_x64.exe` | `c6822ee1d7aba0ef5e0db1fa1db5ae8988f4355219ef98e4a79050234b29229e` |
| `assets/nxvm/nxvm_0_5_0594_x86.exe` | `be77ec35d38dfd4977bbeee82303666d9f645046f0921323acce5f9c758926b4` |


## Acceptance checkpoint before final regression

At this chronological checkpoint the known Python and PowerShell entries had
been migrated; the final audit, regression, cleanup and delivery remained.
The final qualification section below records their subsequent disposition.

The opt-in Bochx manifest validator is now a standalone CMake entry. The legacy native executable and seven synthetic cases established the success marker and invalid/duplicate/missing/budget/file failure messages. Both implementations agreed on all seven cases. The optional build target had only a manual research-guide caller. No external Bochs checkout or patch was used. The PGO workload remains native because GCC instruments and executes the actual compiled workload.

The post-publication full pass caught a stale x86-nxvm corpus manifest row and two MyPC110 tests that expected an implicit formal deployment. The manifest now matches the updated CMake corpus. The PC110 tests use the actual publisher with task-local destinations and retain both digest equality and the wrong-firmware rejection. A parallel x86 run used stale CTest registration during this change and deleted its old release copy. The baseline blob was checked against the initial digest and recreated exclusively. Test deployment now resolves under the build tree, rejects an already occupied output, and removes only its own copy. The x86 path additionally exposed CMake 4.4 quoted CTest names. The route checker now accepts quoted and bracket-quoted registrations and counted 417 component tests in each tree. The tool cache was added to the cleanup exclusion and verified by the cleanup contract.

The MyOB300 DOS disk restoration command now uses JS for ZIP metadata and FAT16 binary assembly. A synthetic stored/DEFLATE archive produced byte-identical 16,515,072-byte legacy and new images (SHA-256 `04c1e47d0106e202276a6d2080378ac2f9921928b55889fc915e6ae2c6da24a9`). Independent readback checked partition and BPB geometry, both FAT copies, directories, cluster chains and every ZIP member payload. Five malformed archive cases and an occupied output were rejected. The documented input is stored/DEFLATE ZIP; other compression and ZIP64 are outside the replacement route. No external owner backup was read. The MyOB300 asset guide and tool index now call the JS entry.

MyRaidenII ROM inventory now uses the shared bounded ZIP reader, structured manifest validation and both reviewed member digests. The manual command and startup wrapper use the JS entry. The original 18-case PowerShell fixture was run against each verifier and agreed on every success and failure. The migrated JS CTest fixture reconstructs those same 18 cases, including duplicate names and a declared length that contradicts decompressed bytes. Actual owner ROM execution was not part of these synthetic checks.

The selected-set startup wrapper now stages the verified in-memory snapshot, forwards an exact argument array and uses the verified supervisor for the bounded probe and Console smoke. Visible product observation still launches the product directly. A native synthetic target passed all three routes, including a scratch path with spaces, twelve ordered image arguments, the control and instruction-budget flags, the staged INI, and generated-directory cleanup. Owner-ROM execution was unrun.

After publication and test-route repairs, the full aggregate CTest pass completed on both widths. x64 passed 717 unit tests in 138.16 s and 48 integration tests in 157.78 s. x86 passed 716 unit tests in 165.34 s and 48 integration tests in 164.16 s. This pass preceded the last standalone MyRaidenII script migrations. Both trees were subsequently reconfigured and passed the migrated 18-case ROM-inventory CTest and the line-ending gate.

The timing-result CTest migration passed four cases per width, including new observations from both native 8086/8088 runners. The separate 8086 decoder verification matches both old markers and rejects the same unknown-key, failed-observation and invalid-source-rule cases.

The cleanup owner and its CTest fixture now use JS with a fixed CMD reparse-attribute query on Windows. Direct testing preserved the ordinary fixture on preview, refused traversal, alternate names, caches, Git data, junctions, overlapping targets and unreviewed or wrongly hashed data, and accepted the reviewed deletion batch. The new tool emits the same target/count information as JSON.

Two additional runs of the legacy CPU catalog exporter using PowerShell 7 returned different digests from each other and from Windows PowerShell 5.1. Independent comparison found the same 4,906 lines and exact byte length in all four legacy and one draft outputs. Order still differs.

The revised x64 and x86 CTest registrations each passed the cleanup contract, line endings and the MyRaidenII inventory contract. The 8086 native runner and new ledger CTest also passed on both widths.

The 80186 ledger entry is migrated to JS. Before retirement, all 279 expanded
opcode/ModR/M/kind records were compared field by field with the original
PowerShell function results. The five success markers agree exactly after
normalizing console line endings. Both entries accepted the baseline and
rejected sixteen independently mutated profile, denominator, assertion,
locator, source, recipe, mask, duplicate, metadata, count, route, partition and
status inputs. The retained contract fixture exercises these seventeen cases.
The historical inventory has 61,530 candidates; the current native scanner
requires 61,466 after rejecting the C0/C1 extension-6 previews. This migration
preserves the historical audit, and does not claim that it accepts a fresh
native inventory or proves current timing conformance. Historical completion
citations remain unchanged; runnable audit commands now name the JS entry.
After regenerating both Release trees, `repository.decoder-80186-ledger` and
`repository.line-endings` passed on x64 and x86 (four runs total). All sixteen
formal EXE digests still match the frozen baseline. `git diff --check` passed.
Seven Python/PowerShell entries remain; S55 and T594 remain open, with the
combined commit, push, full final regression and final scratch cleanup pending.

The two protected-mode decoder audits now share a JS entry and reuse inherited
80186 instruction recipes. The 80286 and 80386DX recipe witnesses were
frozen from the old functions before retirement: all 737 key/opcode/ModR/M/
escape records match field by field. Their three/four success markers match
after console newline normalization. Both implementations agreed on all 29
contract cases, including corrupted primary and escaped masks, changed
denominators, absent manual locators, unmapped instructions, duplicate bases,
invalid primary partitions, context counts and status accounting. The 80286
cases additionally cover absent source rules, manual assertion, context fields,
duplicate contexts and routes; 80386DX covers its exact escaped-family universe
and canonical status totals. The first JS run exposed an inherited LEA key
with a mode suffix; that explicit mapping was corrected before comparison.
Historical completion citations are retained; active invocation links now name
the JS entry. Five Python/PowerShell entries remain.

The two decoder fixtures and line-ending gate subsequently passed in both
Release trees (six CTest runs). The canonical validator and exporter are now
one JS owner, using ordinal key ordering. Earlier execution treated the old
hashtable order as a required byte contract; repeated legacy runs proved that
order is not stable across runtimes or PowerShell 7 processes. The migration
therefore deliberately stabilizes ordering while preserving every row byte.
It does not claim raw output equality. All outputs have 544,891 bytes:

| Catalog | Raw SHA-256 |
| --- | --- |
| Frozen Windows PowerShell 5.1 (two runs) | `47c3ed04b94661a68015f01aad3c866b6c3f54dcd8732f72f5c7fdd3145ae789` |
| Frozen PowerShell 7 first run | `fc11598fcb298eb4f5a4fc69e25b6723d5ede75df587b71cff7dbb0384595615` |
| Frozen PowerShell 7 second run | `6998cf384a0f6623c1919706c4f58834a9a9a0e893baab58b3ac1c2c5d205f2a` |
| Stable JS, both Release trees | `8bae4346b42031419dc509f22b2f5db9076da38bc2df380242ce976c9cab5ada` |

Sorting complete CRLF-delimited lines from all five files gives byte-identical
data with SHA-256
`1eed5dad704180e922509d51d27fcea3819ae21e6e5d077a7185b29ce97f2ca4`.
All 4,906 full JSON records also match by key, including the legacy empty
derived status when overrides are absent. Sixteen positive/negative cases
agreed with the original validator; valid explicit and empty override arrays
were also compared across every field. An initial comparison wrapper nested
the PowerShell path array incorrectly; it was fixed before running the matrix.

Both widths rebuilt all five native consumers. Each passed the five native
runners plus the 8086/8088 result verifiers and 8086 decoder check (eight cases
per width, 26.46 s / 25.28 s). Independent comparison of the ten result files
against their frozen pre-migration copies found every field identical after
key ordering: 4,906 rows per width. The unused CMake PowerShell lookup was
removed. Three Python/PowerShell entries remain; final full regression,
scratch cleanup, combined commit and remote verification remain pending.

After removing both legacy catalog scripts and the unused PowerShell lookup,
both Release trees reconfigured successfully. The two decoder fixtures, new
sixteen-case manifest fixture and line-ending gate passed on both widths
(eight CTest runs, 6.43 s per width). All sixteen released EXE digests still
match the original baseline; `git diff --check` also passed.

The MyNES performance entry now uses JS. Its existing performance probe and
all product code are unchanged. `test/app-mynes/diagnostic/performance_process.c`
is a native system-measurement fixture: it starts the leaf suspended, applies
the selected available affinity before resuming it, and reads its completed
Win32 process CPU counters. JS cannot obtain these two native capabilities
through its standard process API, and headless-run v2.0.0 exposes neither.
The fixture is a private diagnostic target, not a product dependency or
published executable. Verified headless-run supervises both fixture and leaf.
An x64 fixture can measure either width; the documented explicit selection
preserves access to processor indices above 31 for an x86 workload.

The original and replacement passed the same synthetic baseline and rejected
seven altered state/round/scope/frame/exit/timeout/input-mutation cases. All
ten baseline CSV rows matched outside the independently measured CPU totals.
The child checked its affinity at entry; each reported process total was at
least its independent counter snapshot before exit. Path spaces, captured
stderr, one repeated total per five rows, and timeout cleanup were verified.
No synthetic processes remained. The first legacy run exposed an inherited
PowerShell 7 module-path environment that hid Windows PowerShell's Get-FileHash;
removing PSModulePath only from that audit child restored the standard module
discovery. No machine-wide environment change was made.

Fresh optimized MyNES-only x64 and x86 caches built the actual unchanged
performance probe and the native fixture with strict warnings. Each old and
new entry ran all six default workload names, both output modes, and five
rounds using project-generated JMP-loop ROMs: sixty CSV rows per entry per
width. Every deterministic field matched; clock/CPU durations were measured
independently and are not asserted equal. The two architecture audits ran
concurrently on the same selected CPU; these runs establish script behavior,
not benchmark speed or game performance. No owner ROM was read. An additional
x64-fixture/x86-probe text-only subset passed. CSV quoting and invalid selectors
also passed after correcting quoting and relative-path errors in the scratch
test harness. The previously broken default probe location now names its
existing diagnostic build directory; an explicit reference path remains
supported. All sixteen formal EXE digests and git whitespace checks passed.
Only the two MyOB300 Python files remain. Full final regression, task scratch
cleanup, the combined commit and actual remote verification remain pending.

The MyOB300 observer is now JS plus one opt-in native diagnostic fixture. The
fixture launches exactly one owned process on a private desktop, never switches
desktops, attaches to its Console, captures its client through the original GDI
API sequence, and optionally samples its CPU-active thread. JS retains the
staged input copies and overlay INI, original-file hashes, bounded observation,
PNG/CRC evidence, checkpoint/Enter plan and pause/resume/exit assertions.
headless-run supplies the external process-tree lifetime bound. Native APIs
remain in a real-system test fixture; no product/native emulator code changes.

Old/new comparisons used project-owned Win32 synthetic products and generated
blank card/CMOS/disk files, not owner firmware or media. x64 and x86 normal
observations agreed on client pixels, region CRC, staged INI and acceptance.
The x64 optional sampler produced thread/offset observations, accounted for
suspension time and completed pause/resume/exit. Requested checkpoint and
Enter plus thirty-second observation endpoints agreed. Six runtime negatives
(uniform client, early exit, nonzero exit, unreached checkpoint, original-input
mutation and ignored pause) were rejected by both. Seven preflight negatives
(occupied work, card/CMOS sizes, x86 sampling, low/high duration and missing
launch checkpoint) were also rejected; occupied files stayed intact and no new
work directories appeared. The native fixture accepts no external process ID.

The synthetic PNG encoder comparison was byte-identical, SHA-256
`95cb1b6afb78155ee438f0310b33aadc5f159f50aadf43a38e78d087d9f59005`.
Five INI cases agreed, including defaults/multiline values and duplicate/missing
sections. A retained pure-data test independently checks PNG chunks, CRCs,
inflated RGBA pixels, canonical INI output and option bounds. No ordinary CTest
creates a private desktop or reads owner media.

The default execution sandbox denied the legacy CreateDesktop call (error 5).
The authorized native test environment allowed it. The new fixture initially
treated a false/zero-error EnumDesktopWindows result as a failure; it now
matches the original zero-error handling. The synthetic product's initial CRT
line reader intermittently missed pause; direct console-record reading fixed
that test fixture. A purported uniform paint still contained client-edge pixel
differences, so the negative fixture was changed to one pixel. All affected
cases were rerun before retirement. A read-only native enumeration found zero
remaining `nxvm-ob300-` diagnostic desktops and no owned fixture processes.
Actual owner-media startup and physical/RDP input were not run or claimed.
Both native fixture widths compiled with strict warnings. The obsolete Python
entries and live links were removed; historical audit citations remain.

## Final qualification and review

The final complete unit reruns passed 721 cases on x64 (155.32 s) and 720 on
x86 (161.01 s), with zero skips. The opt-in supervisor contract accounts for
the additional x64 case. Initial sandboxed runs each failed only the cleanup
fixture's actual Windows junction creation (`EPERM`); full authorized reruns
passed without disabling that case. Integration passed all 48 cases on each
width, in 130.20 s (x64) and 163.67 s (x86). The final suite totals 1,537 passes.
Both complete `verify-current-specialized-gates` targets passed, including the
default product builds and strict direct-compilation matrix (497 rows, no
deferred entries). Their intentional negative selftest error is followed by
its success marker; both build commands exited zero. Unit aggregates were
rerun after the last cleanup-script correction using the already-built native
test executables. No native product source changed during final gate repair.

The specialized-gate run exposed a pre-existing stale current-artifact check:
the baseline already generated its target from `version.h`, but the checker
searched for a literal target declaration. The repair validates the configured
graph against the version header and the current declaration. A real positive
and three isolated wrong-version, duplicate-target and missing-declaration
negatives passed. The complete specialized-gate rerun retains this check.

The keep-going sweep then found eight more stale live checks: VADP/D4 route
registration, A20 fallback flags, Board pending-PIC refresh, cold exception
delivery, interrupt arguments/timing reset, ordinary/SMM preview routing, and
BSF/BSR timing result reuse. Current accepted source already used these paths;
only the checker anchors changed. All eight passed on current sources and
22 isolated positive/negative cases, retaining rollback, ownership, ordering,
single-dispatch and observation-only rejection checks. No gate was disabled.
The cleanup review found six Unicode replacement characters in the reserved
device-name regex. ASCII Unicode escapes now name the three Windows superscript
digits correctly. All six COM/LPT variants reject, and the complete real
junction/file-preservation contract and subsequent full unit reruns pass.

The final caller audit also retired the unregistered historical 80286 publisher
gate, whose obsolete anchor failure was already documented by T593 S2.
Four apparent unreferenced CPU checks instead use CMake loop registrations and
remain live. No broader deletion was inferred from filename-search absence.
Three product documentation gates, syntax checks for all 21 JS files and
whitespace checks passed. Sixteen released EXE hashes still match the table
above; only tooling/test/build plumbing changed, so no replacement product
publication is required. Temporary direct-copy publication tests exercise the
real publisher. No rollback, journal or transaction tests are claimed because
the owner explicitly removed that mechanism from the task.

Actual-change review covers removed script callers, unconditional migrated
registrations, native diagnostic ownership, ZIP bounds, private-desktop child
cleanup, exact argument forwarding, PGO training, fixed gates and duplicate
publication removal. CMD remains the fixed build dispatcher; CMake handles
the static/file/matrix operations that CMD cannot express clearly. JS remains
only for the structured or binary/process behaviors identified in the table.

[Counted code paths](t594-s55-code-change-counts.tsv) contain 114 source/test/
build/tool paths: +4,093/-4,435, net -342 lines. Method: `git diff HEAD
--no-renames --numstat` at the baseline, excluding documentation, assets and
corpus digest metadata, including every staged new implementation and fixture.
The table retains per-path counts. The native fixtures add real-system
measurement capability; duplicate publication and script owners were removed.

Unrun boundaries remain explicit: actual owner-ROM/gameplay, physical/RDP
input, real owner backup restoration and new performance claims. Synthetic
inputs establish migration behavior, not those product qualifications. No
protected input was committed. The existing native product and instrumented
PGO workload were retained intentionally. All formal product SHA-256 values
match the frozen baseline; no third-party executable enters a product package.

Cleanup completed through `tools/shared/clear_build.js` after process-exit
verification and preview: 810 owned files, 594,918,716 bytes, under the single
`build/t594-s55` target. All 118 sensitive-extension files were generated
synthetic inputs or their staged test copies, individually reviewed and pinned;
the reviewed manifest SHA-256 was
`133b417de5e06d3cfc817f828f10782f1e3aa44c114549a2413be935d12f179b`.
The cleanup tool returned `Deleted:true`; the directory is absent. Stable
`.ninja`, `.ccache`, `.tools` caches and pre-existing unrelated task directories
remain. The legacy comparison's Python bytecode was included in this cleanup.
All sixteen release digests were checked again after cleanup and matched.

## Coordinator acceptance

The implementation batch was committed and immediately pushed per target:
Shared P1 `3fac4bee6`, MyNES P2 `7a8048ec4`, MyRaidenII P3 `95e245829`, and
NXVM P4 `43489f6e1`. A read of the actual remote `refs/heads/master` returned
`43489f6e194c77702840acb120121cb5b5e90baa` before acceptance.

Coordinator review inspected the committed changes against the original
owner request and the revised active packet, including live/retired entry
ownership, direct publication, native-fixture boundaries and final checker
repairs. A fresh audit of the committed tree confirmed all 207 baseline
dispositions, every retained JS rationale/caller, exact per-path line counts,
absence of retired-language scripts, all sixteen formal executable hashes,
absence of task scratch and the clean worktree. The complete acceptance gates
above passed; no requested implementation or verification remains deferred.
The explicitly unrun product qualification boundaries do not assert migration
failures or close another task. S55 is accepted and closed by the subsequent
pure-governance P5; T594 remains open with no active S packet.
