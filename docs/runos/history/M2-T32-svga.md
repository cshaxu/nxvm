# M2 T32 Shared SVGA and VBE BIOS

### M2 T32 S1 SVGA contract inventory

| Field | Brief |
| --- | --- |
| Identifier Mode | New after T31 closure at 7effa45d11. |
| Admission And Approval | Owner approved the queue head and continuous S1 through S5, code complete before one integrated acceptance. |
| Objective | Freeze D/M/F/G/N/B/P in the [proposal](M2-T32-svga-proposal.md#convergence-ledger), remove App coupling from chip and firmware. |
| Non-goals | No NT6 installation, WDDM, new GPU, historical board or guest ABI changes. |
| Reference Baseline | T31 exit, T25 display and T28 releases. |
| Candidate Proposal | [Shared SVGA](M2-T32-svga-proposal.md). |
| Files And ABI Surface | x86-nxvm and RunOS source and tests, generator and documentation. Keep installed driver ABI. |
| Applicable Rules | RunOS reading set, architecture, coding, execution, documentation, source and media policies. |
| Verification | Windows scoped Shared builds, units, releases, RunOS integrations only, real guests, audit and remote. |
| Expected Markers | Same ROM and guest experience, standalone device and alternate profile. |
| Asset Needs | Five disks unchanged, Overlay only, mounted Vista x86, keep 275 GiB free. |
| Reporting Requirements | Screens, size, performance, coverage, eight areas, release and remote. |
| Stop Conditions | Missing in-scope proof, unexplained regression, asset drift, unresolved residue. |
| Exit Criteria | Freeze existing contracts and receipts before S2. |
| Original Owner Request | Shared SVGA and firmware, preserve performance, one combined delivery. |
| Similar-Issue Sweep | Include Soft link, observable board, reset, decode, teardown, add-ons and firmware callers. |

T31 exit leaves display.c, its header, scanout.c and vbe.asm identical to 5c94fbb593. Existing x64 linked image input is 8192 bytes, SHA-256 461e322856fdda9fe1bb4583bb25fcc6d8d5fb9138abfb4cc4ad2021d5e2d43d. Freeze proposal ledger at admission, initially unverified. Sole consumer uses PCI 5255:0004 slot 3, IRQ11, 16 MiB, 1920 by 1080 maximum, indexed 8, RGB565 and XRGB. Reset preserves sequence and workspace, releases the bank, clears candidate and pending flip. Decode masks visibility only. DDC, BAR, scanout, draw, firmware guest and installed Overlay checks remain with their respective layers.

## S2 through S4 implementation sequence

Owner approved one combined qualification. S2 moved the device and register tests, S3 wired borrowed raster, bank and decode lifetime, S4 moved BIOS and generator. The proposal briefs apply with shared provider delivered before the RunOS switch. S5 accepts these together. The standalone Soft fixture exercised the changed slot, ID, absent and mismatched devices and VBE 4F02. The default image digest matches exactly.

## S5 release and evidence

Baseline 7effa45d11. S1 fb335dbed3. S2 through S4 were integrated
before the single S5 qualification by owner direction. P1 Shared
8885b7f0bc, P2 runos 62d4e7ebf3, P3 NXVM 027b1edc4f.
Windows run-0f405378-f246-4d6a-9203-00e7223cd441, publication
run-4e566320-c7ee-4a56-9eb3-295a9d04f1af, preview SHA-256
63f44c022ce0d562204481d848571c53c0b730b5dc2fb89934ce4a0227b4666d.
Reconciled the 5844 inputs before delivery after isolating unrelated
optical planning edits. Verified each owner receipt and remote.

- D. The register fixture checked all depths, lane reads, invalid
  writes, pitch, immediate and deferred origins, retrace, bank limit,
  preserved and cleared pixels and restore validation on both ABIs.
- M. runos.bar checked BAR relocation, revocation of 32 MiB across
  two mappings, zero VP memory exits on instrumented pixel/control pages
  and IRQ mask, synchronization and acknowledgement. runos.guest-linear,
  draw, scanout and control passed. No new VRAM allocation or frame copy.
- F. The 8192 default bytes hash identically. Retain the T25 S23
  caller inventory for real mode, protected interfaces, state, bank,
  DDC, page flip, chain and rejected services. No extension claim.
  The second profile (1234:0010 slot 5, private discovery disabled)
  SHA-256 c2c2f897613c4928c695656da72e0a1d0a9dd650335e33300eb534ad802a770d
  ran on Soft, called the ROM, installed INT 10h and set 800x600x32
  with 4F02. Absent and mismatched devices preserved the vector.
- G. Reuse DOS caller evidence with unchanged ROM and passing DOS,
  fullscreen, linear, reset and BAR cases. Published preview with
  Windows-mounted x86 Vista DVD reached the Chinese Setup language
  screen, 56.078 wall and 21.594 CPU seconds through deliberate exit.
  No installation or Vista SP2 claim.
- N. Installed XP SP3 and Windows 2000 SP2 Overlay with existing
  RunVBE and RunGuest. No media changes. Start screenshots, maximized
  1280x649, fullscreen 1280x720 popup and restored 664x521 taskbars,
  pause and resume titles, normal window close to zero exit.
  Bare posted modifiers failed to trigger hotkeys. Used synchronized
  keyboard state on a private desktop for F, console pause and resume.
  Retain prior pointer, guest restart, final VGA and inbox fallback
  evidence with unchanged input, driver, ROM and reset policy.
  No fresh full OS reinstall, driver swap or frame-by-frame shutdown claim.
- B. Independent package and aggregate builds, Soft and WHP links,
  two ABIs, shared manifests and component verifier passed. Only RunOS
  links the production SVGA and ROM. A different test image is linked
  into the standalone fixture. No frozen tree changes.

### P and eight-area review

1. Published client seconds from CreateProcess to menu area change.
   Wall includes interactions and dwell. Exit is SC_CLOSE through process
   termination, not a guest menu confirmation. Serial, no historical
   control runs. Different observers and interactions prevent attributing
   whole-client CPU or boot differences to the device alone.

| Guest and exercise | Start | Exit | Wall | CPU |
| --- | ---: | ---: | ---: | ---: |
| XP direct pixel probe | 9.016 | 4.977 | 21.657 | 18.734 |
| XP strip probe | 8.141 | 6.283 | 22.437 | 18.203 |
| XP adaptive | 7.673 | 3.992 | 41.516 | 19.969 |
| XP settled resize | 8.324 | 4.313 | 42.500 | 20.609 |
| XP fullscreen and pause | 9.075 | 4.108 | 43.000 | 21.969 |
| SP2 direct pixel probe | 12.457 | 0.305 | 20.437 | 14.563 |
| SP2 adaptive | 12.099 | 0.267 | 42.312 | 15.813 |
| SP2 fullscreen and pause | 11.989 | 0.246 | 42.203 | 15.594 |

T30 S2 Start and exit XP 7.691/4.965, SP2 12.456/0.175.
The XP range includes the prior Start but also substantially slower
observations. Host CPU totals exceed older T30 samples. T31 added
OHCI and optical discovery before this refactor and has no matched
short baseline. No same-load regression percentage or historical-best
claim. No change to the guest image, frame cadence, mapping or pixel
loops. Keep first resize and XP wall/CPU variability visible for
matched future measurements. The performance proof here is specific
to the display path. It does not establish speed parity of every boot.

Alternating 800x600 and 664x521, 10 edges per guest, client resize
to sampled taskbar at the new extent, nearest rank p50/p95 ms.
XP 78.99/2326.73 including the first login-period edge. Subsequent
nine 62.60 to 95.00. Separate settled check four edges 81.01 to
90.49. SP2 77.87/94.13. No missing taskbars. XP first edge is
consistent with earlier login-period delays, exact cause unproven.
This measures visible geometry, not every pixel or dropped host frames.
No release counters for host drops. Reuse the unchanged scanout tests
and T25/T28 evidence for frame comparison and idle limitations.

2. Same lexical C/H review of touched files, production total 513 to
   526 peak 44 unchanged, tests 84 to 114 peak 10 unchanged. Board
   extended write 14 to 3 plus chip 13. The extra decisions separate
   mapping changes from register acceptance. Primary write 11 to 8 plus
   9 includes independent board-only and chip lane contracts. One state,
   no per-pixel dispatch. See inventory below.
3. One SVGA state and borrowed raster per device. PCI and PIC stay
   with the App. Shared BIOS assembly is separate from live guest state.
4. App production +81/-1368, tests +43/-43. Shared production
   +1399/-6, tests +167/-1 including relocated files and manifests.
   Across src +350/-244, test +210/-44 with rename detection. The old
   tools recipe is gone. Guest data validated at register writes.
5. Device depends on Types. No reverse App include or host handles.
   Profile-selected NASM, guest drivers and display policy stay separate.
6. Mirrored tests distinguish guest call, chip state, PCI and UI ownership.
   560 unit, 2 check, 21 RunOS integration executions in release logs.
   Focused compilation and two fixture probes preceded qualification.
7. One 81.107 s Windows run. Build 32.390 s with overlapping x86/x64
   jobs (22.000 and 32.164 s), tests 36.241 s, publication 0.315 s.
   Reused cached objects. 13 PC binaries plus preview, no arcade refresh.
8. Same chip and package contracts across both host widths. The optional
   register service and workspace are selected by profile. No change to
   existing boards. No helper thread, mirrored GUI state or driver copy.

Mount released, slot empty, five approved disks. Both installed SHA-256
values unchanged against T31, O free 283.80 GiB after cleanup.

### Function decision inventory

- src/app-runos/board/display.c | map_bank 2 -> -, decode_changed 3 -> 3, fits 4 -> -, valid_mode 7 -> -, valid_restore 4 -> -, extended_read 6 -> 1, extended_write 14 -> 3, runos_display_retrace 2 -> -, pixels_query 2 -> 2, pixel_address 1 -> 1, set_mode 5 -> -, runos_display_viewport 2 -> 2, port_read 6 -> 4, port_write 11 -> 8, runos_display_install 6 -> 6, runos_display_reset 1 -> 1, runos_display_raster 3 -> 2
- src/app-runos/firmware/firmware.c | runos_firmware_install 11 -> 11
- src/app-runos/machine/console.c | frame_error 1 -> 1, runos_capture 31 -> 31
- src/app-runos/machine/driver.c | failed 4 -> 4, run 44 -> 44
- src/app-runos/machine/scanout.c | runos_viewport_ready 4 -> 4, rgb565 1 -> 1, packed_row 7 -> 7, same_row 6 -> 6, runos_scanout 15 -> 15
- src/app-runos/machine/session.c | runos_session 25 -> 25
- src/app-runos/product/controls.c | note_viewport 5 -> 5
- src/app-runos/product/main.c | interactive 2 -> 2
- src/x86-nxvm/chips/svga/svga.c | fits - -> 4, valid_mode - -> 7, valid_restore - -> 4, x86_svga_extended_read - -> 6, x86_svga_extended_write - -> 13, x86_svga_retrace - -> 2, set_mode - -> 4, x86_svga_reset - -> 1, x86_svga_read - -> 4, x86_svga_write - -> 9, x86_svga_window - -> 2, x86_svga_view - -> 3
- test/app-runos/firmware/ddc.c | main 10 -> 10
- test/app-runos/integration/machine/bar.c | runos_check_bar 7 -> 7
- test/app-runos/machine/draw.c | verify_row 4 -> 4, formats 1 -> 1, packed_colors 6 -> 6, sparse_rows 7 -> 7
- test/app-runos/machine/scanout.c | capture 3 -> 3, handoff 1 -> 1, viewport 1 -> 1, pacing 5 -> 5, keyboard_pacing 6 -> 6, main 3 -> 3
- test/x86-nxvm/chips/svga/registers_smoke.c | check_mode - -> 9, main - -> 6
- test/x86-nxvm/firmware/vbe/boot_smoke.c | read_io - -> 7, write_io - -> 3, exercise - -> 4, main - -> 1

## Release brief

### M2 T32 S5 combined release qualification

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S1 fb335dbed3 and the integrated S2 device, S3 aperture and S4 ROM changes. |
| Admission And Approval | Owner approved the queue head and continuous S1 through S5, code complete before one integrated acceptance. |
| Objective | Freeze D/M/F/G/N/B/P in the [proposal](M2-T32-svga-proposal.md#convergence-ledger), remove App coupling from chip and firmware. |
| Non-goals | No NT6 installation, WDDM, new GPU, historical board or guest ABI changes. |
| Reference Baseline | T31 exit, T25 display and T28 releases. |
| Candidate Proposal | [Shared SVGA](M2-T32-svga-proposal.md). |
| Files And ABI Surface | x86-nxvm and RunOS source and tests, generator and documentation. Keep installed driver ABI. |
| Applicable Rules | RunOS reading set, architecture, coding, execution, documentation, source and media policies. |
| Verification | Windows scoped Shared builds, units, releases, RunOS integrations only, real guests, audit and remote. |
| Expected Markers | Same ROM and guest experience, standalone device and alternate profile. |
| Asset Needs | Five disks unchanged, Overlay only, mounted Vista x86, keep 275 GiB free. |
| Reporting Requirements | Screens, size, performance, coverage, eight areas, release and remote. |
| Stop Conditions | Missing in-scope proof, unexplained regression, asset drift, unresolved residue. |
| Exit Criteria | Reconcile all ledger rows, review and push the integrated release. |
| Original Owner Request | Shared SVGA and firmware, preserve performance, one combined delivery. |
| Similar-Issue Sweep | Include Soft link, observable board, reset, decode, teardown, add-ons and firmware callers. |

## Disposition

T32 SVGA device and firmware extraction delivered after 027b1edc4f. Preserve the performance evidence limits above. No new guest or speed claim.

### M2 T32 S6 Shared display receiver synchronization

| Field | Brief |
| --- | --- |
| Identifier Mode | Corrective after S5 at a6608994bd, no successor admitted. |
| Admission And Approval | Owner reopened T32 for the ten-tree import and the two waiting proposals. |
| Objective | Audit SoftPC 61d562fa, import unchanged, reconcile all receivers and retain SVGA delivery. |
| Non-goals | No storage implementation, guest driver, disk, Linux build or independent KVM policy changes. |
| Reference Baseline | S5 and SoftPC f24801f8. |
| Candidate Proposal | [Shared SVGA](M2-T32-svga-proposal.md) with owner-directed receiver update. |
| Files And ABI Surface | Ten shared trees, baseline, affected callers, checks, releases and RunOS planning records. |
| Applicable Rules | RunOS reading set, source and media rules, shared architecture, coding, documentation and execution. |
| Verification | Audit manifests, dependencies and ABI, integrated Windows Large once, RunOS integrations only. |
| Expected Markers | Matching trees, passing affected checks and releases, correct frame and input delivery. |
| Asset Needs | Preserve five local disks, use Overlay, keep 275 GiB free. |
| Reporting Requirements | Scope, eight review gates, timing, size, evidence, remaining limits and remote. |
| Stop Conditions | Drift, conflicting changes, missing coverage or unsafe asset use. |
| Exit Criteria | Reconcile ten identities, receiver builds, publication and actual remote. |
| Original Owner Request | Reopen T32, include planning drafts and audit and import the ten SoftPC trees. |
| Similar-Issue Sweep | Trace all providers, input origins, console publications, window callbacks and checker dependencies. |

### S6 synchronization baseline

SoftPC main 61d562fa3fd14e08e8c43bf8220063135d27f418 matched the
remote at selection. All ten tracked trees match, 404 Git blobs and
394 SHA-256 manifest entries. No foreign build input. S5 remains
the device and firmware baseline. The two waiting proposals are
independent. Neither storage task is admitted here.

### S6 acceptance and eight-area review

1. Release measurements. Installed XP SP3 and Windows 2000 SP2 in
   Overlay, serial private desktops, 664x521. A posted Windows key
   did not demonstrate a menu on either guest. Both Ctrl+Esc captures
   showed the Start menu. Escape then SC_CLOSE returned status zero
   in 3.625 and 0.297 s respectively (elapsed from close request).
   Earlier desktop-only closes took 4.281 and 0.312 s. Fixed observation
   delays of 19 and 24 s preclude startup speed claims. No guest changes.
2. Complexity. Against S5, changed production decisions 1462 to 1447,
   peak score 33 to 29. Test decisions 1930 to 1983, peak 46 to 37.
   The executor splits command handling. New branches cover explicit
   state mapping requirements, input attribution and native lifetime
   failures. Both new product maps score one. See the lexical ledger.
3. Ownership. Lib owns native Window, capture and Console effects.
   KVM owns portable layout, input origin and frame content sequences.
   Emulator applies presentation and lifecycle actions. PC Product
   supplies the mapping for its callers. Each independent Product
   supplies its own mapping, retaining MyNES cartridge semantics.
4. Simplicity. Rename-aware C/H changes in production +1689/-1614
   and tests +5448/-4402. RunOS production +17/-1 and tests unchanged.
   No compatibility shim, new thread or second routing mechanism.
   Keep required monitor callbacks and paired state-read hooks.
5. Layers. Native link checks and mouse lock inventory follow Lib.
   The linear probe passes delivery separately from options. Source
   identity now travels in origin. No native window types in App input
   policy. Shared fixtures retain named owners and allowed consumers.
6. Test scope. Windows Large run-d028241b-e1a2-4f81-9a68-424b364c8fa9
   passed 1385 unit selections, 38 checks and 21 RunOS integrations.
   101 JUnit batches with 1361 cases, 83 additional covered selections.
   No verifier history reuse. 145 unrelated integrations excluded.
7. Efficiency. Initial configuration run-b01c46ef-d57d-4719-aa14-3d18d7440cf3
   found the renamed capture target. Retained its stack setting.
   Run-721a2f74-c40a-436b-8c85-3b819b8f21c9 built in 274.095 s,
   discovery 60.436 s, then rejected a moved fixture in the extended
   repository check. Updated registrations and negative probes. The
   changed repository CMake files invalidate the fixed recovery key.
   Final eight-slot delivery 142.602 s includes cached build 11.817,
   discovery 1.318, publication 0.398 and tests 115.744. Preserve
   receipts and caches. Retired owned scratch after exporting two
   menu images. Free space stayed above the 275 GiB floor at checks.
8. Symmetry. Both widths and all 17 formal products plus the RunOS
   preview published. No Linux build. No change to the guest ABI,
   ACPI shutdown policy, SVGA registers or the boot sequence.

### S6 lexical ledger

Same C/H source scan on both sides of a6608994bd to S6 for changed
function bodies. Count one plus if, loop, case, conditional and
short-circuit operators. Compare per file with moves shown separately.
Exclude comments, literals and preprocessing lines. Source metric across
platforms, not compiled path coverage. A dash marks absence.

- src/app-mynes/machine/driver.c | machine_driver_deliver_input 14 -> 14
- src/app-myob300/ob300_board.c | myob300_board_handle_power_input 9 -> 9
- src/app-myraidenii/product/composition.c | myraidenii_product_run 9 -> 9, myraidenii_product_map_state - -> 1
- src/app-runos/product/main.c | interactive 2 -> 2, runos_map_state - -> 1
- src/emulator/control/control.c | emulator_control_write 1 -> 9, emulator_control_request_line 1 -> 1, emulator_control_cancel_line 1 -> 1
- src/emulator/control/control_interface.h | emulator_control_console - -> 1
- src/emulator/machine/input_queue.c | emulator_machine_input_queue_clear 1 -> 1
- src/emulator/machine/machine.c | emulator_machine_invalidate_published_frame 1 -> -, emulator_machine_complete_request 2 -> -, emulator_machine_wait_request 4 -> 4, emulator_machine_service_media 3 -> 3, emulator_machine_service_debug 9 -> 9, emulator_machine_service_state_read 10 -> 8, emulator_machine_complete_state_read 2 -> 2, emulator_machine_submit_request 5 -> 5, emulator_machine_finish_requests 6 -> 6, emulator_machine_executor_event 33 -> 25, emulator_machine_begin_cold_run 1 -> -, emulator_machine_schedule_cold_run 5 -> -, emulator_machine_service_state_write 5 -> 3, emulator_machine_worker 30 -> 29, emulator_machine_create 22 -> 21, emulator_machine_start 1 -> 3, emulator_machine_debug_cancel 3 -> 3, emulator_machine_pause 3 -> 2, emulator_machine_resume 4 -> 2, emulator_machine_stop 5 -> 3, emulator_machine_reset 7 -> 6, emulator_machine_set_removable_media 9 -> 9, emulator_machine_read_state 6 -> 7, emulator_machine_write_state 6 -> 7, emulator_machine_debug_execute_with_lease 19 -> 19, emulator_machine_shutdown 6 -> 4, emulator_machine_destroy 3 -> 3, emulator_machine_signal - -> 2, emulator_machine_wait_paused - -> 9, emulator_machine_begin_run - -> 2, emulator_machine_leave_pause - -> 1, emulator_machine_request_stop - -> 2
- src/emulator/product/composition.c | emulator_product_machine_state 6 -> -, emulator_product_machine_state_completed 1 -> 1, emulator_product_compose_session 3 -> 3, emulator_product_run 15 -> 16
- src/emulator/product/monitor.c | emulator_product_monitor_clear_result 2 -> 2, emulator_product_monitor_message 2 -> 1, emulator_product_monitor_set_prompt 4 -> 3, emulator_product_monitor_request_lifecycle 3 -> 3, emulator_product_monitor_provider_open 4 -> 2, emulator_product_monitor_provider_reject_line 1 -> 2, emulator_product_monitor_provider_submit_line 19 -> 20, emulator_product_monitor_provider_note_runtime 13 -> 13, emulator_product_monitor_append_rows 15 -> 11, emulator_product_monitor_help - -> 3
- src/emulator/session/control.c | emulator_session_queue_latch_failure 2 -> -, emulator_session_queue_push_required 2 -> -, emulator_session_queue_push 12 -> -, emulator_session_queue_initialize 4 -> -, emulator_session_queue_dispose 1 -> -, emulator_session_queue_push_kvm_for_run 2 -> -, emulator_session_queue_push_monitor_line 1 -> -, emulator_session_queue_push_console_failed 1 -> -, emulator_session_queue_push_runtime_completed 1 -> -, emulator_session_queue_push_frame_completed 1 -> -, emulator_session_queue_push_component_completed 1 -> -, emulator_session_queue_push_broker_completed 1 -> -, emulator_session_queue_push_kvm_delivery_failed 1 -> -, emulator_session_queue_take 8 -> -, emulator_session_accept_kvm_event 11 -> -, emulator_session_forget_pressed 7 -> -, emulator_session_remember_pressed 2 -> -, emulator_session_release_mouse 3 -> -, emulator_session_release_source 7 -> -, emulator_session_character 12 -> -, emulator_session_dispatch_key 8 -> -, emulator_session_dispatch_input 12 -> -
- src/emulator/session/control_state.c | emulator_session_state_initialize 1 -> -, emulator_session_state_note_window_close 1 -> -, emulator_session_state_note_runtime 11 -> -, emulator_session_state_note_frame 2 -> -, emulator_session_state_note_window 3 -> -, emulator_session_state_note_vm_console 3 -> -, emulator_session_state_note_current_console 4 -> -, emulator_session_state_take_action 2 -> -, emulator_session_state_monitor_is_current 3 -> -, emulator_session_state_frame_targets_ready 7 -> -, emulator_session_state_desired 3 -> -, emulator_session_state_next_action 12 -> -
- src/emulator/session/control_state.h | emulator_session_frame_is_newer 4 -> -
- src/emulator/session/event_queue.c | emulator_session_queue_latch_failure - -> 2, emulator_session_queue_push_required - -> 2, emulator_session_queue_push - -> 12, emulator_session_queue_initialize - -> 4, emulator_session_queue_dispose - -> 1, emulator_session_queue_push_kvm_for_run - -> 2, emulator_session_queue_push_monitor_line - -> 1, emulator_session_queue_push_console_failed - -> 1, emulator_session_queue_push_runtime_completed - -> 1, emulator_session_queue_push_frame_completed - -> 1, emulator_session_queue_push_component_completed - -> 1, emulator_session_queue_push_broker_completed - -> 1, emulator_session_queue_push_kvm_delivery_failed - -> 1, emulator_session_queue_take - -> 8, emulator_session_accept_kvm_event - -> 11, emulator_session_forget_pressed - -> 7, emulator_session_remember_pressed - -> 2, emulator_session_release_mouse - -> 3, emulator_session_release_source - -> 7, emulator_session_character - -> 12, emulator_session_dispatch_key - -> 8, emulator_session_dispatch_input - -> 12
- src/emulator/session/presentation.c | emulator_presentation_input 2 -> 1, emulator_presentation_monitor_receive 5 -> 4, emulator_presentation_emit_component 2 -> 2, emulator_presentation_emit_broker 2 -> 2, emulator_presentation_bind_input 1 -> -, emulator_presentation_create 11 -> 11, emulator_presentation_destroy 3 -> 3, emulator_presentation_apply_action 18 -> 18, emulator_presentation_publish_frame 16 -> 7, emulator_presentation_request_monitor_line 2 -> 2, emulator_presentation_cancel_monitor_line 2 -> 2
- src/emulator/session/presentation_plan.c | emulator_session_derive_presentation 8 -> -
- src/emulator/session/presentation_state.c | emulator_session_state_initialize - -> 1, emulator_session_state_note_window_close - -> 1, emulator_session_state_note_runtime - -> 11, emulator_session_state_note_frame - -> 2, emulator_session_state_note_window - -> 3, emulator_session_state_note_vm_console - -> 3, emulator_session_state_note_current_console - -> 4, emulator_session_state_take_action - -> 2, emulator_session_state_monitor_is_current - -> 3, emulator_session_state_frame_targets_ready - -> 7, emulator_session_state_desired - -> 6, emulator_session_state_next_action - -> 2
- src/emulator/session/presentation_state.h | emulator_session_frame_is_newer - -> 4
- src/emulator/session/session.c | emulator_session_dispatch_request 7 -> 6, emulator_session_write_text 10 -> -, emulator_session_append_pending_text 5 -> -, emulator_session_result_gap 5 -> -, emulator_session_note_prompt 3 -> 2, emulator_session_arm_if_ready 14 -> 11, emulator_session_apply_result 18 -> 13, emulator_session_drive 8 -> 7, emulator_session_handle_kvm_input 15 -> 16, emulator_session_process_completed 7 -> 7, emulator_session_create 11 -> 15, emulator_session_enqueue_presentation_event 10 -> 9, emulator_session_run 26 -> 22, emulator_session_output - -> 5, emulator_session_begin_output - -> 4, emulator_session_kvm_only - -> 4, emulator_session_submit_line - -> 3
- src/kvm/base/component.c | kvm_component_report_failure 3 -> 3, kvm_component_initialize 2 -> 2, kvm_component_emit_to 3 -> 3, kvm_component_emit 1 -> 1, kvm_component_reset_input 3 -> 3, kvm_component_acknowledge 3 -> 3, kvm_component_retire 3 -> 3
- src/kvm/base/frame_exchange.c | kvm_frame_exchange_take 6 -> 6
- src/kvm/base/mailbox.c | kvm_component_mailboxes_take_frame 2 -> 2
- src/kvm/base/publisher.c | invalidate 1 -> 1, capture 13 -> 15, kvm_publisher_output 1 -> 1, kvm_publisher_console_sequence - -> 1
- src/kvm/console/console.c | kvm_console_create 10 -> 11
- src/kvm/console/linux/component.c | kvm_console_platform_start 1 -> -, kvm_console_platform_join 1 -> -
- src/kvm/console/win32/component.c | kvm_console_worker 1 -> -, kvm_console_platform_start 2 -> -, kvm_console_platform_join 4 -> -
- src/kvm/console/worker.c | kvm_console_run 6 -> 7, kvm_console_worker_start 3 -> 2, kvm_console_worker_join 3 -> 3
- src/kvm/session/hotkey.c | kvm_session_classify_hotkey - -> 4
- src/kvm/session/presentation.c | kvm_session_next_action - -> 11
- src/kvm/session/session.c | kvm_session_create_window 4 -> 4, kvm_session_create_console 2 -> 2, kvm_session_handle_hotkey 8 -> 9, kvm_session_publish_frame 10 -> 11
- src/kvm/session/session_interface.h | kvm_session_route_for - -> 7
- src/kvm/window/events.c | running - -> 1, failure - -> 1, retire - -> 1, handle_signal - -> 10, motion - -> 7, initial_bounds - -> 1, sizing - -> 8, kvm_window_start - -> 1
- src/kvm/window/geometry.c | kvm_window_map_dirty_rect 5 -> 5, kvm_window_fit_outer_rect 2 -> 2, kvm_window_fit_client_size 9 -> 9, kvm_window_cursor_rects 12 -> 12, kvm_window_cursor_rect 2 -> 2, kvm_window_constrain_sizing 18 -> 18
- src/kvm/window/layout.c | remember_scale 6 -> 6, kvm_window_end_move 4 -> 4, kvm_window_enforce_aspect 17 -> 17, kvm_window_size_changed 9 -> 9, kvm_window_resize_client 21 -> 21, maximize 4 -> 4, kvm_window_zoom 8 -> 8
- src/kvm/window/linux/component.c | kvm_window_platform_start 1 -> -, kvm_window_platform_join 1 -> -
- src/kvm/window/presentation.c | kvm_window_display_rect 10 -> 10, kvm_window_display_cursor 2 -> 2, kvm_window_advance_cursor_blink 3 -> 3, kvm_window_prepare_paint 6 -> 6, kvm_window_present 15 -> 15
- src/kvm/window/render.c | kvm_window_render_graphics 13 -> 13, draw_scan 11 -> 11, raster_strip 6 -> 6, kvm_window_render_text 17 -> 17, kvm_window_render_frame 4 -> 4
- src/kvm/window/win32/component.c | kvm_window_platform_title 2 -> -, win32_window_context 1 -> -, win32_window_create_transparent_cursor 1 -> -, win32_window_set_client_cursor 3 -> -, kvm_window_platform_viewport 6 -> -, win32_window_transition 2 -> -, win32_window_mouse 7 -> -, kvm_window_platform_release 2 -> -, kvm_window_platform_capture 2 -> -, kvm_window_platform_ticks 1 -> -, kvm_window_platform_focus 2 -> -, kvm_window_platform_timer 2 -> -, kvm_window_platform_notify 3 -> -, win32_window_update_clip 2 -> -, win32_window_drain_mailboxes 5 -> -, win32_window_management 24 -> -, win32_window_pointer 16 -> -, win32_window_proc 26 -> -, kvm_window_platform_destroy 8 -> -, kvm_window_worker 15 -> -, kvm_window_platform_start 10 -> -, kvm_window_platform_join 8 -> -
- src/kvm/window/win32/geometry.c | kvm_window_platform_bounds 6 -> -, kvm_win32_snap_state 4 -> -, kvm_window_platform_metrics 1 -> -, kvm_window_platform_snap 2 -> -, kvm_window_platform_restore 2 -> -, kvm_window_platform_work_area 3 -> -, kvm_window_platform_place 5 -> -, kvm_window_platform_border 2 -> -, kvm_win32_constrain_sizing 7 -> -, kvm_window_platform_measure 2 -> -, win32_window_enter_fullscreen 5 -> -, win32_window_leave_fullscreen 4 -> -, kvm_window_platform_set_fullscreen 2 -> -, win32_window_initial_bounds 8 -> -
- src/kvm/window/win32/geometry.h | kvm_win32_rect_value 1 -> -, kvm_win32_rect_store 1 -> -
- src/kvm/window/win32/input.c | kvm_window_modifiers_from_key_state 4 -> -, kvm_window_keyboard_flags_from_lparam 2 -> -
- src/kvm/window/win32/mouse.c | mouse_registration 9 -> -, mouse_bind 10 -> -, same_bounds 4 -> -, kvm_win32_mouse_release 8 -> -, kvm_win32_mouse_refresh_bounds 10 -> -, kvm_win32_mouse_capture 11 -> -, kvm_win32_mouse_move 23 -> -
- src/kvm/window/win32/presentation.c | win32_window_destroy_surface 9 -> -, win32_window_ensure_surface 12 -> -, kvm_window_platform_raster 10 -> -, kvm_window_platform_surface 2 -> -, kvm_window_platform_pixels 3 -> -, kvm_window_platform_origin 2 -> -, win32_window_begin_sizing 2 -> -, kvm_window_platform_damage 4 -> -, win32_window_paint 14 -> -, win32_window_present 5 -> -
- src/kvm/window/window.c | kvm_window_component_stop 1 -> 1, kvm_window_create 11 -> 12, kvm_window_take_viewport 5 -> 5, kvm_window_source_identity 1 -> 1
- src/kvm/window/worker.c | kvm_window_deliver_normalized 5 -> 5, kvm_window_key 1 -> 1, kvm_window_start_cursor 2 -> 2, kvm_window_worker_prepare 3 -> 3, kvm_window_worker_finish 1 -> -, kvm_window_capture 3 -> 3, kvm_window_report_viewport 8 -> 8, kvm_window_set_frozen_state 8 -> 8, kvm_window_set_fullscreen_state 5 -> 5, kvm_window_consume_mailboxes 12 -> 12, kvm_window_drop_capture 1 -> 1, kvm_window_lose_focus 2 -> 2, kvm_window_button 7 -> 7, kvm_window_wheel 3 -> 3, kvm_window_reset_blink 1 -> 1, kvm_window_consume_frame 21 -> 21, kvm_window_release_capture - -> 2
- src/lib/base/linux/sync.c | base_sync_platform_task_join 3 -> 4, base_sync_platform_task_destroy 1 -> 1
- src/lib/base/sync.c | base_sync_task_join 2 -> 2, base_sync_task_destroy 4 -> 4, base_sync_task_reap - -> 2
- src/lib/base/win32/sync.c | base_sync_platform_task_join 2 -> 3, base_sync_platform_task_destroy 1 -> 2
- src/lib/console-broker/console.c | console_broker_attach 1 -> 1, console_broker_notify 1 -> 1, console_broker_activate_bound 3 -> 3, console_broker_valid_target 3 -> 3, console_broker_create 9 -> 9, console_broker_replace_locked 11 -> 11, console_broker_replace 5 -> 5, console_broker_line_binding_matches_locked 3 -> 3, console_broker_request_cooked_line 4 -> 4, console_broker_cancel_cooked_line 6 -> 6, console_broker_destroy 3 -> 3
- src/lib/console-broker/console_backend.h | console_broker_bound 2 -> -
- src/lib/console-broker/input.c | console_broker_append_line 6 -> -, console_broker_finish_line 2 -> -, console_broker_key 1 -> -, console_broker_mouse 1 -> -, console_broker_control 1 -> -, console_broker_reset 1 -> -, console_broker_redraw 1 -> -, console_broker_failure 1 -> -
- src/lib/console-broker/linux/console.c | console_broker_request_focus 1 -> -, console_broker_backend_create 1 -> -, console_broker_backend_destroy 2 -> -, console_broker_backend_request_cooked_line 1 -> -, console_broker_backend_cancel_cooked_line 2 -> -, console_broker_backend_prepare 1 -> -, console_broker_backend_activate 1 -> -, console_broker_backend_deactivate 1 -> -, console_broker_backend_lock_output 1 -> -, console_broker_backend_unlock_output 1 -> -, console_broker_backend_write_bound 1 -> -, console_broker_backend_write_text_frame_bound 1 -> -
- src/lib/console-broker/win32/console.c | console_broker_backend_create 8 -> -, console_broker_backend_destroy 12 -> -, console_broker_request_focus 3 -> -, console_broker_prepare_output 6 -> -, console_broker_backend_prepare 4 -> -, console_broker_backend_activate 10 -> -, console_broker_backend_deactivate 9 -> -
- src/lib/console-broker/win32/output.c | console_broker_colorref_from_rgb 1 -> -, console_broker_fit_viewport 11 -> -, console_broker_apply_display 16 -> -, console_broker_ensure_text_surface 13 -> -, console_broker_select_output 10 -> -, console_broker_backend_lock_output 1 -> -, console_broker_backend_unlock_output 1 -> -, console_broker_backend_write_bound 9 -> -, console_broker_prepare_surface_locked 7 -> -, console_broker_write_cells_locked 15 -> -, console_broker_write_cursor_locked 10 -> -, console_broker_write_text_frame_locked 8 -> -, console_broker_backend_write_text_frame_bound 4 -> -
- src/lib/console-broker/win32/reader.c | console_broker_emit_key 1 -> -, console_broker_emit_mouse 3 -> -, console_broker_reader_failed 2 -> -, console_broker_deliver_line 5 -> -, console_broker_read_line 6 -> -, console_broker_read_raw 13 -> -, console_broker_reader 2 -> -, console_broker_start_reader 3 -> -, console_broker_backend_request_cooked_line 6 -> -, console_broker_retire_reader 14 -> -, console_broker_backend_cancel_cooked_line 5 -> -
- src/lib/console/backend_interface.h | lib_console_bound - -> 2
- src/lib/console/input.c | lib_console_append_line - -> 6, lib_console_finish_line - -> 2, lib_console_key - -> 1, lib_console_mouse - -> 1, lib_console_control - -> 1, lib_console_reset - -> 1, lib_console_redraw - -> 1, lib_console_failure - -> 1
- src/lib/console/linux/console.c | lib_console_request_focus - -> 1, lib_console_backend_create - -> 1, lib_console_backend_destroy - -> 2, lib_console_backend_request_cooked_line - -> 1, lib_console_backend_cancel_cooked_line - -> 2, lib_console_backend_prepare - -> 1, lib_console_backend_activate - -> 1, lib_console_backend_deactivate - -> 1, lib_console_backend_lock_output - -> 1, lib_console_backend_unlock_output - -> 1, lib_console_backend_write_bound - -> 1, lib_console_backend_write_text_frame_bound - -> 1
- src/lib/console/win32/console.c | lib_console_backend_create - -> 8, lib_console_backend_destroy - -> 12, lib_console_request_focus - -> 3, lib_console_prepare_output - -> 6, lib_console_backend_prepare - -> 4, lib_console_backend_activate - -> 10, lib_console_backend_deactivate - -> 9
- src/lib/console/win32/output.c | lib_console_colorref_from_rgb - -> 1, lib_console_fit_viewport - -> 11, lib_console_apply_display - -> 16, lib_console_ensure_text_surface - -> 13, lib_console_select_output - -> 10, lib_console_backend_lock_output - -> 1, lib_console_backend_unlock_output - -> 1, lib_console_backend_write_bound - -> 9, lib_console_prepare_surface_locked - -> 7, lib_console_write_cells_locked - -> 15, lib_console_write_cursor_locked - -> 10, lib_console_write_text_frame_locked - -> 8, lib_console_backend_write_text_frame_bound - -> 4
- src/lib/console/win32/reader.c | lib_console_emit_key - -> 1, lib_console_emit_mouse - -> 3, lib_console_reader_failed - -> 2, lib_console_deliver_line - -> 5, lib_console_read_line - -> 6, lib_console_read_raw - -> 13, lib_console_reader - -> 2, lib_console_start_reader - -> 3, lib_console_backend_request_cooked_line - -> 6, lib_console_retire_reader - -> 14, lib_console_backend_cancel_cooked_line - -> 5
- src/lib/window/linux/component.c | lib_window_start - -> 1, lib_window_join - -> 1
- src/lib/window/win32/component.c | lib_window_title - -> 2, win32_window_context - -> 1, win32_window_create_transparent_cursor - -> 1, win32_window_set_client_cursor - -> 3, lib_window_viewport - -> 6, win32_window_transition - -> 2, lib_window_post_motion - -> 1, lib_window_release - -> 1, lib_window_capture - -> 2, lib_window_ticks - -> 1, lib_window_focus - -> 2, lib_window_timer - -> 2, lib_window_notify - -> 3, win32_window_update_clip - -> 2, win32_window_dispatch_wake - -> 5, win32_window_management - -> 20, win32_window_pointer - -> 16, win32_window_proc - -> 27, win32_window_destroy - -> 8, win32_window_worker - -> 16, lib_window_start - -> 10, lib_window_join - -> 8
- src/lib/window/win32/geometry.c | lib_window_bounds - -> 6, lib_win32_snap_state - -> 4, lib_window_get_metrics - -> 1, lib_window_get_snap - -> 2, lib_window_restore - -> 2, lib_window_work_area - -> 3, lib_window_place - -> 5, lib_window_border - -> 2, lib_win32_constrain_sizing - -> 8, lib_window_measure - -> 2, win32_window_enter_fullscreen - -> 5, win32_window_leave_fullscreen - -> 4, lib_window_set_fullscreen - -> 2, win32_window_initial_bounds - -> 5
- src/lib/window/win32/geometry.h | lib_win32_rect_value - -> 1, lib_win32_rect_store - -> 1
- src/lib/window/win32/input.c | win32_window_modifiers_from_key_state - -> 4, win32_window_keyboard_flags_from_lparam - -> 2
- src/lib/window/win32/mouse.c | mouse_registration - -> 9, mouse_bind - -> 10, same_bounds - -> 4, lib_win32_mouse_release - -> 8, lib_win32_mouse_refresh_bounds - -> 10, lib_win32_mouse_capture - -> 11, lib_win32_mouse_move - -> 23
- src/lib/window/win32/presentation.c | win32_window_destroy_surface - -> 9, win32_window_ensure_surface - -> 12, lib_window_raster - -> 10, lib_window_surface - -> 2, lib_window_pixels - -> 3, lib_window_origin - -> 2, lib_window_begin_sizing - -> 3, lib_window_damage - -> 4, win32_window_paint - -> 14, win32_window_present - -> 5
- src/x86-ibmpc/product/entry.c | x86_ibmpc_product_run 4 -> 4, x86_ibmpc_product_map_state - -> 1
- test/app-mynes/diagnostic/controller_input_probe.c | probe 37 -> 37
- test/app-mynes/integration/controller_rom_smoke.c | main 5 -> 5
- test/app-mynes/integration/motion_rom_smoke.c | prove_console 3 -> 3, main 3 -> 3
- test/app-mynes/integration/snapshot_transaction_smoke.c | run_and_check 5 -> 5
- test/app-mynes/integration/visual_rom_smoke.c | prove_window 3 -> 3, prove_console 3 -> 3
- test/app-mynes/unit/machine/media_failure_contract_smoke.c | main 20 -> 20
- test/app-myob300/unit/board_smoke.c | test_machine 8 -> 8
- test/app-nxvm/diagnostic/linear/window.c | probe_window 10 -> 10
- test/emulator/control/control_smoke.c | write_text 4 -> 4, console_broker_request_cooked_line 3 -> 3, main 8 -> 9, check_output - -> 3
- test/emulator/machine/input_queue_capacity_smoke.c | main 3 -> 4
- test/emulator/machine/input_queue_ownership_smoke.c | main 2 -> 3
- test/emulator/machine/machine_wait_smoke.c | register_pending 6 -> 6, idle_wait 12 -> 12, paused_wait 20 -> 21, reset 2 -> 2, run 17 -> 18, capture_frame 2 -> 2, state 17 -> 15, check_request_failures 23 -> 28, check 32 -> 31, check_publication 1 -> 1, check_debug 21 -> 21, unexpected_write - -> 1, unexpected_read - -> 1
- test/emulator/product/composition_smoke.c | emulator_machine_shutdown 1 -> 1, emulator_machine_set_state_sink 1 -> 1, emulator_session_enqueue_runtime_completed 3 -> 3, composition_run_formats_app_opening 3 -> 6, map_state - -> 3, check_public_teardown - -> 12
- test/emulator/product/monitor_smoke.c | text_format 9 -> 9, provider_contract 27 -> 29, lifecycle_contract 5 -> 8, reject_start - -> 2
- test/emulator/session/control_reconciler_smoke.c | expect_release 6 -> 7, check_drag_handoff 4 -> 4, main 4 -> 4
- test/emulator/session/control_state_matrix_smoke.c | complete_window 1 -> 1, complete_vm_console 1 -> 1, test_console_text_to_graphics_monitor 2 -> 2, test_window_pause_stop_and_close 1 -> 1, test_reset_completion_restores_paused_view 1 -> 1, test_stopped_restore_paused_does_not_create_window 1 -> 1, test_nonrunning_missing_window_never_creates 3 -> 3
- test/emulator/session/physical_key_identity_smoke.c | receive 3 -> 4, dispatch 1 -> 1, check 5 -> 5, check_sources 3 -> 3, check_input_reset 5 -> 5, receive_text 2 -> 3, check_text 2 -> 2, check_capacity 14 -> 14
- test/emulator/session/presentation_plan_smoke.c | main 2 -> 2
- test/emulator/session/presentation_smoke.c | emulator_control_request_line 1 -> 1, emulator_control_cancel_line 1 -> 1, emulator_control_write 2 -> 2, kvm_window_create 1 -> 1, check_hotkeys 10 -> 10, kvm_console_create 1 -> 1, console_broker_create 2 -> 2, console_broker_request_focus 1 -> -, console_broker_replace 1 -> 1, receive 6 -> 6, input_worker 2 -> 3, check_destroy 4 -> 4, publish_ui 2 -> 2, check_initial_fullscreen_failure 2 -> 2, main 46 -> 36, lib_console_request_focus - -> 1, fill - -> 2, check_monitor - -> 7, check_input_handoff - -> 7
- test/emulator/session/reconciler_smoke.c | main 3 -> 3
- test/emulator/session/session_frame_smoke.c | emulator_presentation_set_run_generation 1 -> 2, emulator_presentation_apply_action 1 -> 1, emulator_presentation_publish_frame 6 -> 7, check_window_control 5 -> 5, main 18 -> 20
- test/emulator/session/session_monitor_smoke.c | emulator_presentation_request_monitor_line 3 -> 3, emulator_presentation_apply_action 1 -> 1, emulator_presentation_publish_frame 1 -> 1, public_session_contract 44 -> 11, check_window_close 8 -> 10, main 22 -> 28, exit_at_open - -> 1, product_hotkey - -> 1, expect_create_failure - -> 2, check_required_callbacks - -> 6, expect_event - -> 1, check_session_events - -> 14
- test/emulator/session/session_queue_failure_smoke.c | capture_key 3 -> 4, dispatch 1 -> 1, synthesis 35 -> 13, main 16 -> 16, check_held_chords - -> 11
- test/kvm/base/kvm_component_contract_smoke.c | component_probe_input 6 -> 6, main 14 -> 15
- test/kvm/base/kvm_frame_lock_smoke.c | tracked_lock 2 -> 2, compete 5 -> 5, main 7 -> 6
- test/kvm/base/kvm_keyboard_lifetime_smoke.c | capture_event 2 -> 2
- test/kvm/console/console_failure_output_smoke.c | main 3 -> 3
- test/kvm/console/console_keyboard_lifetime_smoke.c | send_record - -> 1, console_record - -> 1, initialize - -> 1, adapter_lifetime - -> 20, collect - -> 1, record_fidelity - -> 19, main - -> 1
- test/kvm/console/kvm_console_retirement_barrier_smoke.c | observe_text_columns - -> 1, retirement_wait_any - -> 3, retirement_input - -> 4, retirement_failure - -> 2, retirement_deliver - -> 1, retirement_destroy - -> 1, check_retirement - -> 7, failing_frame - -> 2, check_io_failure - -> 6, activation_frame - -> 4, idle_frame - -> 2, check_activation_frame - -> 13, reset_input - -> 1, reset_failure - -> 1, ack_input - -> 3, check_ack - -> 5, deliver_and_count - -> 1, check_mouse - -> 7, check_input_reset - -> 18, invalid_control_failure - -> 2, check_invalid_control - -> 3, capture_characters - -> 2, check_frame_change - -> 1, check_direct_text - -> 5, check_cursor_projection - -> 9, check_character_banks - -> 22, main - -> 1
- test/kvm/console/kvm_shutdown_failure_smoke.c | reject_notify - -> 1, start_worker - -> 2, observed_wait_any - -> 4, bounded_join - -> 6, terminal_signal - -> 3, input - -> 1, failure - -> 2, main - -> 17
- test/kvm/console/linux/component_smoke.c | input 1 -> -, failure 1 -> -, main 2 -> -
- test/kvm/console/win32/console_keyboard_lifetime_smoke.c | send_record 1 -> -, console_record 1 -> -, initialize 1 -> -, adapter_lifetime 20 -> -, collect 1 -> -, record_fidelity 19 -> -, main 1 -> -
- test/kvm/console/win32/kvm_console_retirement_barrier_smoke.c | observe_text_columns 1 -> -, retirement_wait_any 3 -> -, retirement_input 4 -> -, retirement_failure 2 -> -, retirement_deliver 1 -> -, retirement_destroy 1 -> -, check_retirement 7 -> -, failing_frame 2 -> -, check_io_failure 6 -> -, activation_frame 4 -> -, idle_frame 1 -> -, check_activation_frame 13 -> -, reset_input 1 -> -, reset_failure 1 -> -, ack_input 2 -> -, check_ack 5 -> -, deliver_and_count 1 -> -, check_input_reset 32 -> -, invalid_control_failure 2 -> -, check_invalid_control 3 -> -, capture_characters 2 -> -, check_frame_change 1 -> -, check_direct_text 5 -> -, check_cursor_projection 9 -> -, check_character_banks 22 -> -, main 1 -> -
- test/kvm/console/win32/kvm_shutdown_failure_smoke.c | reject_notify 1 -> -, start_worker 2 -> -, observed_wait_any 3 -> -, bounded_join 5 -> -, terminal_signal 3 -> -, close_worker_handle 2 -> -, input 1 -> -, failure 2 -> -, main 16 -> -
- test/kvm/console/worker_unavailable_smoke.c | unavailable - -> 1, input - -> 1, failure - -> 1, main - -> 2
- test/kvm/fixtures/keyboard_capture_interface.h | capture_event 11 -> 11
- test/kvm/fixtures/window_frame_interface.h | test_window_frame 5 -> 7
- test/kvm/integration/console_broker_display_smoke.c | main 5 -> 5
- test/kvm/integration/frontend_smoke.c | receive 6 -> 7, barrier 1 -> 2, publish 1 -> 1, locate 4 -> -, send_checked 1 -> -, main 17 -> 15
- test/kvm/integration/kvm_window_modal_smoke.c | observe 5 -> -, find_window 3 -> -, input 4 -> 4, watchdog 2 -> -, send_checked 1 -> -, sync_window 1 -> 1, check_viewport 18 -> 18, check_frame_scale 18 -> 8, main 9 -> 3
- test/kvm/session/session_smoke.c | kvm_window_create 2 -> 2, kvm_console_create 1 -> 1, main 16 -> 25, check_routing - -> 6, fill - -> 2, status_page - -> 1, capture - -> 1
- test/kvm/window/component_smoke.c | input - -> 1, failure - -> 1, main - -> 2
- test/kvm/window/geometry_smoke.c | assert_inside 1 -> 1, check_stable_fit 11 -> 11, check_resize_edges 13 -> 13, check_cursor_geometry 12 -> 12, main 4 -> 4
- test/kvm/window/kvm_frame_damage_mouse_smoke.c | damage 21 -> 21, rgb_coverage 9 -> 9, sparse_damage 6 -> 6, rendering 19 -> 19, text_coverage 27 -> 27
- test/kvm/window/kvm_input_admission_smoke.c | sink - -> 4, failure - -> 2, join - -> 1, dispose - -> 1, initialize - -> 1, key - -> 1, set_frozen - -> 1, frozen_prefix_replay - -> 22, frozen_reset - -> 7, rejected_reset - -> 7, focus_reset - -> 6, publish - -> 1, enqueue_title - -> 1, main - -> 11
- test/kvm/window/kvm_leaf_control_capacity_smoke.c | main 7 -> 7
- test/kvm/window/kvm_window_capture_contract_smoke.c | attach - -> 1, resize_frame - -> 1, check_frame_scale - -> 11, check_user_scale - -> 6, check_resize_policy - -> 15, check_native_snap - -> 4, check_sizing_policy - -> 15, check_adaptive_drag - -> 6, check_split_paint - -> 11, immediate_notification - -> 1, title_notification - -> 2, input - -> 6, failure - -> 1, join - -> 1, dispose - -> 1, invalid_control_failure - -> 2, check_unknown_control - -> 2, check_freeze_ack - -> 8, init_window_probe - -> 2, check_fullscreen - -> 15, check_ack_dispatch - -> 1, present_frame - -> 1, damage_is - -> 4, check_cursor_damage - -> 14, check_surface_damage - -> 26, check_capture_bounds - -> 21, check_blink_and_controls - -> 13, check_button_and_wheel_order - -> 20, flush_raw_packet - -> 1, check_raw_delivery - -> 16, expect_motion - -> 6, check_absolute_motion - -> 3, check_raw_motion - -> 4, main - -> 7
- test/kvm/window/linux/component_smoke.c | input 1 -> -, failure 1 -> -, main 2 -> -
- test/kvm/window/retirement.c | select_notify - -> 2, checked_fail - -> 1, test_window_text_raster - -> 16, input - -> 8, failed - -> 2, input_scenario - -> 3, delayed_destroy - -> 1, test_delayed_destroy - -> 3, test_window_start - -> 9, test_window_retire - -> 9, test_window_closed - -> 1
- test/kvm/window/win32/kvm_input_admission_smoke.c | test_set_timer 1 -> -, test_kill_timer 1 -> -, test_get_window_context 2 -> -, sink 4 -> -, failure 2 -> -, join 1 -> -, dispose 1 -> -, initialize 1 -> -, key 1 -> -, set_frozen 1 -> -, frozen_prefix_replay 22 -> -, frozen_reset 7 -> -, rejected_reset 7 -> -, focus_reset 6 -> -, publish 1 -> -, enqueue_title 1 -> -, main 12 -> -
- test/kvm/window/win32/kvm_window_capture_contract_smoke.c | create_idle_thread 1 -> -, startup_wait 2 -> -, terminal_signal 3 -> -, terminal_wait 3 -> -, wait_idle_stop 1 -> -, close_worker_handle 2 -> -, registration_lock 2 -> -, registration_unlock 1 -> -, query_raw 5 -> -, register_raw 9 -> -, read_raw 4 -> -, metrics 6 -> -, get_clip 2 -> -, start_timer 4 -> -, stop_timer 1 -> -, paint_margin 5 -> -, paint_body 4 -> -, paint_cursor 6 -> -, surface_dc 1 -> -, compatible_dc 1 -> -, bitmap 1 -> -, release_dc 1 -> -, select_bitmap 3 -> -, delete_bitmap 1 -> -, delete_dc 1 -> -, delete_cursor 1 -> -, clock_tick 1 -> -, invalidate 2 -> -, get_capture 1 -> -, set_capture 4 -> -, release_capture 1 -> -, set_focus 2 -> -, foreground 1 -> -, get_focus 1 -> -, clip 8 -> -, get_client 2 -> -, to_screen 1 -> -, cursor 1 -> -, get_context 2 -> -, change_style 1 -> -, save_placement 1 -> -, restore_placement 1 -> -, is_zoomed 1 -> -, is_iconic 1 -> -, is_arranged 1 -> -, get_proc 3 -> -, show_window 1 -> -, default_message 1 -> -, resize 8 -> -, get_outer 1 -> -, adjust_outer 1 -> -, monitor_for_window 1 -> -, get_monitor 1 -> -, capture_title 4 -> -, notify_loss 1 -> -, size_notification 2 -> -, user_size_notification 1 -> -, resize_frame 1 -> -, check_frame_scale 13 -> -, check_user_scale 6 -> -, check_resize_policy 15 -> -, check_native_snap 4 -> -, check_sizing_policy 14 -> -, check_adaptive_drag 6 -> -, check_split_paint 11 -> -, check_callback_contention 4 -> -, immediate_notification 1 -> -, title_notification 2 -> -, input 6 -> -, failure 1 -> -, join 1 -> -, dispose 1 -> -, invalid_control_failure 2 -> -, check_unknown_control 2 -> -, check_freeze_ack 8 -> -, init_window_probe 1 -> -, check_fullscreen 16 -> -, check_ack_dispatch 1 -> -, present_frame 1 -> -, damage_is 4 -> -, check_cursor_damage 14 -> -, check_surface_damage 26 -> -, try_binding 1 -> -, check_competing_bindings 5 -> -, idle_worker 1 -> -, check_surface_cleanup 11 -> -, check_capture_bounds 21 -> -, check_blink_and_controls 13 -> -, expect_motion 2 -> -, check_button_and_wheel_order 20 -> -, flush_raw_packet 1 -> -, check_raw_delivery 16 -> -, check_raw_motion 9 -> -, check_registration_and_clipping 20 -> -, main 9 -> -
- test/kvm/window/win32/modifier_state_smoke.c | fake_key_state 5 -> -, main 5 -> -
- test/kvm/window/win32/retirement.c | startup_signal 2 -> -, set_title 2 -> -, select_notify 2 -> -, start_timer 3 -> -, stop_timer 2 -> -, notify 4 -> -, invalidate 3 -> -, blit 2 -> -, invert 2 -> -, begin 3 -> -, end 3 -> -, dispose_cursor 2 -> -, make_cursor 2 -> -, create_window 2 -> -, hide_window 1 -> -, no_foreground 1 -> -, no_focus 1 -> -, create_dc 2 -> -, controlled_wait 10 -> -, checked_fail 1 -> -, flush_masks 2 -> -, test_window_text_raster 16 -> -, input 7 -> -, failure 2 -> -, input_scenario 3 -> -, paint_scenario 2 -> -, delayed_destroy 1 -> -, test_delayed_destroy 6 -> -, test_window_start 11 -> -, test_window_retire 11 -> -, test_window_closed 1 -> -
- test/kvm/window/win32/window_keyboard_lifetime_smoke.c | fixture_modifiers 1 -> -, translate_unmapped 1 -> -, context_pointer 1 -> -, adapter_lifetime 19 -> -, repeat_delivery_failure 4 -> -, main 1 -> -
- test/kvm/window/window_failure_output_smoke.c | main 4 -> 4
- test/kvm/window/window_keyboard_lifetime_smoke.c | adapter_lifetime - -> 19, repeat_delivery_failure - -> 4, main - -> 1
- test/lib/base/linux/process_directory_smoke.c | process_readlink - -> 3, main - -> 1
- test/lib/base/process_directory_interface.h | check_path - -> 1
- test/lib/base/process_directory_smoke.c | process_readlink 3 -> -, process_module_path 4 -> -, check_path 1 -> -, main 2 -> 1
- test/lib/base/win32/process_directory_smoke.c | process_module_path - -> 4, main - -> 2
- test/lib/base/win32/sync_smoke.c | join_wait 2 -> 2, main 21 -> 25, close_handle - -> 2
- test/lib/console-broker/broker_blocking_gate_smoke.c | lock_consumer - -> 2, main - -> 3
- test/lib/console-broker/broker_failure_output_smoke.c | main 2 -> 2
- test/lib/console-broker/console_broker_smoke.c | console_broker_backend_create 1 -> -, console_broker_backend_destroy 1 -> -, console_broker_backend_prepare 7 -> -, console_broker_backend_activate 5 -> -, console_broker_backend_deactivate 4 -> -, console_broker_backend_request_cooked_line 2 -> -, console_broker_backend_lock_output 1 -> -, console_broker_backend_cancel_cooked_line 2 -> -, console_broker_backend_unlock_output 1 -> -, console_broker_backend_write_bound 2 -> -, console_broker_backend_write_text_frame_bound 2 -> -, console_broker_blocking_sink 1 -> 1, console_broker_deliver_old 1 -> 1, console_broker_replace_thread 1 -> 1, tracked_output_binding 3 -> 3, tracked_lock 2 -> 2, tracked_unlock 1 -> 1, tracked_delivery 4 -> -, reverse_replace 1 -> -, check_serial_cleanup 6 -> 1, main 12 -> 10, lib_console_backend_create - -> 1, lib_console_backend_destroy - -> 1, lib_console_backend_prepare - -> 7, lib_console_backend_activate - -> 5, lib_console_backend_deactivate - -> 4, lib_console_backend_request_cooked_line - -> 2, lib_console_backend_lock_output - -> 1, lib_console_backend_cancel_cooked_line - -> 2, lib_console_backend_unlock_output - -> 1, lib_console_backend_write_bound - -> 2, lib_console_backend_write_text_frame_bound - -> 2, tracked_control - -> 4, new_event - -> 1, finish_replacement - -> 1
- test/lib/console-broker/display.c | check_frame_extent - -> 4, test_display_monitor - -> 1, test_display_frame - -> 1, test_display_restored - -> 1, test_display_key - -> 1, check_handoff - -> 1, test_display_setup - -> 17
- test/lib/console-broker/linux/console_smoke.c | main 2 -> -
- test/lib/console-broker/win32/broker_blocking_gate_smoke.c | lock_consumer 2 -> -, main 4 -> -
- test/lib/console-broker/win32/console_broker_cancel_smoke.c | read_line 4 -> -, wake_read 5 -> -, flush 2 -> -, set_mode 1 -> -, exited_reader 1 -> -, receive 1 -> -, main 19 -> -
- test/lib/console-broker/win32/console_broker_reader_failure_smoke.c | failed_read 1 -> -, read_wide 2 -> -, failed_wait 2 -> -, receive 5 -> -, check_raw_input 18 -> -, check_mouse 12 -> -, main 4 -> -
- test/lib/console-broker/win32/console_smoke.c | read_chunk 6 -> -, text_write 2 -> -, screen_info 4 -> -, resize_buffer 3 -> -, palette_get 1 -> -, palette_set 3 -> -, viewport_set 3 -> -, write_cells 6 -> -, cursor_info 1 -> -, cursor_position 2 -> -, close_handle 2 -> -, get_mode 1 -> -, set_mode 2 -> -, flush_input 1 -> -, start_reader 1 -> -, receive 1 -> -, cooked_restore 15 -> -, check_display_restore 19 -> -, check_cooked_input 20 -> -, check_palette 8 -> -, check_cursor 13 -> -, check_stream 12 -> -, check_retry_and_attributes 5 -> -, set_last_cell 1 -> -, check_cleared_rows 2 -> -, check_output_extents 23 -> -, main 4 -> -
- test/lib/console-broker/win32/display.c | set_frame_cursor 3 -> -, create_mutex 3 -> -, destroy_mutex 2 -> -, resize_buffer 3 -> -, query_display 2 -> -, restore_display 2 -> -, allocate_screen 2 -> -, select_screen 2 -> -, start_reader 2 -> -, hide_owned_console 1 -> -, focus_step 2 -> -, set_supported_viewport 6 -> -, open_console_output 1 -> -, prepare_output_surface 1 -> -, snapshot 4 -> -, expect_display 8 -> -, expect_raw_frame 6 -> -, check_frame_extent 19 -> -, test_display_monitor 1 -> -, test_display_frame 4 -> -, test_display_restored 1 -> -, test_display_shutdown 1 -> -, test_display_key 1 -> -, queue_key 2 -> -, expect_clean_input 3 -> -, on_retired 1 -> -, check_handoff 1 -> -, expect_focus 1 -> -, test_display_setup 27 -> -
- test/lib/console/console_blocking_gate_smoke.c | output 2 -> 2, writer 5 -> 5, detach 3 -> 3, main 12 -> 10
- test/lib/console/lib_console_event_gate_smoke.c | gate_sink 2 -> 2, gate_deliver 1 -> 1, main 3 -> 1
- test/lib/console/linux/console_smoke.c | main - -> 2
- test/lib/console/win32/console_cancel_smoke.c | read_line - -> 4, wake_read - -> 5, flush - -> 2, set_mode - -> 1, exited_reader - -> 1, receive - -> 1, main - -> 19
- test/lib/console/win32/console_reader_failure_smoke.c | failed_read - -> 1, read_wide - -> 2, failed_wait - -> 2, receive - -> 5, check_raw_input - -> 18, check_mouse - -> 12, main - -> 4
- test/lib/console/win32/console_smoke.c | read_chunk - -> 6, text_write - -> 2, screen_info - -> 4, resize_buffer - -> 3, palette_get - -> 1, palette_set - -> 3, viewport_set - -> 3, write_cells - -> 6, cursor_info - -> 1, cursor_position - -> 2, close_handle - -> 2, get_mode - -> 1, set_mode - -> 2, flush_input - -> 1, start_reader - -> 1, receive - -> 1, cooked_restore - -> 15, check_display_restore - -> 19, check_cooked_input - -> 20, check_palette - -> 8, check_cursor - -> 13, check_stream - -> 12, check_retry_and_attributes - -> 5, set_last_cell - -> 1, check_cleared_rows - -> 2, check_output_extents - -> 23, main - -> 4
- test/lib/console/win32/display.c | set_frame_cursor - -> 3, test_display_create_mutex - -> 3, test_display_destroy_mutex - -> 2, resize_buffer - -> 3, query_display - -> 2, restore_display - -> 2, allocate_screen - -> 2, select_screen - -> 2, start_reader - -> 2, hide_owned_console - -> 1, focus_step - -> 2, expect_focus - -> 1, test_display_focus - -> 1, set_supported_viewport - -> 6, open_console_output - -> 1, prepare_output_surface - -> 1, snapshot - -> 4, expect_display - -> 8, expect_raw_frame - -> 6, test_display_prepare - -> 5, test_display_origin - -> 1, test_display_repair - -> 8, test_display_check_frame - -> 1, test_display_check_extent - -> 5, test_display_arm - -> 1, test_display_read - -> 4, test_display_shutdown - -> 1, test_display_submit - -> 1, queue_key - -> 2, expect_clean_input - -> 3, on_retired - -> 1, test_display_begin_input - -> 1, test_display_end_input - -> 1, test_display_open - -> 1, test_display_handle_count - -> 1, test_display_history - -> 2, test_display_save - -> 1, test_display_expect - -> 1, test_display_fit - -> 3, test_display_check_raw - -> 2, test_display_check_stream - -> 2, test_display_check_clear - -> 7
- test/lib/console/win32/output_gate.c | test_output_gate - -> 1
- test/lib/fixtures/blocking_gate_interface.h | tracked_enter 3 -> 2
- test/lib/storage/cleanup.h | shared_test_remove_file 1 -> 3
- test/lib/storage/linux/utf8.c | lib_test_check_utf8_file - -> 1
- test/lib/storage/storage_utf8_smoke.c | main 6 -> 6
- test/lib/storage/win32/file_probe.c | wide_path - -> 1, lib_test_open_binary - -> 1, lib_test_remove_file - -> 1
- test/lib/storage/win32/utf8.c | lib_test_check_utf8_file - -> 1
- test/lib/types/linux/guard.c | lib_test_guard_create - -> 1, lib_test_guard_destroy - -> 1
- test/lib/types/win32/guard.c | lib_test_guard_create - -> 1, lib_test_guard_destroy - -> 1
- test/lib/window/win32/capture.c | create_start_event - -> 2, create_idle_thread - -> 2, startup_wait - -> 2, terminal_signal - -> 3, terminal_wait - -> 3, wait_idle_stop - -> 1, close_worker_handle - -> 2, registration_lock - -> 2, registration_unlock - -> 1, query_raw - -> 5, register_raw - -> 9, read_raw - -> 4, metrics - -> 6, get_clip - -> 2, start_timer - -> 4, stop_timer - -> 1, paint_margin - -> 5, paint_body - -> 4, paint_cursor - -> 6, surface_dc - -> 1, compatible_dc - -> 1, bitmap - -> 1, release_dc - -> 1, select_bitmap - -> 3, delete_bitmap - -> 1, delete_dc - -> 1, delete_cursor - -> 1, clock_tick - -> 1, invalidate - -> 2, get_capture - -> 1, set_capture - -> 4, release_capture - -> 1, set_focus - -> 2, foreground - -> 1, get_focus - -> 1, clip - -> 8, get_client - -> 2, to_screen - -> 1, cursor - -> 1, get_context - -> 2, change_style - -> 1, save_placement - -> 1, restore_placement - -> 1, is_zoomed - -> 1, is_iconic - -> 1, is_arranged - -> 1, get_proc - -> 3, show_window - -> 1, default_message - -> 1, resize - -> 8, get_outer - -> 1, adjust_outer - -> 1, monitor_for_window - -> 1, get_monitor - -> 1, capture_title - -> 4, notify_loss - -> 1, lib_test_probe_resize - -> 2, lib_test_probe_user_resize - -> 1, check_callback_contention - -> 4, try_binding - -> 1, check_competing_bindings - -> 5, idle_worker - -> 1, lib_test_probe_cleanup - -> 11, lib_test_probe_attach - -> 1, title_notification - -> 1, lib_test_probe_lifetime - -> 3, lib_test_probe_title - -> 6, lib_test_probe_measure - -> 1, lib_test_probe_frame - -> 1, lib_test_probe_surface - -> 2, lib_test_probe_reenter - -> 2, lib_test_probe_valid - -> 1, lib_test_probe_invalidate - -> 1, lib_test_probe_paint - -> 1, lib_test_probe_consuming - -> 1, lib_test_probe_no_border - -> 1, lib_test_probe_border - -> 1, lib_test_probe_hidden - -> 2, lib_test_probe_captured - -> 1, lib_test_probe_owner - -> 3, lib_test_probe_set_owner - -> 1, lib_test_probe_force_capture - -> 1, lib_test_probe_bound - -> 3, lib_test_probe_refresh - -> 1, lib_test_probe_limits - -> 3, lib_test_probe_size - -> 2, lib_test_probe_packet - -> 3, lib_test_probe_legacy - -> 1, lib_test_probe_timer - -> 1, lib_test_probe_wake - -> 1, lib_test_probe_move - -> 1, lib_test_probe_zoom - -> 1, lib_test_probe_maximize - -> 1, lib_test_probe_drag - -> 2, lib_test_probe_loss - -> 1, lib_test_probe_unfocus - -> 2, lib_test_probe_wheel - -> 2, lib_test_probe_button - -> 1, lib_test_probe_short_record - -> 1, lib_test_probe_registration - -> 17
- test/lib/window/win32/desktop.c | observe - -> 5, find_window - -> 4, watchdog - -> 2, send_checked - -> 1, lib_test_window_console - -> 2, lib_test_window_locate - -> 1, lib_test_window_sample_capture - -> 1, lib_test_window_captured - -> 1, lib_test_window_released - -> 1, lib_test_window_alive - -> 1, lib_test_window_double_clicks - -> 1, lib_test_window_popup - -> 1, lib_test_window_middle_click - -> 1, lib_test_window_close - -> 1, lib_test_window_maximize - -> 1, lib_test_window_zoom - -> 1, lib_test_window_wake - -> 1, lib_test_window_zoomed - -> 1, lib_test_window_rect - -> 2, lib_test_window_screen - -> 2, lib_test_window_resize - -> 1, lib_test_window_drag - -> 2, lib_test_window_edges - -> 7, lib_test_window_check_work_area - -> 4, lib_test_window_watch - -> 4, lib_test_window_observe - -> 1, lib_test_window_enter_modal - -> 3, lib_test_window_check_title - -> 1, lib_test_window_check_exit - -> 1, lib_test_window_unwatch - -> 1
- test/lib/window/win32/keyboard.c | fixture_modifiers - -> 1, translate_unmapped - -> 1, context_pointer - -> 1, test_set_timer - -> 1, test_kill_timer - -> 1, lib_test_keyboard_attach - -> 1, lib_test_keyboard_key - -> 2, lib_test_keyboard_text - -> 1, lib_test_keyboard_packet - -> 1, lib_test_keyboard_unfocus - -> 2, lib_test_keyboard_translations - -> 1
- test/lib/window/win32/modifier_state_smoke.c | fake_key_state - -> 5, main - -> 5
- test/lib/window/win32/retirement.c | startup_signal - -> 2, set_title - -> 2, start_timer - -> 3, stop_timer - -> 2, notify - -> 4, invalidate - -> 3, blit - -> 2, invert - -> 2, begin - -> 3, end - -> 3, dispose_cursor - -> 2, make_cursor - -> 2, create_window - -> 2, hide_window - -> 1, no_foreground - -> 1, no_focus - -> 1, create_dc - -> 2, controlled_wait - -> 10, flush_masks - -> 2, paint_scenario - -> 2, dispatch_input - -> 1, lib_test_retirement_close - -> 1, lib_test_retirement_raster - -> 1, lib_test_retirement_dispose_raster - -> 1, lib_test_retirement_setup - -> 2, lib_test_retirement_ready - -> 1, lib_test_retirement_proceed - -> 1, lib_test_retirement_wait - -> 3, lib_test_retirement_dispose - -> 1
- test/x86-debug/product/machine_smoke.c | fixture_reset 1 -> 1, fixture_run 6 -> 6, fixture_stop 1 -> 1, fixture_wake 1 -> 1, capture 1 -> 1, fixture_debug 1 -> 1, machine_fake_note_state 3 -> 3, machine_fake_initialize 4 -> 1, machine_fake_dispose 1 -> 1, original_cli 18 -> 18, main 5 -> 5
- test/x86-debug/xasm32/xasm32_bounds_smoke.c | main 9 -> 9
- test/x86-ibmpc/product/entry_smoke.c | emulator_product_run 18 -> 19, main 17 -> 17, app_mapping - -> 1, pc_mapping - -> 5
- test/x86-ibmpc/product/keyboard_smoke.c | chord 9 -> 11

### S6 delivery

- 01fcecfd76 runos M2 T32 S6 P1: Reopen display synchronization and queue shared storage before optical boot
- b7e0222639 Shared M2 T32 S6 P2: Import ten unchanged SoftPC trees at 61d562fa
- 428237c136 NXVM M2 T32 S6 P3: Pin the audited SoftPC display and input snapshot
- 7998647dae Shared M2 T32 S6 P4: Align fixture ownership and validate native Window dependencies
- 066cd99009 NXVM M2 T32 S6 P5: Adapt PC input identities and native window checks and publish PC receivers
- 780aaf8c7a MyNES M2 T32 S6 P6: Route per-source input through KVM origin and publish both receivers
- 44bec4a47e MyRaidenII M2 T32 S6 P7: Map machine completions in Product and publish both receivers
- 0d39a3833f runos M2 T32 S6 P8: Map machine completions explicitly and publish the SVGA preview

T32 closed after S6. No successor admitted.
