# M5 T611 hardware isolation

### M5 T611 S1 hardware dependency isolation

Identifier Mode: New. Owner approved after T610 closed at 888525c3db.
Follow the [proposal](../proposals/m5-hardware-dependency-isolation.md),
NXVM guide, architecture, coding, source policy and shared documentation
and execution rules. One joint delivery covers XT ownership, disk protocols,
display and floppy review, then the consumer matrix. P1 admission, Shared
implementation and tests, product bindings and publication by owner,
then NXVM evidence and closure. No Machine ABI or frozen tree change.

Both Board variants currently link XT keyboard and PPI even for RunOS.
My5160 selects XT and Xebec, My5170 WD1003 and RunOS 8042 and ATA.
Check headers, objects, symbols, impact selection, actual Windows actions,
historical device behavior and overlay boots. Require full Windows Large,
17 products and preview, seven quality gates, cleanup and remote checks.
Stop on unintended consumers, missed dependencies, timing or test loss.

## S1 verification and closure

### Consumer ledger

The cumulative candidate uses the same Board objects in production and
observable archives. No Machine ABI, historical speed or frozen source change.
Both Windows graphs were checked with Ninja inputs and deps. The five objects
with XT headers in each My5160 graph have no counterpart depending on those
headers in the other PCs. The common public Board has no XT include.
Keyboard settings outlive assembly. The My5160 binding creates the PPI before
the keyboard, wires IRQ1, NMI and PIT2 after controllers, and destroys input
before PIC and PIT. No profile slot is consumed.

| Production family | Optional objects retained | x64 EXE delta in bytes |
| --- | --- | ---: |
| My5160 | XT binding, keyboard, PPI, Xebec ISA DMA, CGA | +3677 |
| My5170 | WD1003 and CGA | -18160 |
| NXVM | None of those, ATA task file and EGA | -20440 |
| MyOB300 | ATA task file, C&T | -20440 |
| MyPC110 | ATA task file, C&T | -20440 |
| RunOS | ATA including bus-master DMA, VGA | -18310 |
| MyNES and MyRaidenII | No PC Board dependency | release refresh |

The matrix combines link inputs and x64 symbol inspection. My5160 pays for
explicit binding objects. Symbol sizes alone do not establish runtime cost.
RunOS fell from 788478 to 770168 bytes. Its two CMake files changed by
four insertions and four deletions, with no App C source change.
The NXVM CGA system fixture selects the standalone aperture separately.
VGA retains text, planar and compatible raster and port behavior. FDC
remains a common controller. RunOS still presents an SMC controller with
no fitted drives, reset response, IRQ6 and DMA2. No dummy device or model
switch was introduced into Core.

For an accepted base, the receiver calculation including the source manifest
selects x86-nxvm plus My5160 for XT or Xebec (two products), My5170 for
WD1003 (two), RunOS for ATA DMA (one), and both IBM PCs plus NXVM for CGA
(seven). Test/tools application assertions also cover a mixed common change.
An isolated XT or Xebec edit has no RunOS object or link edge, release,
Soft-only link check or integration selection. This is graph and selector
evidence, not a timed rebuild of modified historical sources. Unknown inputs,
the manifest alone and common edits keep conservative propagation.

### Verification and seven review gates

1. Validation. Board and plan validate selected binding and bus settings.
   Chip creation rejects an incompatible extension before reset. The XT
   speaker observer runs only after PIT binding. Removed two redundant
   receiver guards and the redundant WD step-rate model check.
2. Layers. Product composition names the binding. Board routes to chips.
   Optional libraries use the same private chip data and public Board
   contract. No reverse dependency, duplicate Board or product identification.
3. Reuse. Shared IRQ, sector addressing, ECC, media, task file, PIT speaker
   gates and video dirty marking remain single implementations. Separate
   Xebec DCB and ISA channel, WD command semantics, PCI DMA and CGA memory
   are selected at their real boundaries. Cumulative technical diff across
   code, build files and tests is +1335/-1085 lines, including manifests.
4. Complexity. See function inventory below. Extra decisions bind optional
   devices, protect absent CGA access and select narrow test owners.
   The task-file command function drops from 47 to 42. WD commands move
   intact. Failure tests explicitly select the model under test.
5. Analysis. Controller guards, scheduler ownership and deadline checks
   follow the XT binding. The failure fixture rejects creation at the
   binding edge and checks unpublished outputs and one destruction.
   Both widths passed static and strict compilation gates.
6. Performance. Windows cached full run-6dc7b77d-4419-407c-9470-c91b79723896
   took 340.449 s, build 104.723 s, tests 221.904 s, publication
   0.427 s and other phases 13.395 s. Release graph logs show x86
   100 object builds and 168 executable links, x64 103 and 187.
   These include test targets and changed common headers. No control run
   or inference of guest speedup. Publication run-c61604ce-c6f8-4fe5-9524-0c7f03cb452e.
7. Coverage. 178 batches, 1498 executions and 83 equivalent cases, 1581
   covered, no failures or skips. All six verifier proofs are current.
   Both IBM POST and setup runs, XT PPI keyboard, speaker and NMI,
   Xebec wiring, WD and task-file suites and RunOS PCI, PIO, DMA,
   LBA48 and linear display checks passed. Windows x86 and x64 only.

DOS native input and SP2 desktop ran on Overlay (4.88 and 18.93 s
CTest time). SP2 client wall 12875 ms includes verification and exit.
XP Overlay from the published preview showed a complete 664 by 521
desktop and opened Start with Ctrl+Esc. Client wall 25953 ms includes
an explicit 23 s wait, not a boot benchmark. XP disk SHA-256 before
and after e4105a9d606d4d167a96e6575fc952e4a5c75a953479c6ddfe1c50c2b818d875.
Both inspected captures, probe and leased slot removed. No VHD copies.
Keep delivery records and persistent build caches for dependency reuse.
Free disk remained above 275 GiB at all samples.

### Delivery and recovery

P1 264f20f467 admitted the task. Shared P2 37da94559a, NXVM P3 ac79399d37,
RunOS P4 236530d711, MyNES P5 1ea9257d47 and MyRaidenII P6 f398f55a00
were independently reviewed and pushed. The final technical receipt
run-883651bb-27a1-47d5-8431-19c4271c5d7e established the accepted base.
All ten pinned trees match SoftPC a5039099. The proposal stays at its
original location for existing cross-product links.

Retain failed evidence. run-fc1c6040-e1b9-49fc-9929-e90c752b8ac0 lacked suite links.
run-52d3233a-8386-425a-81ab-a2c42e170dd9 exposed the XT fault injection in
My5170's shared test fixture. run-b174af84-d20b-4885-85f0-45d0ffa64db3 and
run-2aaa84d2-33be-4e72-ad5d-68e2abe579a8 found obsolete static expectations
for deadline and mutation ownership. None reached guest tests.
run-c171de2b-a917-4579-b469-7f6305f04104 passed in 199.807 s but symbol review
found XT speaker functions in RunOS and PCI DMA service in common code.
Final corrections changed production objects, test links and impact rules,
invalidating the earlier publication and requiring final Large coverage.

### Function inventory

Windows release source review against 888525c3db. Count one plus if, loop, case, ternary and short-circuit operators in changed and moved C functions and named JS functions. Totals exclude the entry point per function. 1917 to 1944 decisions. Peak 243 to 243 in video_contract_smoke.c main.

| Function | Before | After |
| --- | --- | --- |
| machine_config.c vm_profile_xt_5160_268_values_create | 2 | 2 |
| machine_config.c vm_profile_xt_5160_268_plan_create | 6 | 6 |
| machine_config.c vm_profile_ibm_5170_descriptor_validate | 37 | 37 |
| machine_config.c vm_profile_default_descriptor_validate | 25 | 25 |
| x86_nxvm_board_after_internal_advance | 8 | 8 |
| x86_nxvm_board_deadline_observe | 39 | 39 |
| hdc_dma_read | 3 | 3 |
| hdc_dma_write | 3 | 3 |
| hdc_dma_terminal | 2 | 2 |
| x86_nxvm_board_hdc_initialize | 9 | 10 |
| x86_nxvm_board_hdc_service_ata_dma | 4 | 4 |
| x86_nxvm_board_hdc_dma_provider | 1 | removed |
| x86_nxvm_board_xt_keyboard_duration | 1 | 1 |
| x86_nxvm_board_xt_keyboard_deliver | 1 | 1 |
| x86_nxvm_board_xt_keyboard_lines | 1 | 1 |
| x86_nxvm_board_xt_keyboard_released | 1 | 1 |
| x86_nxvm_board_xt_ppi_request_nmi | 1 | 1 |
| x86_nxvm_board_xt_ppi_update_speaker | 1 | 3 |
| x86_nxvm_board_xt_ppi_timer_output | 1 | 1 |
| x86_nxvm_board_config_is_valid | 26 | 27 |
| x86_nxvm_board_create_keyboard | 4 | 3 |
| x86_nxvm_board_wire_keyboard | 12 | 11 |
| x86_nxvm_board_attach_machine | 12 | 12 |
| x86_nxvm_board_keyboard_receive_native_bytes | 8 | 8 |
| x86_nxvm_board_set_xt_ppi_fault_input | 4 | 4 |
| x86_nxvm_board_reset_devices | 10 | 10 |
| x86_nxvm_board_finalize_devices | 5 | 5 |
| x86_nxvm_board_configure_xt_ppi_speaker | 2 | removed |
| x86_nxvm_board_set_xt_ppi_speaker | 5 | removed |
| x86_nxvm_board_refresh_nmi | 4 | 4 |
| x86_nxvm_board_get_speaker_observation | 5 | 5 |
| x86_nxvm_board_hdc_topology_is_valid | 26 | 29 |
| x86_nxvm_board_configure_hdc | 21 | 21 |
| x86_nxvm_board_service_ata_dma | 3 | 3 |
| x86_nxvm_board_plan_validate | 38 | 39 |
| x86_nxvm_board_pc_at_topology_materialize | 15 | 15 |
| x86_nxvm_board_pc_at_values_create | 4 | 4 |
| x86_nxvm_board_vadp_configure | 36 | 36 |
| x86_hdc_select_wd_step_rate | 2 | 1 |
| x86_hdc_dma_media | 7 | 7 |
| x86_hdc_service_ata_dma | 14 | 14 |
| x86_hdc_execute_command | 47 | 42 |
| x86_xebec_reset | 3 | 3 |
| x86_xebec_response | 4 | 4 |
| x86_xebec_request_dma | 3 | 3 |
| x86_xebec_release_dma | 3 | 3 |
| x86_xebec_sync_dma_request | 5 | 5 |
| x86_xebec_address_geometry | 2 | 2 |
| x86_xebec_sector | 11 | 11 |
| x86_xebec_prepare_sector | 14 | 14 |
| x86_xebec_transfer_sector | 17 | 17 |
| x86_xebec_format_track | 16 | 16 |
| x86_xebec_format_drive | 6 | 6 |
| x86_xebec_fail | 2 | 2 |
| x86_xebec_next_sector | 4 | 4 |
| x86_xebec_start_transfer | 9 | 9 |
| x86_xebec_command_is_defined | 8 | 8 |
| x86_xebec_complete_dcb | 62 | 62 |
| x86_xebec_schedule_dcb_completion | 2 | 2 |
| x86_xebec_port_read | 11 | 11 |
| x86_xebec_port_write | 14 | 14 |
| x86_hdc_read | 23 | 23 |
| x86_hdc_write | 34 | 34 |
| x86_hdc_dma_read | 12 | 12 |
| x86_hdc_dma_write | 13 | 13 |
| x86_hdc_terminal_count | 4 | 4 |
| x86_hdc_create | 11 | 13 |
| x86_hdc_reset_controller | 4 | 4 |
| x86_hdc_service | 7 | 7 |
| x86_video_cga_read | 4 | 4 |
| x86_video_cga_write | 4 | 4 |
| x86_video_cga_query | 4 | 4 |
| x86_video_configure_cga_memory | 3 | 3 |
| x86_video_memory_read_selected | 8 | 10 |
| x86_video_memory_write | 8 | 10 |
| x86_video_memory_query | 7 | 9 |
| machine_smoke.c vm_xt_5160_268_contract_is_fixed | 70 | 70 |
| nxvm_cga_graphics_system_smoke.c main | 21 | 21 |
| board_binding_fixture.c board_test_xt_ppi | 2 | removed |
| board_binding_fixture.c test_board_device_failure | 6 | 7 |
| board_cga_graphics_port_smoke.c main | 66 | 66 |
| board_display_authority_smoke.c display_cga_clock_routing | 20 | 20 |
| board_ega_sequencer_port_smoke.c main | 20 | 20 |
| x86_nxvm_test_hdc_test_ibm_wd1003 | 81 | 81 |
| board_smoke.c check_board | 10 | 10 |
| board_xebec_wiring_smoke.c main | 170 | 170 |
| x86_nxvm_test_xt_ppi_keyboard_path | 84 | 84 |
| x86_nxvm_test_xt_ppi_parity_nmi_path | 29 | 29 |
| x86_nxvm_test_xt_keyboard_reset_bat_path | 39 | 39 |
| x86_nxvm_test_xt_keyboard_repeat_path | 38 | 38 |
| x86_nxvm_test_xt_keyboard_refused_completion | 44 | 44 |
| x86_nxvm_test_xt_teardown_order | 4 | 4 |
| x86_nxvm_test_xt_keyboard_deadline_path | 21 | 21 |
| board_ram_create_smoke.c configuration_board_publication | 8 | 8 |
| port_assembly_fixture.c port_assembly_create_failure | 13 | 13 |
| machine_board_timing_qualification_smoke.c scheduler_board_timing_qualification | 22 | 22 |
| machine_board_timing_qualification_smoke.c scheduler_pic_relative_deadline | 18 | 18 |
| machine_input_display_smoke.c input_display_lifecycle_guards | 26 | 26 |
| port_assembly_board_fixture.c test_port_assembly_hdc_try | 2 | 4 |
| hdc_allocation_smoke.c main | 8 | 10 |
| hdc_contract_smoke.c create | 2 | 4 |
| hdc_contract_smoke.c run_deadline_boundary | 24 | 26 |
| hdc_taskfile_smoke.c fixture_pio_interrupts | 48 | 50 |
| cga_graphics_smoke.c main | 67 | 67 |
| video_contract_smoke.c main | 243 | 243 |
| video_inspection_smoke.c main | 11 | 11 |
| impact.js receivers | 9 | 10 |
| xt_binding.c xt_valid | added | 1 |
| xt_binding.c xt_create | added | 2 |
| xt_binding.c xt_wire | added | 2 |
| xt_binding.c xt_reset | added | 1 |
| xt_binding.c xt_destroy | added | 1 |
| wd1003.c wd_command | added | 6 |
| board_binding_fixture.c reject_keyboard | added | 1 |
| layers.js changes | added | 7 |

### Published SHA-256

| File | Digest |
| --- | --- |
| assets/nxvm/nxvm_0_5_0600_x64.exe | 3a8f509b55ff6293fed1ba7e7a45f9a08a258c13cf97cde67bd9b78af3bd201f |
| assets/nxvm/nxvm_0_5_0600_whp.exe | 5f25e979518953e5b7df341a1e0b0418cd1439ddfa33a415fcfa98191433818b |
| assets/mypc110/mypc110_x64.exe | d64a5d3c6448ba696ebc0de93d35705610aa3165411eef514dd01dcb36f08b08 |
| assets/mypc110/mypc110_whp.exe | 5b30fcae56469fd39d254d65c84766af445b6ee156edf9862198c61d7c1c7526 |
| assets/myob300/myob300_0_5_0600_x64.exe | a19f15a72308d329f97430d56e572538537c15b19b7c63c27aea6c7d8263d566 |
| assets/myob300/myob300_0_5_0600_whp.exe | fadaa5351872fd52ea588f1fcf6e09c1edc8e7e0526228e0363ae6cee8c79c6c |
| assets/mynes/mynes_0_0_0044_x64.exe | 975e17076b03a68f541f8ea80c7231cddd0fdab8543d6e350d44eade4e3e2938 |
| assets/myraidenii/myraidenii_0_0_0007_x64.exe | c234de37d3fa9720399ffa186e6ac7b311c78dfa73a5266003f70771700619d3 |
| assets/my5160/my5160_0_5_0600_x64.exe | 42f875e652656ad3424e67a2426734fc931c7be696e9cbd4f707f257bf4e0ec7 |
| assets/my5170/my5170_0_5_0600_x64.exe | f495379e66bf50573ba63412ef1c0e23fc8a53be324b32a895625d25c16e8822 |
| assets/runos/runos.exe | 2714b52bef0f9bbf5a0a868e824cd025867da8048d9631e686b2347e19b6d4ec |
| assets/nxvm/nxvm_0_5_0600_x86.exe | e57d346848b6141ce2e9a5e91212a96dba4db83de67f8fe6f10c30243e316171 |
| assets/mypc110/mypc110_x86.exe | 0508306f2b7a6ce0426775b71ead36079c8248f21b41668b5e9fabdb9c330099 |
| assets/myob300/myob300_0_5_0600_x86.exe | a8108ff394157cc2f3e3ee3c7e22d0054ea410e838369635b1dfcc2ab069517d |
| assets/mynes/mynes_0_0_0044_x86.exe | a2f0f68c9e8ae07cf51ad9310bbb4a07312c26fbd7146333a40148689c0b4c8f |
| assets/myraidenii/myraidenii_0_0_0007_x86.exe | d900afa20b212b85986ff27f4efc7b9c39dc8a80780c105c87edd2e3a748282c |
| assets/my5160/my5160_0_5_0600_x86.exe | 7b7e5c3c4c0ea8ebeffc5f8242e98e4311e22eece85d71c1833698422e8beb64 |
| assets/my5170/my5170_0_5_0600_x86.exe | 56072c8913f764d5de895e34dacaf149c5f4b165c05a212a2aa2e7752a7e53da |
