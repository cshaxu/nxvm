# M5 T623 S23 through S30 defensive cleanup

### M5 T623 S23 Defensive code cleanup

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S22. One active integration packet, serial checkpoints S23 through S30 with one final qualification. |
| Admission And Approval | Owner approved all S22 recommendations and parallel helpers at c67c206d15. |
| Objective | Remove redundant defensive work without losing functional checks. |
| Non-goals | No AB changes, ABI changes, Linux builds, user INI or media changes. |
| Reference Baseline | c67c206d15 and S21 full selection. |
| Candidate Proposal | [S22 audit](../history/M5-T623-S22-defensive-review.md). |
| Files And ABI Surface | Shared C/D, NXVM host and traditional PC DLLs, MyNES, MyRaidenII and runos production and tests. Internal contracts only. |
| Applicable Rules | Four product guides, execution, architecture, coding and documentation. |
| Verification | Inspect all changed callers and negative paths. One combined Windows delivery full all at code complete, eight private slots, three warm rounds, manifests, documentation and remote checks. |
| Expected Markers | Common, L1, L2 and Checks pass with all profiles and installed digests. |
| Asset Needs | Existing authorized Windows fixtures. Preserve local configuration. |
| Reporting Requirements | Per-stage disposition, independent review, eight gates, times and limits. |
| Stop Conditions | Unproved contract, scope collision or regression blocks that change. |
| Exit Criteria | Integrated verification, scoped pushes and coordinator review. T623 remains open. |
| Original Owner Request | Implement all S22 remediation with parallel agents. |
| Similar-Issue Sweep | Private callbacks, dominated checks, repeated observations and transition guards. |

S23 tests, S24 games, S25 hardware, S26 machine, S27 CPU,
S28 traditional PCs, S29 RunOS and frontend, S30 combined review.
CPU helper owns only x86-core-* src/test, hardware helper only
ibmpc-hardware and ibmpc-machine src/test, guest helper only dll-nes,
dll-raidenii and dll-runos src/test. Each reads S22 and immediate
callers, updates matching manifests, no generated output, builds or Git
writes. Coordinator owns remaining files and sole eight-slot build.
Join at code complete before independent cross-review and verification.

## Closure

Admission 86dcb42f2c. One coordinated batch with serial ownership
checkpoints. CPU reviewed PC routes, snapshots and window tests.
Hardware reviewed CPU. Guest helper reviewed hardware. Coordinator
checked guest ownership, fixture contracts, input hashes and actual diff.
No changes to AB, public backend ABI, local product INI or Linux outputs.

| Stage | Accepted work and checks |
| --- | --- |
| S23 bf5268fda4 | Nine dominated Soft paging predicates removed. Both WHP register mocks require VP zero including ES/DS. No forced invalid VP process was run. Other fixture work follows its implementation owner. |
| S24 43f2b2ec90, b0c0c06831 | NES bounds use compile-time capacity. Machine owns battery transfers with identity and zero-length rejection. Frame counter sampled after each advance. RaidenII removed the zero descriptor scan and skips disabled sprite copies. Added mapper and graphics cases and asserted stub arguments. |
| S25 c3385f0e78 | Binding owns callback context. Optional devices and zero ticks retained. Palette inputs already established. Removed repeated 286 condition, asserted PIT probe and retained HDC samples across transitions. |
| S26 e546678ae4 | Consolidated pacing and private INI checks. Wait retains deadline and last observation. S28 migrates three DOS callers of the reduced test resume signature. Use the combined revision for consumers. |
| S27 983d853cc0 | Private clock construction consumes validated ratios. Public invalid input still rejected. Prefetch minimum established at dispatch. WHP keeps missing SMI attachment and mode checks. |
| S28 fac00003fd | Default uses contract option mask. 5170 uses one requested option. OB300 route identity selects the high window with checked span. Base owns nonnull read buffer. PC110 UART and ES488 have bound owners. Stable session and disk views reused. Retain 5160 ROM checks. |
| S29 395de7f5c9 | RunOS handles network failure once and retains live hosts. Native tests synchronize input and complete Console observations. EXE loader, ABI and duplicate configuration checks retained as independent boundaries. |
| S30 5899cc7e38 | All 16 Windows receivers verified and published. Four documentation gates, queue, accepted baseline, diff and remote reviewed. T623 stays open. |

## Windows evidence

First full f9fd6f95 passed in 698.831 s including 494.572 s of rebuild.
Intermediate warm runs took 184.438, 188.697 and 193.190 s. After OB300
and disk observation follow-up, 5f02f924 failed native after window
activation with error 13. Same publication resumed in da0a434f and
passed. ce0e72ce failed with 1460 after second fullscreen before CAM.
Neither partial run counts as timing evidence. Visibility precedes focus,
and pending clicks could overtake the release test. Required focus and
synchronous button delivery. Four full passes followed. Cross-review
also found cells and cursor published separately. Require the complete
prompt at the expected row and cursor in a single observation within
the original timeout. Exact causes of both earlier failures remain
unproven. No automatic retries, timeout or scope changes.

Final inputs 6582b1bb3c, selection c09a2f067 unchanged from S21.
Each eight-slot private run passed Common 1188, L1 228, L2 163,
Checks 41. Wall time includes publication, excludes Git handoff.

| Run | Build s | Tests s | Wall s |
| --- | ---: | ---: | ---: |
| 21f38b37 requalification | 15.528 | 149.718 | 181.463 |
| 175355f0 | 13.984 | 150.100 | 180.475 |
| 2a27c8e8 | 14.179 | 150.027 | 180.681 |
| dc80d5e9 | 14.110 | 150.214 | 180.785 |

56 owned receipts archived. Current empty. Cleanup reported unrelated
rc232-m0 after archival. Retained that pre-existing directory and caches.

## Eight review gates

1. Warm median 180.681 s versus S21 194.177 s. Same selection, different
   runs and host load. No causal speedup claim. Sprite pass removes 512
   eight-byte reductions and a disabled layer avoids a 4096-byte copy.
2. Static C estimate below. Changed production peak 44 to 43. Test peak
   190 to 195 in HDC main. Splitting condition chains to sample after
   state changes adds control points. HDC observation sites fell from
   71 to 39. Other increases cover negative cases, reset failures, focus
   and cursor synchronization. OB300 read absorbed the removed transfer.
3. No new public component. Private clock construction shared internally.
4. Git production C/H net minus 70 lines. Test C/H plus 80 lines. Removed
   repeated checks without discarding device or failure observations.
5. C/D dependency direction and ten frozen AB trees unchanged.
6. Paired manifests and tests cover real paths, including native Windows.
7. All scope receipts share the final verified inputs for delivery.
8. Existing interfaces, component prefixes and ownership preserved.
   New private clock header belongs to Base. No new configuration surface.

## Function review

Static source estimate on changed C/H files, baseline c67c206d15 and
final Windows source. One per recognized definition plus if, for, while,
non-default case, conditional and short circuit operators. Excludes
comments and string literals, no macro expansion or configuration folding.
Zero means absent. These are source counts, not compiler measurements.

| Path and function | Before | After |
| --- | ---: | ---: |
| `src/dll-5170/machine_config.c` · `dll_5170_plan_create_memory` | 8 | 7 |
| `src/dll-nes/core/cartridge.c` · `dll_nes_core_cartridge_profile_select` | 21 | 20 |
| `src/dll-nes/core/cartridge.c` · `dll_nes_core_cartridge_descriptor_create` | 22 | 16 |
| `src/dll-nes/core/cartridge.c` · `dll_nes_core_cartridge_create` | 12 | 12 |
| `src/dll-nes/core/cartridge.c` · `dll_nes_core_cartridge_battery_ram_byte_count` | 3 | 0 |
| `src/dll-nes/core/cartridge.c` · `dll_nes_core_cartridge_battery_identity` | 2 | 0 |
| `src/dll-nes/core/cartridge.c` · `dll_nes_core_cartridge_export_battery_ram` | 3 | 0 |
| `src/dll-nes/core/cartridge.c` · `dll_nes_core_cartridge_import_battery_ram` | 3 | 0 |
| `src/dll-nes/core/machine.c` · `dll_nes_core_machine_battery_capture` | 6 | 5 |
| `src/dll-nes/core/machine.c` · `dll_nes_core_machine_battery_restore` | 8 | 8 |
| `src/dll-nes/product/command.c` · `dll_nes_product_command_set_debug_prompt` | 5 | 4 |
| `src/dll-nes/product/command.c` · `dll_nes_product_command_message` | 11 | 9 |
| `src/dll-nes/product/command.c` · `dll_nes_product_command_submit_fixed` | 15 | 15 |
| `src/dll-nxvm/machine_config.c` · `dll_nxvm_default_at_plan_create` | 14 | 13 |
| `src/dll-ob300/ob300_card.c` · `dll_ob300_card_transfer` | 14 | 0 |
| `src/dll-ob300/ob300_card.c` · `dll_ob300_card_query` | 2 | 3 |
| `src/dll-ob300/ob300_card.c` · `dll_ob300_card_read` | 1 | 11 |
| `src/dll-pc110/pc110_es488.c` · `dll_pc110_es488_reset` | 4 | 3 |
| `src/dll-pc110/pc110_es488.c` · `dll_pc110_es488_dma_write` | 11 | 10 |
| `src/dll-pc110/pc110_es488.c` · `dll_pc110_es488_next_deadline` | 7 | 5 |
| `src/dll-pc110/pc110_es488.c` · `dll_pc110_es488_read` | 9 | 8 |
| `src/dll-pc110/pc110_es488.c` · `dll_pc110_es488_write` | 33 | 32 |
| `src/dll-pc110/pc110_uart.c` · `dll_pc110_uart_read` | 4 | 2 |
| `src/dll-pc110/pc110_uart.c` · `dll_pc110_uart_write` | 4 | 2 |
| `src/dll-pc110/pc110_uart.c` · `dll_pc110_uart_create` | 2 | 1 |
| `src/dll-pc110/pc110_uart.c` · `dll_pc110_uart_destroy` | 2 | 1 |
| `src/dll-pc110/pc110_uart.c` · `dll_pc110_uart_bind_irq` | 2 | 1 |
| `src/dll-pc110/pc110_uart.c` · `dll_pc110_uart_install_routes` | 5 | 4 |
| `src/dll-pc110/pc110_uart.c` · `dll_pc110_uart_reset` | 2 | 1 |
| `src/dll-pc110/pc110_uart.c` · `dll_pc110_uart_advance` | 2 | 1 |
| `src/dll-raidenii/core/video.c` · `dll_raidenii_core_video_sprite_entry_is_empty` | 3 | 0 |
| `src/dll-raidenii/core/video.c` · `dll_raidenii_core_video_sprite_draw` | 20 | 19 |
| `src/dll-raidenii/core/video.c` · `dll_raidenii_core_video_frame_copy` | 19 | 19 |
| `src/dll-raidenii/product/composition.c` · `dll_raidenii_product_destroy_machine` | 7 | 6 |
| `src/dll-raidenii/product/composition.c` · `dll_raidenii_product_bind_machine` | 2 | 1 |
| `src/dll-runos/machine/session.c` · `dll_runos_machine_session` | 44 | 43 |
| `src/ibmpc-hardware/board-base/board_advance.c` · `ibmpc_hardware_board_base_dma_ticks` | 2 | 1 |
| `src/ibmpc-hardware/board-base/board_advance.c` · `ibmpc_hardware_board_base_dma_request` | 2 | 1 |
| `src/ibmpc-hardware/board-base/board_advance.c` · `ibmpc_hardware_board_base_dma_advance` | 2 | 1 |
| `src/ibmpc-hardware/board-base/board_advance.c` · `ibmpc_hardware_board_base_before_internal_advance` | 10 | 9 |
| `src/ibmpc-hardware/board-base/board_advance.c` · `ibmpc_hardware_board_base_pic_pending` | 3 | 2 |
| `src/ibmpc-hardware/board-base/board_advance.c` · `ibmpc_hardware_board_base_pic_acknowledge` | 2 | 1 |
| `src/ibmpc-hardware/board-base/board_advance.c` · `ibmpc_hardware_board_base_after_internal_advance` | 8 | 7 |
| `src/ibmpc-hardware/chips/video/video.c` · `ibmpc_hardware_chips_video_graphics_palette` | 13 | 11 |
| `src/ibmpc-hardware/chips/video/video.c` · `ibmpc_hardware_chips_video_high_res_palette` | 4 | 2 |
| `src/ibmpc-machine/runtime/waiting.c` · `ibmpc_machine_runtime_pacing_ratio_compare` | 12 | 10 |
| `src/ibmpc-machine/runtime/waiting.c` · `ibmpc_machine_runtime_pacing_reset` | 2 | 1 |
| `src/ibmpc-machine/runtime/waiting.c` · `ibmpc_machine_runtime_pacing_waits_at_least_millisecond` | 5 | 3 |
| `src/ibmpc-machine/runtime/waiting.c` · `ibmpc_machine_runtime_pacing_target_due` | 18 | 15 |
| `src/ibmpc-machine/runtime/waiting.c` · `ibmpc_machine_runtime_pacing_wait` | 6 | 5 |
| `src/x86-core-base/machine/clock.c` · `x86_core_base_machine_clock_domain_initialize` | 4 | 3 |
| `src/x86-core-base/machine/clock.h` · `x86_core_base_machine_clock_from_valid_ratio` | 0 | 2 |
| `src/x86-core-base/machine/runtime.c` · `x86_core_base_machine_neutral_create` | 9 | 8 |
| `src/x86-core-soft/machine/cpu_bus.c` · `x86_core_soft_machine_cpu_bus_read_prefetch_span` | 11 | 9 |
| `src/x86-core-whp/machine.c` · `x86_core_whp_set_smi` | 5 | 4 |
| `src/x86-core-whp/machine.c` · `x86_core_base_machine_supports_execution` | 24 | 23 |
| `test/dll-nes/core/mapper4_smoke.c` · `main` | 7 | 9 |
| `test/dll-nes/integration/video_rom_fixture.h` · `dll_nes_test_integration_run_fresh_frames` | 3 | 3 |
| `test/dll-nxvm/diagnostic/windows/nxvm_windows31_hdd_admission_probe.c` · `main` | 51 | 47 |
| `test/dll-nxvm/integration/dos/nxvm_control_lifecycle_smoke.c` · `main` | 24 | 24 |
| `test/dll-nxvm/integration/dos/nxvm_debug_pause_boundary_smoke.c` · `main` | 11 | 11 |
| `test/dll-nxvm/integration/dos/nxvm_no_media_video_port_smoke.c` · `main` | 32 | 32 |
| `test/dll-nxvm/integration/dos/nxvm_unified_debug_backend_smoke.c` · `main` | 10 | 10 |
| `test/dll-nxvm/machine_apply_smoke.c` · `dll_nxvm_test_default_pc_at_fdd_format_is_valid` | 22 | 22 |
| `test/dll-nxvm/machine_apply_smoke.c` · `dll_nxvm_test_default_pc_at_80186_refresh_polling_is_live` | 18 | 18 |
| `test/dll-nxvm/machine_apply_smoke.c` · `main` | 21 | 21 |
| `test/dll-nxvm/nxvm_core_executor_storage_smoke.c` · `main` | 11 | 11 |
| `test/dll-nxvm/nxvm_ega_controller_system_smoke.c` · `main` | 12 | 13 |
| `test/dll-nxvm/nxvm_ega_sequencer_system_smoke.c` · `main` | 17 | 17 |
| `test/dll-nxvm/nxvm_hdc_port_smoke.c` · `main` | 119 | 119 |
| `test/dll-nxvm/nxvm_pcat_composition_smoke.c` · `dll_nxvm_test_pcat_composition_reset_state_matches` | 10 | 9 |
| `test/dll-nxvm/nxvm_pcat_composition_smoke.c` · `dll_nxvm_test_pcat_composition_reset_rearms_selected_machine` | 12 | 12 |
| `test/dll-raidenii/core/graphics_smoke.c` · `dll_raidenii_test_core_graphics_sprite_layers` | 64 | 68 |
| `test/dll-raidenii/product/composition_smoke.c` · `dll_raidenii_machine_images_load` | 7 | 6 |
| `test/dll-raidenii/product/composition_smoke.c` · `dll_raidenii_machine_images_board_config` | 3 | 2 |
| `test/dll-raidenii/product/composition_smoke.c` · `dll_raidenii_core_board_create` | 4 | 3 |
| `test/dll-raidenii/product/composition_smoke.c` · `lib_audio_pcm_stream_create` | 4 | 3 |
| `test/dll-raidenii/product/composition_smoke.c` · `lib_audio_pcm_stream_destroy` | 3 | 2 |
| `test/dll-raidenii/product/composition_smoke.c` · `dll_raidenii_machine_create` | 4 | 3 |
| `test/dll-raidenii/product/composition_smoke.c` · `dll_raidenii_machine_destroy` | 4 | 3 |
| `test/dll-raidenii/product/composition_smoke.c` · `dll_raidenii_machine_driver_get` | 4 | 3 |
| `test/dll-runos/integration/product/native.c` · `dll_runos_test_integration_product_wait_capture` | 5 | 5 |
| `test/dll-runos/integration/product/native.c` · `dll_runos_test_integration_product_capture_mouse` | 3 | 3 |
| `test/dll-runos/integration/product/native.c` · `dll_runos_test_integration_product_window_chord` | 9 | 9 |
| `test/dll-runos/integration/product/native.c` · `dll_runos_test_integration_product_close_and_resume` | 11 | 11 |
| `test/dll-runos/integration/product/native.c` · `dll_runos_test_integration_product_window_mode` | 12 | 11 |
| `test/dll-runos/integration/product/native.c` · `dll_runos_test_integration_product_switch_view` | 35 | 37 |
| `test/dll-runos/integration/product/native.c` · `dll_runos_test_integration_product_input_ready` | 0 | 4 |
| `test/ibmpc-hardware/board-base/board_pit_divider_smoke.c` · `ibmpc_hardware_test_board_base_pit_divider_output` | 3 | 2 |
| `test/ibmpc-hardware/board-base/qualification/machine_80286_timing_manifest_runner.c` · `ibmpc_hardware_test_board_base_qualification_timing_80286_manifest_prepare_protected_system` | 93 | 92 |
| `test/ibmpc-hardware/chips/hdc/hdc_taskfile_smoke.c` · `ibmpc_hardware_test_chips_hdc_fixture_pio_interrupts` | 50 | 51 |
| `test/ibmpc-hardware/chips/hdc/hdc_taskfile_smoke.c` · `ibmpc_hardware_test_chips_hdc_fixture_identify_capability` | 22 | 23 |
| `test/ibmpc-hardware/chips/hdc/hdc_taskfile_smoke.c` · `main` | 190 | 195 |
| `test/ibmpc-machine/backend/setup/session_ini.c` · `ibmpc_machine_test_backend_setup_ini_session_assets_present` | 6 | 5 |
| `test/ibmpc-machine/backend/setup/session_ini.c` · `ibmpc_machine_test_backend_setup_ini_session_resume` | 4 | 4 |
| `test/ibmpc-machine/backend/setup/session_ini.c` · `ibmpc_machine_test_backend_setup_ini_session_resume_until_paused` | 7 | 7 |
| `test/x86-core-soft/machine/80386_paging_smoke.c` · `x86_core_soft_test_machine_paging_test_delivered_page_fault` | 41 | 38 |
| `test/x86-core-soft/machine/80386_paging_smoke.c` · `x86_core_soft_test_machine_paging_test_valid_path` | 40 | 39 |
| `test/x86-core-soft/machine/80386_paging_smoke.c` · `x86_core_soft_test_machine_paging_test_fault` | 8 | 7 |
| `test/x86-core-soft/machine/80386_paging_smoke.c` · `x86_core_soft_test_machine_paging_test_cr3_directory_reload` | 27 | 25 |
| `test/x86-core-soft/machine/80386_paging_smoke.c` · `x86_core_soft_test_machine_paging_test_cached_translation` | 36 | 34 |
| `test/x86-core-whp/store_smoke.c` · `__wrap_WHvGetVirtualProcessorRegisters` | 6 | 4 |
| `test/x86-core-whp/store_smoke.c` · `__wrap_WHvSetVirtualProcessorRegisters` | 9 | 7 |
