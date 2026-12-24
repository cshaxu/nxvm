# Included by the package's single CMake entry; no second project or graph.
set(NXVM_BOARD_TEST_TARGETS)
set(NXVM_TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")

add_executable(vm-profile-contract-smoke ${NXVM_TEST_ROOT}/board-base/profile_contract_smoke.c)
target_link_libraries(vm-profile-contract-smoke PRIVATE nxvm-hardware-board-support)
add_test(NAME unit.vm-profile-contract-smoke COMMAND vm-profile-contract-smoke)
set_tests_properties(unit.vm-profile-contract-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS vm-profile-contract-smoke)
shared_register_test(nxvm-hardware board-base/construction_helpers nxvm-hardware-board-support)
shared_register_test(nxvm-hardware board-base/board_neutral_controller nxvm-hardware-board-base)
shared_register_test(nxvm-hardware board-base/at_contract nxvm-hardware-board-support)
shared_register_test(nxvm-hardware board-base/at_assembly nxvm-hardware-board-support)
add_executable(nxvm-hardware-board-rom-mapping-test ${NXVM_TEST_ROOT}/board-base/rom_mapping_smoke.c)
target_link_libraries(nxvm-hardware-board-rom-mapping-test PRIVATE nxvm-hardware-board-support)
if(MSVC)
    target_compile_options(nxvm-hardware-board-rom-mapping-test PRIVATE /UNDEBUG)
else()
    target_compile_options(nxvm-hardware-board-rom-mapping-test PRIVATE -UNDEBUG)
endif()
add_test(NAME nxvm-hardware.rom-mapping COMMAND nxvm-hardware-board-rom-mapping-test)
set_tests_properties(nxvm-hardware.rom-mapping PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-rom-mapping-test)

add_executable(vm-keyboard-set1-mapper-smoke ${NXVM_TEST_ROOT}/adapter/keyboard_mapper_smoke.c)
target_link_libraries(vm-keyboard-set1-mapper-smoke PRIVATE
    nxvm-hardware-adapter nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.vm-keyboard-set1-mapper-smoke COMMAND vm-keyboard-set1-mapper-smoke)
set_tests_properties(unit.vm-keyboard-set1-mapper-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS vm-keyboard-set1-mapper-smoke)
shared_register_test(nxvm-hardware adapter/mouse_mapper nxvm-hardware-adapter)
add_executable(nxvm-hardware-board-provider-composition-smoke ${NXVM_TEST_ROOT}/board-base/machine_provider_composition_smoke.c)
target_link_libraries(nxvm-hardware-board-provider-composition-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-provider-composition-smoke COMMAND nxvm-hardware-board-provider-composition-smoke)
set_tests_properties(unit.nxvm-hardware-board-provider-composition-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-provider-composition-smoke)


add_executable(nxvm-hardware-board-arbitration-smoke ${NXVM_TEST_ROOT}/board-base/machine_arbitration_smoke.c)
target_link_libraries(nxvm-hardware-board-arbitration-smoke PRIVATE
    nxvm-hardware-board-base-observable x86-core-machine-observable)
add_test(NAME unit.nxvm-hardware-board-arbitration-smoke COMMAND nxvm-hardware-board-arbitration-smoke)
set_tests_properties(unit.nxvm-hardware-board-arbitration-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-arbitration-smoke)

add_executable(nxvm-hardware-board-reset-rom-alias-smoke
    ${NXVM_TEST_ROOT}/board-base/composition/machine_reset_rom_alias_smoke.c ${NXVM_TEST_ROOT}/board-base/absent_memory_fixture.c)
target_link_libraries(nxvm-hardware-board-reset-rom-alias-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-reset-rom-alias-smoke COMMAND nxvm-hardware-board-reset-rom-alias-smoke)
set_tests_properties(unit.nxvm-hardware-board-reset-rom-alias-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-reset-rom-alias-smoke)

# Observe the real Core scheduler's outgoing CPU grant at its owning test.
add_executable(nxvm-hardware-media-provider-smoke
    ${NXVM_TEST_ROOT}/board-base/board_media_provider_smoke.c)
target_link_libraries(nxvm-hardware-media-provider-smoke PRIVATE nxvm-hardware-board-support)
add_test(NAME unit.nxvm-hardware-media-provider-smoke COMMAND nxvm-hardware-media-provider-smoke)
set_tests_properties(unit.nxvm-hardware-media-provider-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-media-provider-smoke)
foreach(board_case IN ITEMS port-ownership debug-state control-state)
    string(REPLACE "-" "_" board_file "${board_case}")
    set(board_target "machine-${board_case}-board-smoke")
    add_executable(${board_target} "${NXVM_TEST_ROOT}/board-base/machine_${board_file}_board_smoke.c")
    target_link_libraries(${board_target} PRIVATE nxvm-hardware-board-base x86-core-machine)
    add_test(NAME "unit.${board_target}" COMMAND ${board_target})
    set_tests_properties("unit.${board_target}" PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
    list(APPEND NXVM_BOARD_TEST_TARGETS ${board_target})
endforeach()
add_executable(machine-cli-sti-interrupt-smoke ${NXVM_TEST_ROOT}/board-base/machine_cli_sti_interrupt_smoke.c)
target_link_libraries(machine-cli-sti-interrupt-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.machine-cli-sti-interrupt-smoke COMMAND machine-cli-sti-interrupt-smoke)
set_tests_properties(unit.machine-cli-sti-interrupt-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS machine-cli-sti-interrupt-smoke)
add_executable(nxvm-hardware-board-cli-sti-smoke ${NXVM_TEST_ROOT}/board-base/board_cli_sti_profiles_smoke.c)
target_link_libraries(nxvm-hardware-board-cli-sti-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-cli-sti-smoke COMMAND nxvm-hardware-board-cli-sti-smoke)
set_tests_properties(unit.nxvm-hardware-board-cli-sti-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-cli-sti-smoke)
add_executable(nxvm-hardware-board-hlt-smoke ${NXVM_TEST_ROOT}/board-base/board_hlt_profiles_smoke.c)
target_link_libraries(nxvm-hardware-board-hlt-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-hlt-smoke COMMAND nxvm-hardware-board-hlt-smoke)
set_tests_properties(unit.nxvm-hardware-board-hlt-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-hlt-smoke)
add_executable(machine-interrupt-entry-smoke ${NXVM_TEST_ROOT}/board-base/machine_interrupt_entry_smoke.c)
target_link_libraries(machine-interrupt-entry-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.machine-interrupt-entry-smoke COMMAND machine-interrupt-entry-smoke)
set_tests_properties(unit.machine-interrupt-entry-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS machine-interrupt-entry-smoke)
add_executable(nxvm-hardware-board-software-int-smoke ${NXVM_TEST_ROOT}/board-base/board_software_int_profiles_smoke.c)
target_link_libraries(nxvm-hardware-board-software-int-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-software-int-smoke COMMAND nxvm-hardware-board-software-int-smoke)
set_tests_properties(unit.nxvm-hardware-board-software-int-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-software-int-smoke)
add_executable(machine-vm86-delivery-smoke ${NXVM_TEST_ROOT}/board-base/machine_vm86_delivery_smoke.c)
target_link_libraries(machine-vm86-delivery-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.machine-vm86-delivery-smoke COMMAND machine-vm86-delivery-smoke)
set_tests_properties(unit.machine-vm86-delivery-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS machine-vm86-delivery-smoke)
add_executable(machine-hardware-delivery-smoke ${NXVM_TEST_ROOT}/board-base/machine_hardware_delivery_smoke.c)
target_link_libraries(machine-hardware-delivery-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.machine-hardware-delivery-smoke COMMAND machine-hardware-delivery-smoke)
set_tests_properties(unit.machine-hardware-delivery-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS machine-hardware-delivery-smoke)
add_executable(machine-vm86-lgdt-lidt-smoke ${NXVM_TEST_ROOT}/board-base/machine_vm86_lgdt_lidt_smoke.c)
target_link_libraries(machine-vm86-lgdt-lidt-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.machine-vm86-lgdt-lidt-smoke COMMAND machine-vm86-lgdt-lidt-smoke)
set_tests_properties(unit.machine-vm86-lgdt-lidt-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS machine-vm86-lgdt-lidt-smoke)
add_executable(nxvm-hardware-board-iret-smoke ${NXVM_TEST_ROOT}/board-base/board_iret_profiles_smoke.c)
target_link_libraries(nxvm-hardware-board-iret-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-iret-smoke COMMAND nxvm-hardware-board-iret-smoke)
set_tests_properties(unit.nxvm-hardware-board-iret-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-iret-smoke)
add_executable(nxvm-hardware-board-interrupt-return-composition-smoke
    ${NXVM_TEST_ROOT}/board-base/board_interrupt_return_composition_smoke.c)
target_link_libraries(nxvm-hardware-board-interrupt-return-composition-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-interrupt-return-composition-smoke COMMAND nxvm-hardware-board-interrupt-return-composition-smoke)
set_tests_properties(unit.nxvm-hardware-board-interrupt-return-composition-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-interrupt-return-composition-smoke)
shared_register_test(nxvm-hardware board-base/display_provider nxvm-hardware-board-support)
shared_register_test(nxvm-hardware board-base/board "nxvm-hardware-xt-binding;nxvm-hardware-board-base" x86-core-machine)
shared_register_test(nxvm-hardware board-base/pit_ports nxvm-hardware-board-support x86-core-machine)
shared_register_test(nxvm-hardware board-base/dma_ports nxvm-hardware-board-support x86-core-machine)
shared_register_test(nxvm-hardware board-at/parity nxvm-hardware-board-at x86-core-machine)
shared_register_test(nxvm-hardware board-base/board_kbc_aux_port nxvm-hardware-board-base x86-core-machine)
target_sources(nxvm-hardware-test-board-base-board_kbc_aux_port PRIVATE
    "$<TARGET_OBJECTS:board-fixture-at-kbc>")
add_executable(nxvm-hardware-board-kbc-serial-cadence-smoke
    "${NXVM_TEST_ROOT}/board-at/board_kbc_serial_cadence_smoke.c")
target_link_libraries(nxvm-hardware-board-kbc-serial-cadence-smoke PRIVATE nxvm-hardware-board-at x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-kbc-serial-cadence-smoke COMMAND nxvm-hardware-board-kbc-serial-cadence-smoke)
set_tests_properties(unit.nxvm-hardware-board-kbc-serial-cadence-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-kbc-serial-cadence-smoke)
add_executable(nxvm-hardware-board-rtc-storage-smoke ${NXVM_TEST_ROOT}/board-base/machine_rtc_storage_smoke.c)
target_link_libraries(nxvm-hardware-board-rtc-storage-smoke PRIVATE
    nxvm-hardware-board-base-observable x86-core-machine-observable)
add_test(NAME unit.nxvm-hardware-board-rtc-storage-smoke COMMAND nxvm-hardware-board-rtc-storage-smoke)
set_tests_properties(unit.nxvm-hardware-board-rtc-storage-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-rtc-storage-smoke)

add_executable(nxvm-hardware-board-time-smoke
    ${NXVM_TEST_ROOT}/board-base/machine_time_smoke.c
    $<TARGET_OBJECTS:board-fixture-composition>)
target_link_libraries(nxvm-hardware-board-time-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-time-smoke COMMAND nxvm-hardware-board-time-smoke)
set_tests_properties(unit.nxvm-hardware-board-time-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-time-smoke)

add_executable(nxvm-hardware-board-competition-smoke
    ${NXVM_TEST_ROOT}/board-base/machine_competition_smoke.c
    $<TARGET_OBJECTS:board-fixture-composition>
    ${NXVM_TEST_ROOT}/board-base/support/composition_fixture.c)
target_link_libraries(nxvm-hardware-board-competition-smoke PRIVATE
    nxvm-hardware-board-base-observable x86-core-machine-observable)
add_test(NAME unit.nxvm-hardware-board-competition-smoke COMMAND nxvm-hardware-board-competition-smoke)
set_tests_properties(unit.nxvm-hardware-board-competition-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-competition-smoke)

nxvm_suite(board-disk LINK nxvm-hardware-ata-dma nxvm-hardware-xebec nxvm-hardware-wd1003 nxvm-hardware-board-base x86-core-machine CASES
    "nxvm-hardware-board-hdc-smoke|board-base/board_hdc_smoke.c"
    "nxvm-hardware-board-xebec-wiring-smoke|board-base/board_xebec_wiring_smoke.c")
nxvm_suite(board-floppy LINK nxvm-hardware-board-base x86-core-machine CASES
    "nxvm-hardware-board-fdc-topology-port-smoke|board-base/board_fdc_topology_port_smoke.c"
    "nxvm-hardware-board-fdc-media-change-port-smoke|board-base/board_fdc_media_change_port_smoke.c"
    "nxvm-hardware-board-fdc-smoke|board-base/board_fdc_smoke.c")
nxvm_suite(board-clock LINK nxvm-hardware-board-base x86-core-machine CASES
    "nxvm-hardware-board-dma-binding-token-smoke|board-base/board_dma_binding_token_smoke.c"
    "nxvm-hardware-board-auxiliary-pit-smoke|board-base/board_auxiliary_pit_smoke.c"
    "nxvm-hardware-board-pit-divider-smoke|board-base/board_pit_divider_smoke.c"
    "nxvm-hardware-board-rtc-smoke|board-base/board_rtc_smoke.c"
    "nxvm-hardware-board-rtc-cmos-smoke|board-base/board_rtc_cmos_smoke.c"
    "nxvm-hardware-board-dma-rtc-authority-smoke|board-base/board_dma_rtc_authority_smoke.c")
nxvm_suite(board-data LINK nxvm-hardware-board-base x86-core-machine CASES
    "nxvm-hardware-board-gpr-mov-smoke|board-base/board_gpr_mov_smoke.c"
    "nxvm-hardware-board-gpr-push-pop-smoke|board-base/board_gpr_push_pop_smoke.c"
    "nxvm-hardware-board-lea-smoke|board-base/board_lea_smoke.c"
    "nxvm-hardware-board-moffs-smoke|board-base/board_moffs_smoke.c"
    "nxvm-hardware-board-sign-extend-smoke|board-base/board_sign_extend_smoke.c"
    "nxvm-hardware-board-xchg-smoke|board-base/board_xchg_smoke.c"
    "nxvm-hardware-board-push-immediate-smoke|board-base/board_push_immediate_smoke.c"
    "nxvm-hardware-board-pusha-popa-smoke|board-base/board_pusha_popa_smoke.c"
    "nxvm-hardware-board-enter-leave-smoke|board-base/board_enter_leave_smoke.c"
    "nxvm-hardware-board-legacy-sreg-stack-smoke|board-base/board_legacy_sreg_stack_smoke.c"
    "nxvm-hardware-board-les-lds-board-smoke|board-base/board_les_lds_board_smoke.c"
    "nxvm-hardware-board-les-lds-smoke|board-base/board_les_lds_smoke.c"
    "nxvm-hardware-board-lss-lfs-lgs-smoke|board-base/board_lss_lfs_lgs_smoke.c"
    "nxvm-hardware-board-sreg-mov-smoke|board-base/board_sreg_mov_smoke.c"
    "nxvm-hardware-board-prefix-attributes-smoke|board-base/board_prefix_attributes_smoke.c")
nxvm_suite(board-alu LINK nxvm-hardware-board-base x86-core-machine CASES
    "nxvm-hardware-board-bit-scan-smoke|board-base/board_bit_scan_smoke.c"
    "nxvm-hardware-board-bit-test-smoke|board-base/board_bit_test_smoke.c"
    "nxvm-hardware-board-double-shift-smoke|board-base/board_double_shift_smoke.c"
    "nxvm-hardware-board-imul2-smoke|board-base/board_imul2_smoke.c"
    "nxvm-hardware-board-imul-immediate-smoke|board-base/board_imul_immediate_profiles_smoke.c"
    "nxvm-hardware-board-rotate-smoke|board-base/board_rotate_smoke.c"
    "nxvm-hardware-board-setcc-smoke|board-base/board_setcc_smoke.c"
    "nxvm-hardware-board-direct-flags-board-smoke|board-base/board_direct_flags_board_smoke.c"
    "nxvm-hardware-board-lahf-sahf-board-smoke|board-base/board_lahf_sahf_board_smoke.c"
    "nxvm-hardware-board-pushf-popf-board-smoke|board-base/board_pushf_popf_board_smoke.c"
    "nxvm-hardware-board-inc-dec-first-group-board-smoke|board-base/board_inc_dec_first_group_board_smoke.c"
    "nxvm-hardware-board-inc-dec-second-group-board-smoke|board-base/board_inc_dec_second_group_board_smoke.c"
    "nxvm-hardware-board-inc-dec-final-group-board-smoke|board-base/board_inc_dec_final_group_board_smoke.c")
nxvm_suite(board-strings LINK nxvm-hardware-board-base x86-core-machine CASES
    "machine-lods-board-smoke|board-base/machine_lods_board_smoke.c"
    "machine-movs-board-smoke|board-base/machine_movs_board_smoke.c"
    "machine-scas-board-smoke|board-base/machine_scas_board_smoke.c"
    "machine-stos-board-smoke|board-base/machine_stos_board_smoke.c"
    "machine-cmps-board-smoke|board-base/machine_cmps_board_smoke.c"
    "machine-arpl-board-smoke|board-base/machine_arpl_board_smoke.c"
    "machine-bound-board-smoke|board-base/machine_bound_board_smoke.c"
    "machine-port-io-board-smoke|board-base/machine_port_io_board_smoke.c"
    "machine-port-strings-board-smoke|board-base/machine_port_strings_board_smoke.c"
    "machine-table-register-board-smoke|board-base/machine_table_register_board_smoke.c")
nxvm_suite(board-video LINK nxvm-hardware-cga nxvm-hardware-board-base x86-core-machine CASES
    "nxvm-hardware-board-cga-graphics-port-smoke|board-base/board_cga_graphics_port_smoke.c"
    "nxvm-hardware-board-cga-640-port-smoke|board-base/board_cga_640_port_smoke.c"
    "nxvm-hardware-board-ega-controller-port-smoke|board-base/board_ega_controller_port_smoke.c"
    "nxvm-hardware-board-ega-sequencer-port-smoke|board-base/board_ega_sequencer_port_smoke.c"
    "nxvm-hardware-board-ega-planar-port-smoke|board-base/board_ega_planar_port_smoke.c"
    "nxvm-hardware-board-display-authority-smoke|board-base/board_display_authority_smoke.c"
    "nxvm-hardware-board-ega-external-port-smoke|board-base/board_ega_external_port_smoke.c")

add_library(nxvm-hardware-board-instruction-fixture OBJECT board-base/support/instruction_fixture.c)
target_link_libraries(nxvm-hardware-board-instruction-fixture PRIVATE nxvm-hardware-board-base x86-core-machine)
foreach(target IN ITEMS nxvm-hardware-board-cli-sti-smoke nxvm-hardware-board-hlt-smoke
        nxvm-hardware-board-iret-smoke nxvm-hardware-board-software-int-smoke
        nxvm-hardware-suite-board-data nxvm-hardware-suite-board-alu)
    target_link_libraries(${target} PRIVATE nxvm-hardware-board-instruction-fixture)
endforeach()

foreach(pic_case IN ITEMS irq-lifecycle command-priority ocw3 lifecycle)
    string(REPLACE "-" "_" pic_file "${pic_case}")
    set(pic_target "nxvm-hardware-board-pic-${pic_case}-smoke")
    add_executable(${pic_target} "${NXVM_TEST_ROOT}/board-base/board_pic_${pic_file}_smoke.c")
    target_link_libraries(${pic_target} PRIVATE nxvm-hardware-board-base x86-core-machine)
    add_test(NAME "unit.${pic_target}" COMMAND ${pic_target})
    set_tests_properties("unit.${pic_target}" PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
    list(APPEND NXVM_BOARD_TEST_TARGETS ${pic_target})
endforeach()

add_executable(nxvm-hardware-board-pit-irq0-smoke ${NXVM_TEST_ROOT}/board-base/board_pit_irq0_smoke.c)
target_link_libraries(nxvm-hardware-board-pit-irq0-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-pit-irq0-smoke COMMAND nxvm-hardware-board-pit-irq0-smoke)
set_tests_properties(unit.nxvm-hardware-board-pit-irq0-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-pit-irq0-smoke)

add_executable(nxvm-hardware-board-dma-channel-smoke ${NXVM_TEST_ROOT}/board-base/board_dma_channel_smoke.c)
target_link_libraries(nxvm-hardware-board-dma-channel-smoke PRIVATE nxvm-hardware-board-support x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-dma-channel-smoke COMMAND nxvm-hardware-board-dma-channel-smoke)
set_tests_properties(unit.nxvm-hardware-board-dma-channel-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-dma-channel-smoke)

add_executable(machine-fpu-irq-smoke ${NXVM_TEST_ROOT}/board-base/machine_fpu_irq_smoke.c)
target_link_libraries(machine-fpu-irq-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.machine-fpu-irq-smoke COMMAND machine-fpu-irq-smoke)
set_tests_properties(unit.machine-fpu-irq-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS machine-fpu-irq-smoke)
add_executable(nxvm-hardware-board-kbc-controller-smoke
    ${NXVM_TEST_ROOT}/board-base/board_kbc_controller_smoke.c
    $<TARGET_OBJECTS:board-fixture-at-kbc>
    ${NXVM_TEST_ROOT}/board-base/kbc_cpu_irq_fixture.c)
target_link_libraries(nxvm-hardware-board-kbc-controller-smoke PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-kbc-controller-smoke COMMAND nxvm-hardware-board-kbc-controller-smoke)
set_tests_properties(unit.nxvm-hardware-board-kbc-controller-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-kbc-controller-smoke)

add_executable(nxvm-hardware-board-xt-ppi-keyboard-smoke
    ${NXVM_TEST_ROOT}/board-base/board_xt_ppi_keyboard_smoke.c
    $<TARGET_OBJECTS:board-fixture-xt-kbc>)
target_link_libraries(nxvm-hardware-board-xt-ppi-keyboard-smoke PRIVATE nxvm-hardware-xt-binding nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-xt-ppi-keyboard-smoke COMMAND nxvm-hardware-board-xt-ppi-keyboard-smoke)
set_tests_properties(unit.nxvm-hardware-board-xt-ppi-keyboard-smoke PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-xt-ppi-keyboard-smoke)
shared_register_test(nxvm-hardware board-xt/controller_registration nxvm-hardware-board-xt x86-core-machine)
target_sources(nxvm-hardware-test-board-xt-controller_registration PRIVATE
    $<TARGET_OBJECTS:board-fixture-xt-kbc>)

add_executable(nxvm-hardware-board-cpu-pic-lifecycle-smoke
    ${NXVM_TEST_ROOT}/board-base/machine_cpu_pic_lifecycle_smoke.c)
target_link_libraries(nxvm-hardware-board-cpu-pic-lifecycle-smoke PRIVATE
    nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-cpu-pic-lifecycle-smoke
    COMMAND nxvm-hardware-board-cpu-pic-lifecycle-smoke)
set_tests_properties(unit.nxvm-hardware-board-cpu-pic-lifecycle-smoke
    PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-cpu-pic-lifecycle-smoke)

add_executable(nxvm-hardware-board-board-timing-qualification-smoke
    ${NXVM_TEST_ROOT}/board-base/machine_board_timing_qualification_smoke.c)
target_link_libraries(nxvm-hardware-board-board-timing-qualification-smoke PRIVATE nxvm-hardware-xt-binding
    nxvm-hardware-board-base x86-core-machine)
add_test(NAME unit.nxvm-hardware-board-board-timing-qualification-smoke
    COMMAND nxvm-hardware-board-board-timing-qualification-smoke)
set_tests_properties(unit.nxvm-hardware-board-board-timing-qualification-smoke
    PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_BOARD_TEST_TARGETS nxvm-hardware-board-board-timing-qualification-smoke)

# PC-composition cases formerly registered by the inner x86 suite.
shared_register_test(nxvm-hardware board-base/composition/dma_route_rollback x86-core-machine nxvm-hardware-board-support)
foreach(core_case IN ITEMS
    "nxvm-hardware-board-input-display-smoke|board-base/machine_input_display_smoke.c|nxvm-hardware-board-base-observable"
    "nxvm-hardware-board-controller-authority-smoke|board-base/board_controller_authority_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-board-binding-identity-smoke|board-base/composition/machine_board_binding_identity_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-ram-create-smoke|board-base/composition/board_ram_create_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-port-rollback-smoke|board-base/composition/port_assembly_core_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-plan-smoke|board-base/board_plan_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-instance-smoke|board-base/composition/machine_instance_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-checked-memory-smoke|board-base/composition/machine_checked_memory_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-timing-checkpoint-smoke|board-base/machine_timing_checkpoint_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-ega-registration-transaction-smoke|board-base/composition/board_ega_registration_transaction_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-planar-parity-nmi-smoke|board-base/board_planar_parity_nmi_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-competition-80386-smoke|board-base/composition/machine_80386_dma_hold_smoke.c|nxvm-hardware-board-base-observable"
    "nxvm-hardware-board-pic-phase-smoke|board-base/composition/board_pic_phase_smoke.c|nxvm-hardware-board-base-observable"
    "nxvm-hardware-board-cpu-reset-identity-smoke|board-base/composition/machine_cpu_reset_identity_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-transaction-smoke|board-base/composition/machine_transaction_smoke.c|nxvm-hardware-board-base-observable"
    "nxvm-hardware-board-explicit-time-smoke|board-base/composition/machine_explicit_time_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-timeline-smoke|board-base/composition/machine_timeline_smoke.c|nxvm-hardware-board-base"
    "machine-arithmetic-data-timing-smoke|board-base/composition/machine_arithmetic_data_timing_smoke.c|nxvm-hardware-board-base"
    "machine-control-stack-timing-smoke|board-base/composition/machine_control_stack_timing_smoke.c|nxvm-hardware-board-base"
    "machine-legacy-timing-normalization-smoke|board-base/composition/machine_legacy_timing_normalization_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-board-firmware-capability-smoke|board-base/composition/machine_firmware_capability_smoke.c|nxvm-hardware-board-base"
)
    string(REPLACE "|" ";" core_fields "${core_case}")
    list(GET core_fields 0 core_target)
    list(GET core_fields 1 core_source)
    list(GET core_fields 2 core_library)
    add_executable(${core_target} "${core_source}")
    target_link_libraries(${core_target} PRIVATE ${core_library})
    add_test(NAME "unit.${core_target}" COMMAND ${core_target})
    set_tests_properties("unit.${core_target}" PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
    list(APPEND NXVM_BOARD_TEST_TARGETS ${core_target})
endforeach()
target_link_libraries(nxvm-hardware-board-transaction-smoke PRIVATE x86-core-machine-observable)
target_sources(nxvm-hardware-board-transaction-smoke PRIVATE
    $<TARGET_OBJECTS:board-fixture-dma>)
target_link_libraries(nxvm-hardware-board-input-display-smoke PRIVATE nxvm-hardware-xt-binding x86-core-machine-observable)
target_link_libraries(nxvm-hardware-board-firmware-capability-smoke PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-board-controller-authority-smoke PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-board-board-binding-identity-smoke PRIVATE x86-core-machine)
target_sources(nxvm-hardware-board-board-binding-identity-smoke PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>)
target_link_libraries(nxvm-hardware-board-ram-create-smoke PRIVATE nxvm-hardware-xt-binding x86-core-machine)
target_sources(nxvm-hardware-board-ram-create-smoke PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>)
target_link_libraries(nxvm-hardware-board-port-rollback-smoke PRIVATE nxvm-hardware-xt-binding x86-core-machine)
target_link_libraries(nxvm-hardware-board-plan-smoke PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-board-instance-smoke PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-board-checked-memory-smoke PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-board-timing-checkpoint-smoke PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-board-planar-parity-nmi-smoke PRIVATE x86-core-machine)
target_sources(nxvm-hardware-board-planar-parity-nmi-smoke PRIVATE
    ${NXVM_TEST_ROOT}/board-base/composition/planar_parity_fixture.c)
target_link_libraries(nxvm-hardware-board-ega-registration-transaction-smoke PRIVATE x86-core-machine)
target_sources(nxvm-hardware-board-ega-registration-transaction-smoke PRIVATE
    ${NXVM_TEST_ROOT}/board-base/video_registration_fixture.c)
target_sources(nxvm-hardware-board-plan-smoke PRIVATE
    ${NXVM_TEST_ROOT}/board-base/composition/plan_core_fixture.c
    $<TARGET_OBJECTS:board-fixture-binding>)
target_sources(nxvm-hardware-board-port-rollback-smoke PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>
    $<TARGET_OBJECTS:board-fixture-ports>)
target_link_libraries(nxvm-hardware-board-competition-80386-smoke PRIVATE x86-core-machine-observable)
target_sources(nxvm-hardware-board-competition-80386-smoke PRIVATE
    $<TARGET_OBJECTS:board-fixture-dma>)
target_link_libraries(nxvm-hardware-board-pic-phase-smoke PRIVATE x86-core-machine-observable)
target_link_libraries(nxvm-hardware-board-cpu-reset-identity-smoke PRIVATE x86-core-machine)

target_link_libraries(nxvm-hardware-board-timeline-smoke PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-board-explicit-time-smoke PRIVATE x86-core-machine)
target_link_libraries(machine-arithmetic-data-timing-smoke PRIVATE x86-core-machine)
target_link_libraries(machine-control-stack-timing-smoke PRIVATE x86-core-machine)
target_link_libraries(machine-legacy-timing-normalization-smoke PRIVATE x86-core-machine)

foreach(cpu_pic_case IN ITEMS idt-privilege outer-iret protected-far protected-data task-switch16)
    string(REPLACE "-" "_" cpu_pic_file "${cpu_pic_case}")
    set(cpu_pic_target "machine-${cpu_pic_case}-pic-board-smoke")
    add_executable(${cpu_pic_target}
        "${NXVM_TEST_ROOT}/board-base/chips/cpu/machine_${cpu_pic_file}_pic_board_smoke.c")
    target_link_libraries(${cpu_pic_target} PRIVATE x86-core-soft-cpu nxvm-hardware-board-base x86-core-machine)
    add_test(NAME "unit.${cpu_pic_target}" COMMAND ${cpu_pic_target})
    set_tests_properties("unit.${cpu_pic_target}" PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
    list(APPEND NXVM_BOARD_TEST_TARGETS ${cpu_pic_target})
endforeach()
nxvm_suite(composition LINK nxvm-hardware-board-base x86-core-machine CASES
    board-base/composition/board_80286_protected_mode
    board-base/composition/board_call_gate_privilege_entry_board
    board-base/composition/board_fs_gs_stack
    board-base/composition/board_legacy_alu
    board-base/composition/board_legacy_lock
    board-base/composition/board_movx
    board-base/composition/board_operand_address
    board-base/composition/board_protected_16_call_gate_board
    board-base/composition/board_protected_16_external_board
    board-base/composition/board_protected_16_gate_board
    board-base/composition/board_protected_16_outer_board
    board-base/composition/board_protected_16_outer_iret_board
    board-base/composition/board_protected_ud_delivery
    board-base/composition/board_real_exception_final
    board-base/composition/board_real_ud_delivery
    board-base/composition/board_segment_selector
    board-base/composition/cpu_fault_diagnostic
    board-base/composition/cpu_fpu_profile
    board-base/composition/machine_fpu_escape
    board-base/composition/machine_protected_privilege_board
    board-base/composition/machine_task_switch32_paging)
list(APPEND NXVM_BOARD_TEST_TARGETS ${SHARED_NXVM_HARDWARE_TEST_TARGETS})
foreach(target IN LISTS NXVM_BOARD_TEST_TARGETS ITEMS nxvm-hardware-board-instruction-fixture)
    if(MSVC)
        target_compile_options(${target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -UNDEBUG)
    endif()
endforeach()
target_link_libraries(nxvm-hardware-board-port-rollback-smoke PRIVATE nxvm-hardware-xebec nxvm-hardware-wd1003)
add_custom_target(nxvm-hardware-board-tests DEPENDS ${NXVM_BOARD_TEST_TARGETS})

test_fixture_object(board-fixture-at-kbc
    board-at/controller_fixture.c
    nxvm-hardware-test-board-base-board_kbc_aux_port)
test_fixture_object(board-fixture-xt-kbc
    board-xt/controller_fixture.c
    nxvm-hardware-board-xt-ppi-keyboard-smoke)
test_fixture_object(board-fixture-composition
    board-base/composition/composition_fixture.c
    nxvm-hardware-board-time-smoke)
test_fixture_object(board-fixture-ports
    board-base/composition/port_assembly_fixture.c
    nxvm-hardware-board-port-rollback-smoke)
target_sources(board-fixture-ports PRIVATE board-base/port_assembly_board_fixture.c
    board-at/support/parity_registration_fixture.c)
test_fixture_object(board-fixture-binding
    board-base/board_binding_fixture.c
    nxvm-hardware-board-board-binding-identity-smoke)
test_fixture_object(board-fixture-dma
    board-base/dma_competition_fixture.c
    nxvm-hardware-board-competition-80386-smoke)
