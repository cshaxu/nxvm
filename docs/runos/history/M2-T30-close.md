# M2 T30 window power button

## S1 admission

### M2 T30 S1 window power button

Identifier Mode: New. Owner approved this standalone prerequisite after
M1 T29 at 6a4aa90938. [Proposal](M2-T30-close-proposal.md). Read RunOS guide, status, queue,
roadmap, goal, UI, architecture, coding, performance, source and disk
policy, CONTRIBUTING and shared execution, documentation, coding and
architecture rules. Scope includes owner-authorized frozen Emulator
Session and the subsequent full ten-tree import from SoftPC 9981938a.
Keep the guest button behavior. Products explicitly select pause.
Owner approved the external media junction for tests and recovery.
P1 admission, P2 hook, P3 pin. P4 full import, P5 pin, P6 recovery,
P7 through P10 adaptation and publication
by target and RunOS implementation, then evidence and closure.
One Windows Large after implementation. All affected builds and units,
17 formal binaries and RunOS preview, integrations only for RunOS.
Verify NOOP, NONE, PAUSE, DOS restore, installed close, reset and confirmed
guest shutdown on both installed NT5 disks in Overlay. No forced stop,
INI change, other App behavior change, guest edits or NT6 qualification.
Block on missing evidence, ownership drift, failed gates or O: below
275 GiB. Review seven gates plus byte identity, durations, size, cleanup and remote.

## S1 closure

T30 closed after P10 d41dd77f87. The release proof is run-93c08d71-cedc-4459-ae74-d312e8464fd2.
No NT6 task admitted. P11 archives the proposal and records completion.

## Scope extension and review

P1 1836462736 admitted the prerequisite. P2 fe0a0b62c0 and P3
d7a6b5d747 covered the initial boolean callback. The owner then requested
SoftPC M9 T106 S66 P10 at 9981938a63f2e16e235dd02ff4c1f606700044a1,
including all ten trees. The first run run-e0ec7d79-5b64-473a-8367-d0a8fe63ceb7
failed on missing control fixture linkage. Reused the existing power
objects and UART library. The intermediate run-3a0cff28-5fb8-4ba9-850c-61c0138cee5d
passed in 209.376 s. Its installed title bar close times were XP 5.005 s
and SP2 0.167 s. The SP2 diagnostic observed one acknowledgement, 598
disk write callbacks and sleep type 5. Keep these observations distinct
from the final release. No test or binary proof carried over the import.

1. Boundary checks. Session checks callback and lifecycle eligibility.
   No duplicate product lifecycle checks. Machine owns PM enable and SCI.
2. Dependencies. The Product chooses NONE for accepted or coalesced
   presses and PAUSE otherwise. Runtime completion retains guest power
   off exit. KVM owns mouse release. No foreign runtime or build path.
3. Reuse. Ordinary PCs share the IBM provider. NES and Raiden each own
   their own pause policy. No boolean compatibility path. Reuse the
   Machine wake, PM latch and normal pause, resume and stop flows.
4. Complexity. See function list below. Session adds three decisions
   for handler presence, NONE and dispatch failure. Machine run adds
   seven for delivery, eligibility and acknowledgement. The unchanged
   hot path adds no wait loop, new worker or timer. Highest changed
   production score 38 and test score 45. Repeated clicks do not
   create outstanding lifecycle requests.
5. Readability. Named request values prevent implicit bool conversion.
   Only Machine mutates the device. Reset discards outstanding presses.
   Pending guest prompts stay visible. No guest policy override.
6. Performance and size. See final measurements. RunOS production +50
   lines from M1. The full import from the M1 reference changes 62
   files (+516/-318), including manifests, tests and source documents.
7. Test ownership. Imported Session tests cover absent provider, NONE,
   PAUSE, state, stale generation and duplicate requests. Product tests
   cover each explicit pause policy. RunOS tests exercise PM enable,
   repeated and acknowledged events, cancellation without S5 and reset,
   real DOS WM_CLOSE and monitor resume, plus lease S5 and APM exits.
8. Synchronization. P4 8b256a600b and P5 d9c3ad914a lock all ten trees.
   Compared 376 Git blobs and 366 manifest digests, including earlier
   S66 cursor ownership, input reset, PCM and MIDI resource lifetimes,
   synchronization fixtures and provider checks. No SoftPC App tests,
   uncommitted edits, or external source dependencies imported.

Owner moved all five VHDs outside the repo. Bind the ignored media
junction once. Tests and recovery share the same directory. Local
absolute paths stay out of Git. The preview and BIOS paths stay local.

## Final Windows evidence

Repository boundary check failed in run-c08a6232-c6a6-4dec-baf5-41b146b28ee0 after
240.521 s of builds. NXVM's separate extended checker lacked the
new Lib sync fixture. Allowed only its two platform sync drivers.
run-18044c94-0f2d-4c16-8a0d-28598dbdc382 rejected continuation on changed
checker inputs. No coverage credit for either attempt.

Large run-a1ff59ea-9c0b-4e26-8b8e-27e006421021 passed in 138.512 s including
10.470 build, 0.393 publication and 114.285 tests. 1377 unit,
38 check and 21 integration selections. Only x64 RunOS integrations
under the active product rule. Publication run-3c49b945-2f5c-4922-b0e7-f46e6657736c
includes the 17 formal EXEs and RunOS x64 preview 781099 bytes
(+757 from M1), SHA-256
fddc0469a1166a2eab14fc6e094d6d7fa1a2c34fc13c78ef24e4a257f47a2223.

Isolated desktop, no arguments, installed Overlay, open and dismiss
Start, wait eight seconds then invoke the title bar X via MSAA. Both
returned S_OK and processes exited zero. No shutdown keys. Seconds
from creation except X to exit. Single observations, no speed claim.

| System | Start | X | X to exit | Total | CPU seconds | Host load |
| --- | --- | --- | --- | --- | --- | --- |
| XP SP3 | 7.423 | 15.456 | 4.953 | 20.409 | 9.156 | 26.96% |
| 2000 SP2 | 13.153 | 21.243 | 0.183 | 21.426 | 10.531 | 52.07% |

Guest policy controls prompts and timing. The button can differ from
menu shutdown. Cancellation was exercised at the PM acknowledgement
boundary, not via a Windows application save dialog. Both installed
digests unchanged. Verified five disks, empty probe slot, O: 286.0 GiB
free. Keep the receipts, persistent caches and authorized media binding.
No NT6 qualification in this prerequisite.

## Complexity detail

Source-level C scores across M1 to T30. One plus if, loop, nondefault
case, conditional operator and logical short circuits. Include imported
provider source for review only. Windows x86 and x64 builds only.
A dash marks addition or removal. Window dispatch plus run decisions
41 to 51. New product policy, admission and PM queries add
three decisions on the RunOS path.

- src/app-mynes/product/command.c | app_command_handle_window_close - -> 1
- src/app-mynes/product/composition.c | app_composition_configure 9 -> 9
- src/app-myraidenii/product/composition.c | myraidenii_product_configure 9 -> 9, myraidenii_product_handle_window_close - -> 1
- src/app-runos/board/power.c | runos_power_button_enabled - -> 2, runos_power_button_pending - -> 1
- src/app-runos/machine/driver.c | reset 3 -> 3, run 31 -> 38, runos_driver 1 -> 1, runos_request_power_button - -> 2
- src/app-runos/product/controls.c | runos_configure 8 -> 8, handle_window_close - -> 2
- src/emulator/session/session.c | emulator_session_handle_kvm_input 12 -> 15
- src/kvm/console/worker.c | kvm_console_publish_text_frame 11 -> 11
- src/lib/audio/midi/linux/output.c | audio_midi_platform_capacity 1 -> 1
- src/lib/audio/midi/output.c | audio_midi_short_pack 20 -> 9, lib_audio_midi_output_destroy 5 -> 5
- src/lib/audio/midi/win32/output.c | audio_midi_platform_capacity 1 -> 1
- src/lib/audio/pcm/linux/stream.c | audio_pcm_stream_platform_clear 1 -> 1
- src/lib/audio/pcm/stream.c | lib_audio_pcm_stream_create 16 -> 14
- src/lib/audio/pcm/win32/stream.c | audio_pcm_stream_platform_clear 5 -> 5
- src/lib/base/sha256.c | base_sha256_create 2 -> 2
- src/lib/base/win32/sha256.c | base_sha256_create 4 -> 4
- src/lib/console-broker/win32/output.c | console_broker_write_cursor_locked 15 -> 10
- src/lib/console-broker/win32/reader.c | console_broker_emit_input_reset 1 -> -, console_broker_read_raw 13 -> 13
- src/lib/console/console_interface.h | lib_console_project_cell 4 -> 4
- src/x86-ibmpc/product/command_provider.c | x86_ibmpc_product_command_provider_initialize 4 -> 4, x86_ibmpc_product_command_provider_close - -> 1
- test/app-mynes/unit/product/command_smoke.c | main 16 -> 16
- test/app-myraidenii/unit/product/composition_smoke.c | emulator_product_run 17 -> 17
- test/app-runos/integration/machine/control.c | exercise 12 -> 15, observe_slice - -> 1, check_button - -> 6
- test/app-runos/integration/machine/power.c | runos_check_power 8 -> 8
- test/app-runos/integration/product/native.c | switch_view 30 -> 31, close_and_resume - -> 11
- test/emulator/session/control_reconciler_smoke.c | main 4 -> 4
- test/emulator/session/session_monitor_smoke.c | main 22 -> 22, close_request - -> 2, check_window_close - -> 8
- test/kvm/console/win32/kvm_console_retirement_barrier_smoke.c | check_character_banks 32 -> 33
- test/lib/audio/midi/linux/output_smoke.c | main 2 -> 2
- test/lib/audio/midi/midi_output_smoke.c | main 8 -> 10, check_empty_output - -> 1
- test/lib/audio/pcm/linux/stream_smoke.c | main 2 -> 2
- test/lib/audio/pcm/probe.c | audio_pcm_stream_platform_enqueue 6 -> 6, audio_pcm_stream_platform_clear 1 -> 1, audio_pcm_stream_platform_progress 1 -> 1
- test/lib/audio/pcm/stream_smoke.c | audio_pcm_stream_platform_clear 2 -> 2, audio_pcm_stream_platform_progress 2 -> 2, check_delivery 14 -> 14
- test/lib/base/linux/sync_smoke.c | main 19 -> 19
- test/lib/base/sync_contract_interface.h | check_sync_contract - -> 3
- test/lib/base/win32/sync_smoke.c | main 23 -> 21
- test/lib/console-broker/console_broker_smoke.c | console_broker_backend_create 1 -> 1, console_broker_backend_destroy 1 -> 1, console_broker_backend_prepare 7 -> 7, console_broker_backend_activate 5 -> 5, console_broker_backend_deactivate 4 -> 4, console_broker_backend_request_cooked_line 2 -> 2, console_broker_backend_lock_output 1 -> 1, console_broker_backend_cancel_cooked_line 2 -> 2, console_broker_backend_unlock_output 1 -> 1, console_broker_backend_write_bound 4 -> 4, console_broker_backend_write_text_frame_bound 4 -> 4
- test/lib/console-broker/win32/console_broker_reader_failure_smoke.c | receive 5 -> 5, main 31 -> 4, check_raw_input - -> 18, check_mouse - -> 12
- test/lib/console-broker/win32/console_smoke.c | check_cursor 13 -> 13
- test/lib/console-broker/win32/display.c | check_frame_extent 19 -> 19
- test/x86-ibmpc/product/command_smoke.c | main 43 -> 45

## Delivery through P10

- 1836462736 runos M2 T30 S1 P1: Admit graceful window close before NT6
- fe0a0b62c0 Shared M2 T30 S1 P2: Offer running window close to the product before pause
- d7a6b5d747 NXVM M2 T30 S1 P3: Pin authorized Emulator Session close handling
- 8b256a600b Shared M2 T30 S1 P4: Import all ten SoftPC trees at 9981938a with Product close policy
- d9c3ad914a NXVM M2 T30 S1 P5: Pin the complete SoftPC S66 P10 tree set
- 0503a9b4e8 Shared M2 T30 S1 P6: Recognize the Lib sync fixture and bound RunOS disk inputs
- eb36d86e1e NXVM M2 T30 S1 P7: Publish PC receivers using IBM Product close requests
- 6003fec255 MyNES M2 T30 S1 P8: Request pause on window close and publish both receivers
- b767e0c649 MyRaidenII M2 T30 S1 P9: Request pause on window close and publish both receivers
- d41dd77f87 runos M2 T30 S1 P10: Select guest power or pause for window close and publish preview

## S2 admission

### M2 T30 S2 synchronized receiver update

Identifier Mode: Corrective. Owner reopens latest T30 after S1 at
1b2d1594cb. Read the S1 authorities and S210 rules. Import exactly ten
SoftPC trees at f24801f84d6bd267dc2217c992a90682b9de4a90. Preserve
S1 power, pause and exit policy, private media and platform separation.
P1 admission, P2 Shared import, P3 NXVM pin, then Shared checks and
NXVM, MyNES, MyRaidenII and RunOS receivers and releases by owner,
finally evidence and closure. One Windows Large after code completion,
affected units and publication, RunOS integration only, installed XP and
SP2 Overlay close checks. Stop on identity drift, functional regression,
incomplete publication or unresolved audit findings.

## S2 acceptance and eight-area review

Baseline 1b2d1594cb. Shared rules delivered separately in NXVM M5 Td
S210 through e03b3cecdc. All ten directory identities match SoftPC
f24801f8 (376 files, 366 SHA entries, both x86-debug trees unchanged).
No external repository required by build, tests or runtime.

1. Performance. Published RunOS, installed disks sequentially in Overlay,
   private desktop, Ctrl+Esc menu then Escape and eight seconds dwell.
   Both focused, MSAA title-bar close returned S_OK, processes exited 0.
   Start / X-to-exit / wall in seconds, one cold sample per OS.
   XP SP3 7.691 / 4.965 / 20.695 at 21.94% host load versus S1
   7.423 / 4.953 / 20.409. SP2 12.456 / 0.175 / 20.710 at 17.93%
   versus S1 13.153 / 0.183 for Start and exit. XP +268/+12 ms,
   SP2 -697/-8 ms. Single runs under different load cannot establish
   a speed change. No new waits or change to guest execution policy.
2. Complexity. Same lexical C function scan as S1 on changed C/H files.
   Production totals 1116 to 1112, peak 26 unchanged. Tests 1862 to
   1856, peak 47 to 46. Storage clears each supplied output independently.
   Hotkeys suppress nonreplayable repeats. Motion now includes scaling
   at its state owner. Tests distinguish button order, capacity and
   failure outputs. Function details below.
3. Components and files. KVM Session composes Console and Window
   options. Title and frozen state are creation inputs. Common worker
   owns startup and completion, Win32 owns native operations.
4. Simplicity. Production C/H +140/-157, test C/H +264/-203. RunOS
   production +4/-4 and tests unchanged. No mirrored options, compatibility
   aliases or extra runtime state. Linear probe uses one title constant.
5. Dependencies. No new include or link direction. KVM Types receives
   no outer definitions. The extended checker binds fixtures to providers,
   rejects private or opposite-platform dependencies and retains NXVM
   layer and CMake rules. No SoftPC path in receiver inputs.
6. Correspondence. Storage failure outputs, console binding, input
   projection, window retirement and session tests accompany their owners.
   Extended probes cover registered and unknown fixtures, private includes,
   forbidden edges and opposite platforms. NES native test sources adapted.
   Integration selection limited to RunOS by policy, no other App
   integration execution claimed.
7. Efficiency. Failed build run-1add760b-a90c-4586-bdee-536d91fae860 took
   215.496 s before testing. Two leftover title references in the x64
   probe corrected after checking all consumers. Cached x86 rebuild
   22 actions vs 415. Windows Large run-3eba7e6f-22bf-44ac-af9e-41cb57ea416f
   took 289.520 s including 116.909 build, 0.512 publication, 157.520
   tests. 1377 unit, 38 checks, 21 RunOS integration, 1353 executed
   and 83 equivalent. Publication run-e962168e-299d-49f9-964d-a88e31803018
   covers 17 formal binaries and RunOS preview. LTO cache warning
   reviewed against per-target cache isolation. No Linux build.
8. Symmetry. Both independent products use the same leaf hotkey fields.
   MyRaidenII mock clears both failure outputs. Adaptive capture stays
   in RunOS Window settings. PC and independent pause requests and
   RunOS power-or-pause selection remain unchanged. Windows tests
   and the two installed shutdown paths passed. Original disk hashes
   unchanged. Probe slot verified after cleanup, caches and evidence
   retained. Free space after probes 285.83 GiB.

### S2 changed functions

- src/app-mynes/product/composition.c | app_composition_configure 9 -> 9
- src/app-myraidenii/product/composition.c | myraidenii_product_configure 9 -> 9
- src/app-runos/product/controls.c | runos_configure 8 -> 8
- src/emulator/session/presentation.c | emulator_presentation_create 11 -> 11
- src/kvm/base/hotkey.c | kvm_hotkey_transition 11 -> 12
- src/kvm/base/mailbox.c | kvm_component_mailboxes_take_frame 3 -> 2, kvm_component_mailboxes_finish_frame 2 -> 1
- src/kvm/console/worker.c | kvm_console_receive_event 14 -> 12
- src/kvm/session/session.c | kvm_session_create_window 4 -> 4, kvm_session_create_console 3 -> 2, kvm_session_destroy_window 1 -> 1, kvm_session_destroy_console 1 -> 1
- src/kvm/window/geometry.c | kvm_window_fit_aspect_size 8 -> 6
- src/kvm/window/motion.c | kvm_window_motion_move 3 -> 9, kvm_window_motion_scale 6 -> -, kvm_window_reset_motion - -> 1
- src/kvm/window/win32/component.c | win32_window_mouse 7 -> 7, win32_window_notify 3 -> -, win32_window_update_clip 2 -> 2, win32_window_lose_focus 1 -> -, win32_window_management 24 -> 24, win32_window_destroy 8 -> -, kvm_window_worker 17 -> 15, kvm_window_platform_start 10 -> 10, kvm_window_platform_notify - -> 3, kvm_window_platform_destroy - -> 8
- src/kvm/window/win32/mouse.c | kvm_win32_mouse_release 8 -> 8, kvm_win32_mouse_refresh_bounds 10 -> 10, kvm_win32_mouse_move 23 -> 23
- src/kvm/window/window.c | kvm_window_create 11 -> 11
- src/kvm/window/worker.c | kvm_window_emit_normalized 2 -> 1, kvm_window_start_cursor 2 -> 2, kvm_window_reset_input 3 -> 2, kvm_window_release_buttons 3 -> -, kvm_window_drop_capture 1 -> 1, kvm_window_lose_focus 2 -> 2, kvm_window_worker_prepare - -> 3, kvm_window_worker_finish - -> 1, kvm_window_reset_mouse - -> 3
- src/lib/console-broker/win32/output.c | console_broker_backend_write_bound 9 -> 9
- src/lib/console/console.c | lib_console_write_text 5 -> 5
- src/lib/storage/file.c | lib_storage_file_read_owned 9 -> 11
- src/x86-ibmpc/product/entry.c | x86_ibmpc_product_configure 6 -> 6
- test/app-mynes/integration/native_console_smoke.c | main 2 -> 2
- test/app-mynes/integration/native_window_smoke.c | main 3 -> 3
- test/app-myraidenii/unit/product/composition_smoke.c | emulator_product_run 17 -> 17
- test/app-myraidenii/unit/product/config_smoke.c | lib_storage_file_read_owned 3 -> 3
- test/app-nxvm/diagnostic/linear/window.c | probe_window 10 -> 10
- test/emulator/session/presentation_smoke.c | write_monitor 2 -> -, emulator_control_write 1 -> 2, kvm_window_create 1 -> 1, main 47 -> 46
- test/kvm/base/hotkey_policy_smoke.c | check_record_prefix 9 -> 11
- test/kvm/base/kvm_mailbox_selection_smoke.c | destroy_event 16 -> 16
- test/kvm/console/win32/console_keyboard_lifetime_smoke.c | record_fidelity 18 -> 19
- test/kvm/console/win32/kvm_console_retirement_barrier_smoke.c | check_input_reset 40 -> 32, check_character_banks 33 -> 22, deliver_and_count - -> 1, check_cursor_projection - -> 9
- test/kvm/integration/frontend_smoke.c | main 17 -> 17
- test/kvm/integration/kvm_window_modal_smoke.c | check_viewport 18 -> 18, check_frame_scale 18 -> 18, main 9 -> 9
- test/kvm/session/session_smoke.c | kvm_window_create 1 -> 2, main 15 -> 16
- test/kvm/window/geometry_smoke.c | check_stable_fit 11 -> 11
- test/kvm/window/kvm_frame_damage_mouse_smoke.c | motion 12 -> 12, text_coverage 27 -> 27
- test/kvm/window/kvm_leaf_control_capacity_smoke.c | main 7 -> 7
- test/kvm/window/linux/component_smoke.c | main 2 -> 2
- test/kvm/window/win32/kvm_input_admission_smoke.c | frozen_prefix_replay 23 -> 22
- test/kvm/window/win32/kvm_window_capture_contract_smoke.c | check_surface_cleanup 11 -> 11, check_capture_bounds 21 -> 21, expect_motion 2 -> 2, check_raw_delivery 35 -> 16, check_raw_motion 9 -> 9, check_registration_and_clipping 20 -> 20, main 9 -> 9, check_button_and_wheel_order - -> 20, flush_raw_packet - -> 1
- test/kvm/window/win32/retirement.c | no_foreground 1 -> 1, no_focus 1 -> 1, test_delayed_destroy 6 -> 6, test_window_start 10 -> 11
- test/kvm/window/window_failure_output_smoke.c | main 4 -> 4
- test/lib/console-broker/console_broker_smoke.c | console_broker_backend_write_bound 4 -> 2, console_broker_backend_write_text_frame_bound 4 -> 2, main 12 -> 12
- test/lib/console-broker/win32/console_smoke.c | check_stream 12 -> 12
- test/lib/console/console_blocking_gate_smoke.c | main 12 -> 12
- test/lib/console/lib_console_smoke.c | main 11 -> 11
- test/lib/storage/storage_failure_output_smoke.c | main 6 -> 8
- test/x86-ibmpc/product/entry_smoke.c | emulator_product_run 18 -> 18, main 17 -> 17

### S2 delivery and closure

- 0aa64c6e33 runos M2 T30 S2 P1: Reopen for the pinned SoftPC receiver update
- 59c0cada8f Shared M2 T30 S2 P2: Import all ten SoftPC trees at f24801f8
- 5cef28699e NXVM M2 T30 S2 P3: Pin the complete SoftPC f24801f8 tree set
- f323ec1e6f Shared M2 T30 S2 P4: Enforce fixture ownership and platform boundaries in extended checks
- 5e981cbfce NXVM M2 T30 S2 P5: Adapt linear window initialization and publish PC receivers
- f279b5dcc2 MyNES M2 T30 S2 P6: Compose leaf input options for native receivers and publish
- 10b6bd8346 MyRaidenII M2 T30 S2 P7: Align KVM options and Storage failure outputs and publish
- d127c6c63b runos M2 T30 S2 P8: Keep adaptive capture policy on Window options and publish preview

T30 closed after P8 and the S2 audit. No NT6 task admitted.
