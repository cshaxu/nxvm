# M5 T623 S82 Package contracts and disk-free units

## Admission

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S81](../history/M5-T623-S81-softpc.md) on 87582fa5fa. |
| Admission And Approval | Owner approved the proposed S82 import, adaptation and full delivery in this session. |
| Original Owner Request | Adopt the twelve SoftPC AB trees unchanged and align CD and products with provider-owned tests. Real file operations belong to integration. |
| Objective | Let each package enforce its contracts. Reuse Lib fixtures and execution support. Retain only composition and real integration at the perimeter. |
| Non-goals | No sibling writes, Linux build, guest changes or interference with T48. |
| Reference Baseline | SoftPC main d354397c5b6e4231b2cca9675dab821380ab6b5b. |
| Candidate Proposal | Import the six pairs. Classify physical I/O, remove repeated registration logic and verify coverage. |
| Files And ABI Surface | Shared owns packages and repository gates. NXVM owns pin and preflight. Preserve the backend ABI and publish by owner. |
| Applicable Rules | [Guide](../README.md), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Tree and manifest equality, independent and embedded Windows graphs, scripts and full all. |
| Expected Markers | Package declarations, no disk writes by units, actual file semantics retained in integration. |
| Asset Needs | Existing Windows toolchains and authorized full-suite inputs. |
| Reporting Requirements | Inventory changes, timings, quality review, failures and delivery identities. |
| Stop Conditions | Conflicting edits, lost coverage, unequal trees or failed qualification. |
| Exit Criteria | Verify published hashes, reviewed commits and actual remote. Keep T623 open. |
| Similar Issue Sweep | Check all AB, CD and App owners, validators, width and standalone selections. |

## Import and corrective work

SoftPC d354397c5b6e4231b2cca9675dab821380ab6b5b supplied 497 blobs in
twelve trees, including 485 checked SHA-256 entries. Nine trees changed.
No sibling edits, Linux build, production C/H change or new runtime edge.

Admission 20768db363 and import 56bb497d17 precede Shared 95f5e9384c,
NXVM a9f19c9f7c, MyNES cf258e359c, MyRaidenII f883a2ac0a and runos
79243e53b6. The targeted run caught a duplicate JS binding before
qualification. Moving the OB300 fixture behind its test interface removed
a private dependency. Standalone RaidenII now uses the shared console
fixture and both RaidenII and PC110 configured independently.

- run-e9d45ee5-48ef-4602-a978-6ed55497c243 built in 137.343 s. Discovery found the separate
  RunOS optical executable missing. fe2860c82d and 7c31801dec replaced
  the outer list with the two product-owned groups, including native and
  mount probes.
- run-e7130f5c-1071-404d-a5a6-54bd2c8024c7 built in 28.407 s. Coverage rejected physical
  media under a package-only unit owner on both widths. ed8f336ada
  registered both tests with the platform integration executor.
- run-9ea08bf5-b05c-4ee4-b27e-b549c4b8ed36 stopped at configure after duplicate strict
  options. ffaa2ea911 removed the redundant PC override. The platform
  still supplies Wall, Wextra, Wpedantic and Werror. Both relocated
  media tests passed independently. No publication in those attempts.

## Eight checks

1. Full all run-3462fd80-be48-4e14-83a2-a4e578de2a21 published
   run-61ce3fe5-bdbc-4975-b565-969602da6ce3. Build 27.185 s, discovery 1.805 s,
   publication 0.437 s. At 197.729 s the only failed case was RunOS
   guest-qualify reset (2417.624 ms against 1000 ms). Reboot and readback
   completed. The same failure occurred in S81. Recovery on unchanged
   files run-95c26f58-30ff-4b74-a75d-629bf66d4450 passed, 39.371 s including
   31.074 s tests. No rebuild, new publication or relaxed limit. Exact
   passing reset time absent. Root cause still open.
2. Windows C lexical review below. Existing maximum 176 unchanged
   (80386 runner, not new logic). More floppy result and close-handle
   assertions in imported tests. The extracted OB300 cases retain
   decisions 2, 8, 2, 3 and 8. Each result writer lost branches.
3. The platform owns physical media checks. The board owns memory
   behavior. MyNES uses Lib for simulated media. No new production state.
4. Source policies and manifests +10/-10, production C/H unchanged.
   Test C/H +822/-562, other test files +412/-246, tooling +120/-153.
   No emulation fallback or duplicated product-specific disk guard.
5. CD declares owner layers and disk policy locally. Lib verifies registration
   and binds forbidden file calls. NXVM retains outward alias, native link
   and inactive branch checks. Automatic review rejected pruning those
   checks due to possible loss of coverage. No blanket exemption.
6. S81 1566 to 1560. On each width two 8086/8088 runners and three
   comparisons now share a single registration. Both runners still run
   once. Results flow in memory. OB300 and RunOS each split one physical
   case. Eighteen registrations moved to integration. Foundation 25,
   L0 270, L1 856, L2 210, L3 182, gates 17.
7. Eight workers. Full acceptance includes the same-publication resume.
   The 137.343 s initial rebuild and later incremental build cover
   different work. No speedup claim. No new historical control runs.
8. Independent PC110 and RaidenII configurations, both AB script paths,
   component headers, ownership, strict registration and platform checks
   passed. The Win32 disk policy is a link contract, not an OS sandbox.
   Source and manifest checks still read their declared inputs.

## Handoff

NXVM de7a04713c (11), MyNES 7ea773ab51 (2), MyRaidenII d3c09e6a64 (2)
and runos 872c132939 (1) verified by SHA-256. MyRaidenII review
run-d5278455-b855-42c0-9393-4c0574616058 reported an incomplete
workspace scan. Rechecked workspace usage and the exact staged pair
before successful review. Removed only S82 scratch graphs and temporary
directories. The 130-path T48 size and modification inventory matched.
S82 closed. T623 remains open.

## Windows C decision inventory

Entry plus branches, loops, cases, ternaries and short circuits on
changed C/H function bodies excluding Linux files. A dash denotes an
addition or removal at that path. Test paths relative to test/.

| Test file and function | S81 | S82 |
| --- | --- | --- |
| `app-nes/machine/media_failure_contract_smoke.c:app_nes_test_machine_write_fixture` | 1 | - |
| `app-nes/machine/media_failure_contract_smoke.c:main` | 20 | 20 |
| `app-nes/machine/media_failure_contract_smoke.c:app_nes_test_machine_attach_fixture` | - | 1 |
| `app-nes/machine/media_title_suffix_smoke.c:app_nes_test_machine_write_image` | 1 | - |
| `app-nes/machine/media_title_suffix_smoke.c:app_nes_test_machine_write_truncated_image` | 1 | - |
| `app-nes/machine/media_title_suffix_smoke.c:main` | 1 | 1 |
| `app-nes/machine/pacing_smoke.c:app_nes_test_machine_write_fixture` | 1 | - |
| `app-nes/machine/pacing_smoke.c:main` | 5 | 5 |
| `app-ob300/board_smoke.c:app_ob300_test_machine_debug` | 2 | - |
| `app-ob300/board_smoke.c:app_ob300_test_machine_display` | 8 | - |
| `app-ob300/board_smoke.c:app_ob300_test_stop_machine_on_debug_completion` | 2 | - |
| `app-ob300/board_smoke.c:app_ob300_test_machine_disk` | 3 | - |
| `app-ob300/board_smoke.c:app_ob300_test_machine` | 8 | - |
| `app-ob300/board_smoke.c:main` | 4 | 4 |
| `app-ob300/card_fixture_interface.h:app_ob300_test_card_image` | - | 1 |
| `app-ob300/integration/machine_media.c:app_ob300_test_integration_machine_debug` | - | 2 |
| `app-ob300/integration/machine_media.c:app_ob300_test_integration_machine_display` | - | 8 |
| `app-ob300/integration/machine_media.c:app_ob300_test_integration_stop_machine_on_debug_completion` | - | 2 |
| `app-ob300/integration/machine_media.c:app_ob300_test_integration_machine_disk` | - | 3 |
| `app-ob300/integration/machine_media.c:app_ob300_test_integration_machine` | - | 8 |
| `app-ob300/integration/machine_media.c:main` | - | 1 |
| `app-runos/board/resources.c:main` | 1 | 1 |
| `app-runos/storage/optical.c:app_runos_test_storage_check_optical_window` | 14 | - |
| `app-runos/storage/optical.c:main` | - | 14 |
| `emulator/snapshot/snapshot_smoke.c:main` | 1 | 1 |
| `ibmpc-hardware/board-base/qualification/machine_80186_timing_manifest_runner.c:ibmpc_hardware_test_board_base_qualification_timing_80186_manifest_write_results` | 13 | 12 |
| `ibmpc-hardware/board-base/qualification/machine_80286_timing_manifest_runner.c:ibmpc_hardware_test_board_base_qualification_timing_80286_manifest_write_results` | 15 | 13 |
| `ibmpc-hardware/board-base/qualification/machine_80286_timing_manifest_runner.c:main` | 131 | 131 |
| `ibmpc-hardware/board-base/qualification/machine_80386_timing_manifest_runner.c:ibmpc_hardware_test_board_base_qualification_timing_80386_manifest_write_results` | 20 | 17 |
| `ibmpc-hardware/board-base/qualification/machine_80386_timing_manifest_runner.c:main` | 176 | 176 |
| `ibmpc-hardware/board-base/qualification/machine_8086_timing_manifest_runner.c:ibmpc_hardware_test_board_base_qualification_timing_manifest_probe_decoder_lexeme_candidates` | 20 | 18 |
| `ibmpc-hardware/board-base/qualification/machine_8086_timing_manifest_runner.c:ibmpc_hardware_test_board_base_qualification_timing_manifest_write_results` | 13 | 12 |
| `ibmpc-machine/runtime/construction_smoke.c:ibmpc_machine_test_runtime_check_floppy_lifecycle` | 16 | 16 |
| `ibmpc-machine/runtime/construction_smoke.c:main` | 4 | 4 |
| `ibmpc-product/floppy_smoke.c:ibmpc_product_test_media` | 3 | 2 |
| `ibmpc-product/floppy_smoke.c:main` | 17 | 24 |
| `ibmpc-product/floppy_smoke.c:ibmpc_product_test_rejected` | - | 2 |
| `lib/console/win32/line.c:lib_console_test_line_begin` | - | 1 |
| `lib/console/win32/line.c:lib_console_win32_test_read_line` | - | 3 |
| `lib/console/win32/line.c:lib_console_win32_test_close` | - | 2 |
| `lib/console/win32/line.c:lib_console_test_line_end` | - | 2 |
| `lib/storage/cleanup.h:lib_storage_test_cleanup_file` | 3 | - |
| `lib/storage/close_probe.c:lib_storage_test_attach` | - | 1 |
| `lib/storage/close_probe.c:lib_storage_test_open` | - | 3 |
| `lib/storage/close_probe.c:lib_storage_test_close` | - | 2 |
| `lib/storage/close_probe_interface.h:lib_storage_test_close_writer` | 2 | - |
| `lib/storage/close_probe_interface.h:lib_storage_test_close_reader` | 1 | - |
| `lib/storage/fault.h:lib_storage_test_close_stream` | 2 | 2 |
| `lib/storage/fault.h:lib_storage_test_read_stream` | 2 | - |
| `lib/storage/fault.h:lib_storage_test_write_stream` | 2 | 2 |
| `lib/storage/fault.h:lib_storage_test_flush_stream` | 2 | - |
| `lib/storage/fault.h:lib_storage_test_seek_stream` | 2 | 2 |
| `lib/storage/fault.h:lib_storage_test_open_stream` | - | 2 |
| `lib/storage/memory.c:lib_storage_test_memory_init` | - | 1 |
| `lib/storage/memory.c:lib_storage_test_memory_open` | - | 6 |
| `lib/storage/memory.c:lib_storage_test_memory_read` | - | 5 |
| `lib/storage/memory.c:lib_storage_test_memory_write` | - | 5 |
| `lib/storage/memory.c:lib_storage_test_memory_seek` | - | 2 |
| `lib/storage/memory.c:lib_storage_test_memory_tell` | - | 1 |
| `lib/storage/memory.c:lib_storage_test_memory_close` | - | 1 |
| `lib/storage/storage_file_smoke.c:lib_storage_test_error` | 9 | - |
| `lib/storage/storage_file_smoke.c:lib_storage_test_writer_progress` | 6 | 5 |
| `lib/storage/storage_file_smoke.c:main` | 10 | 10 |
| `lib/storage/storage_file_smoke.c:lib_storage_test_stream_modes` | - | 8 |
| `lib/storage/storage_medium_smoke.c:lib_storage_test_medium_lock_modes` | 5 | 5 |
| `lib/storage/storage_medium_smoke.c:lib_storage_test_medium_fill` | 18 | 16 |
| `lib/storage/storage_medium_smoke.c:lib_storage_test_medium_modes` | 13 | 13 |
| `lib/storage/storage_medium_smoke.c:main` | 3 | 3 |
| `lib/storage/storage_utf8_smoke.c:main` | 6 | 6 |
| `lib/storage/win32/file_smoke.c:lib_storage_win32_test_stream` | 4 | 4 |
| `lib/storage/win32/file_smoke.c:lib_storage_win32_test_close_handle` | 9 | 11 |
| `lib/storage/win32/utf8.c:lib_storage_test_check_utf8_file` | 1 | - |
| `lib/storage/win32/utf8.c:lib_storage_win32_test_name` | - | 3 |
| `lib/storage/win32/utf8.c:lib_storage_win32_test_writer` | - | 5 |
| `lib/types/win32/disk.c:lib_types_win32_test_deny_open` | - | 1 |
| `lib/types/win32/disk.c:lib_types_win32_test_deny_descriptor` | - | 1 |
| `x86-core-soft/cpu/cpu_decoder_inventory_runner.c:main` | 32 | 31 |
| `x86-debug/product/linear_smoke.c:main` | 74 | 74 |
| `x86-debug/product/machine_smoke.c:x86_debug_product_test_original_cli` | 23 | 21 |
| `x86-debug/xasm32/xasm32_smoke.c:main` | 42 | 41 |
