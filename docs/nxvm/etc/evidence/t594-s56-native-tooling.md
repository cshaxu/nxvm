# M5 T594 S56 native tooling review

Owner approval covers the C tool and test consolidation after bb0f0b619.
The scope is test registration, test fixtures and an observation-only diagnostic.
No component implementation, product build, firmware, ABI or deployment changed.

## Dispositions and sweep

The old Core loop compiled and ran the same native decoder twice per CPU.
The only difference was the JSON destination. An independent observer also
duplicated the test Console creation and teardown sequence.

| Previous entry | Current owner and caller | Decision and evidence |
| --- | --- | --- |
| x86-core-decoder-{80186,80286,80386} and x86-core.cpu/decoder-* | x86-core-inventory-* via x86-core.cpu/inventory-* and test/x86-core/decoder_inventory.cmake | Retire three duplicate targets and tests per width. Keep one real CPU scan per profile for NxvmProduct and timing ledgers. CMake copies its successful result to the package path. Both Ninja graphs have three actual link edges. |
| Direct-only recognition in verify_unit_test_registration.cmake | Same gate under verify-current-specialized-gates | Also recognize the inventory wrapper and verify its runner against the CPU. Real graph accepted 339 registrations. Swapped runner and unrecognized wrapper rejected. |
| Deployed boot probe private process setup | test/setup/console_process.c via nxvm-deployed-boot-probe and existing PC identity, My5170, Model 40, PC110 and MyRaidenII smoke targets | Share hidden creation, bounded attachment, handles, cleanup and independent stream restoration. Keep key timing, screen-buffer refresh, pause, GDI capture and interpretation in the observer. |
| Missing-INI rejection in product_ini_identity_smoke.c | Same PC identity test | Keep a separate exit-code check. The rejected process must exit with 1 before a monitor session can start. |
| tools/shared/core_pgo_workload.c | train_core_pgo.cmake | Keep the native workload exercising instrumented Core instructions. Only C source under tools. S55 counter readback remains the baseline. |
| test/tools/build_fixture/probe.c | build_environment.cmake | Keep the real compilation probe for CMake compiler and flag checks. |
| src/app-nxvm/firmware/build.c | NxvmProduct.cmake firmware target | Keep product firmware assembly through xasm32. No replacement generator. |
| Machine timing manifest runners | NxvmTimingTests.cmake and timing validators | Keep native CPU observations. The same 8086 source selects different 8086 and 8088 CPU profiles, keys and results. Structured ledger processing already has a JS owner. |
| INI floppy boot smoke | project_add_ini_boot_case and App registration files | CMake already selects the single profile row and deadline. Keep the native machine session and assertions. |
| MyOB300 desktop_native.c and MyNES performance_process.c | Private desktop integration and performance diagnostic respectively | Keep desktop isolation and suspended process handoff. Generic supervision alone cannot supply these observations. Reviewed only. |
| App boot, controller, window and performance probes | App integration and diagnostic targets | Keep real device, guest and operating-system observations. No additional command dispatcher or JS parser needed. |

Static queries included the following across tracked sources and callers.
Generated build trees were inspected separately for actual link and test routes.

```text
git ls-files "*.c"
git grep -l -E "AttachConsole\(|CREATE_NEW_CONSOLE|CreateDesktopW\(|CREATE_SUSPENDED" -- "*.c"
git grep -l -E "decoder_inventory_runner|x86-core-(decoder|inventory)-|machine_.*timing_manifest_runner|project_add_ini_boot_case" -- "*CMakeLists.txt" "*.cmake" "*.js" "*.cmd"
git grep -l -E "core_pgo_workload|build_fixture|src/app-nxvm/firmware/build.c|console_process.c" -- "*CMakeLists.txt" "*.cmake" "*.js" "*.cmd"
```

## Verification

Both default Release trees passed the complete specialized gates, including
497 strict compilation rows per width and the expected ownership rejection
self-test. Both built the unit and integration targets and NXVM. Final
supervised aggregates passed 718 unit and 48 integration cases on x64,
717 unit and 48 integration cases on x86. All 1,531 cases passed with zero
skips. The delta from S55 is exactly six redundant scanner executions.

Both old paths agreed on both widths before editing. All twelve repository
outputs and six fresh standalone GCC x64 Core outputs matched the frozen
bytes. Independent JSON parsing counted nonempty primary masks and set bits.
An unsuccessful runner returned 2 and the wrapper left a sentinel untouched.

| CPU | Primary opcodes | Primary bits | 0F bits | SHA-256 |
| --- | ---: | ---: | ---: | --- |
| 80186 | 247 | 61466 | 0 | 42b11d0709d529c7b39442ff327ee9289f8229a237af3b5234e03f6746530870 |
| 80286 | 249 | 61739 | 1120 | 2ff8e21220b5205c8cb5c5a6a0bc1b0969790819fc70b9e3ace19268e906d4d6 |
| 80386 | 253 | 62957 | 15056 | c42d705f75408ab514db2ca1490dc8d60659e7b931299fb6f1379a0ac8ad87c0 |

Both widths preserved all three independent pipe handles and their data after
two attach/close cycles. Original Console handles are invalidated by detach.
The MyRaidenII test completed five commands against a synthetic monitor and
returned its marker over stdout. This does not qualify gameplay or ROMs.

Initial registration checks failed because the first executable in the new
CTest route is CMake. The gate now checks the forwarded executable as well.
Early PC identity checks once failed on each width during concurrent builds
without a diagnostic. The exact failing call was unconfirmed. After linking,
five consecutive repetitions per width passed. An asynchronous PowerShell
probe launch did not collect the supervisor status. Synchronous invocation
provided the actual results.

Both rebuilt observers sent INFO and START, saw the synthetic child exit
with code 0, and recorded the observation-only result. For an idle child
each observed STILL_ACTIVE, then released the child and left no live PID.
Missing executables returned 1 with an observation record. Captures and
real guest boot success require independent review.

## Implementation size

Git numstat against bb0f0b619 including the new script, excluding documentation
and the test digest manifest, gives 147 additions and 132 removals, net +15.
The increase pays for an explicit shared handle owner and validation of
the forwarded CPU target. The real decoder and all product state owners
remain unchanged.

| Counted path | Added | Removed |
| --- | ---: | ---: |
| cmake/nxvm/NxvmProduct.cmake | 4 | 2 |
| cmake/nxvm/verify_unit_test_registration.cmake | 8 | 0 |
| test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c | 34 | 56 |
| test/setup/console_process.c | 67 | 52 |
| test/setup/console_process.h | 13 | 0 |
| test/x86-core/CMakeLists.txt | 17 | 22 |
| test/x86-core/decoder_inventory.cmake | 4 | 0 |

All sixteen deployed executable hashes matched the [S55 release table](t594-s55-tooling-migration.md).
No publication was needed. No new physical desktop, RDP, owner-media,
performance or game qualification was attempted.

After all processes exited, clear_build.js required digest review of the
standalone compiler ABI binary and CMake configure log. Preview and apply
agreed on 81 files and 5,660,100 bytes under build/t594-s56. Stable caches
and unrelated directories were preserved.
