# Included by the package's single CMake entry; no second project or graph.
set(IBMPC_HARDWARE_TEST_BOARD_TARGETS)
set(NXVM_TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")

add_executable(ibmpc-hardware-test-board-base-profile-contract ${NXVM_TEST_ROOT}/board-base/profile_contract_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-profile-contract PRIVATE ibmpc-hardware-board-support)
add_test(NAME ibmpc-hardware.board-base/profile_contract COMMAND ibmpc-hardware-test-board-base-profile-contract)
set_tests_properties(ibmpc-hardware.board-base/profile_contract PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-profile-contract)
lib_test_register(ibmpc-hardware board-base/construction_helpers ibmpc-hardware-board-support)
lib_test_register(ibmpc-hardware board-base/board_neutral_controller ibmpc-hardware-board-base)
lib_test_register(ibmpc-hardware board-base/at_contract ibmpc-hardware-board-support)
lib_test_register(ibmpc-hardware board-base/at_assembly ibmpc-hardware-board-support)
add_executable(ibmpc-hardware-test-board-base-rom-mapping ${NXVM_TEST_ROOT}/board-base/rom_mapping_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-rom-mapping PRIVATE ibmpc-hardware-board-support)
if(MSVC)
    target_compile_options(ibmpc-hardware-test-board-base-rom-mapping PRIVATE /UNDEBUG)
else()
    target_compile_options(ibmpc-hardware-test-board-base-rom-mapping PRIVATE -UNDEBUG)
endif()
add_test(NAME ibmpc-hardware.board-base/rom_mapping COMMAND ibmpc-hardware-test-board-base-rom-mapping)
set_tests_properties(ibmpc-hardware.board-base/rom_mapping PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-rom-mapping)

add_executable(ibmpc-hardware-test-adapter-keyboard-mapper ${NXVM_TEST_ROOT}/adapter/keyboard_mapper_smoke.c)
target_link_libraries(ibmpc-hardware-test-adapter-keyboard-mapper PRIVATE
    ibmpc-hardware-adapter ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.adapter/keyboard_mapper COMMAND ibmpc-hardware-test-adapter-keyboard-mapper)
set_tests_properties(ibmpc-hardware.adapter/keyboard_mapper PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-adapter-keyboard-mapper)
lib_test_register(ibmpc-hardware adapter/mouse_mapper ibmpc-hardware-adapter)
add_executable(ibmpc-hardware-test-board-base-machine-provider-composition ${NXVM_TEST_ROOT}/board-base/machine_provider_composition_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-provider-composition PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_provider_composition COMMAND ibmpc-hardware-test-board-base-machine-provider-composition)
set_tests_properties(ibmpc-hardware.board-base/machine_provider_composition PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-provider-composition)


add_executable(ibmpc-hardware-test-board-base-machine-arbitration ${NXVM_TEST_ROOT}/board-base/machine_arbitration_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-arbitration PRIVATE
    ibmpc-hardware-board-base-observable x86-core-soft-observable)
add_test(NAME ibmpc-hardware.board-base/machine_arbitration COMMAND ibmpc-hardware-test-board-base-machine-arbitration)
set_tests_properties(ibmpc-hardware.board-base/machine_arbitration PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-arbitration)

add_executable(ibmpc-hardware-test-board-base-composition-machine-reset-rom-alias
    ${NXVM_TEST_ROOT}/board-base/composition/machine_reset_rom_alias_smoke.c ${NXVM_TEST_ROOT}/board-base/absent_memory_fixture.c)
target_link_libraries(ibmpc-hardware-test-board-base-composition-machine-reset-rom-alias PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/composition/machine_reset_rom_alias COMMAND ibmpc-hardware-test-board-base-composition-machine-reset-rom-alias)
set_tests_properties(ibmpc-hardware.board-base/composition/machine_reset_rom_alias PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-composition-machine-reset-rom-alias)

# Observe the real Core scheduler's outgoing CPU grant at its owning test.
add_executable(ibmpc-hardware-test-board-base-board-media-provider
    ${NXVM_TEST_ROOT}/board-base/board_media_provider_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-media-provider PRIVATE ibmpc-hardware-board-support)
add_test(NAME ibmpc-hardware.board-base/board_media_provider COMMAND ibmpc-hardware-test-board-base-board-media-provider)
set_tests_properties(ibmpc-hardware.board-base/board_media_provider PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-media-provider)
shared_test_suite(ibmpc-hardware board-control DEFAULT_WORK LINK ibmpc-hardware-board-base x86-core-soft CASES
    board-base/machine_port_ownership_board
    board-base/machine_debug_state_board
    board-base/machine_control_state_board)
add_executable(ibmpc-hardware-test-board-base-machine-cli-sti-interrupt ${NXVM_TEST_ROOT}/board-base/machine_cli_sti_interrupt_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-cli-sti-interrupt PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_cli_sti_interrupt COMMAND ibmpc-hardware-test-board-base-machine-cli-sti-interrupt)
set_tests_properties(ibmpc-hardware.board-base/machine_cli_sti_interrupt PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-cli-sti-interrupt)
add_executable(ibmpc-hardware-test-board-base-board-cli-sti-profiles ${NXVM_TEST_ROOT}/board-base/board_cli_sti_profiles_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-cli-sti-profiles PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_cli_sti_profiles COMMAND ibmpc-hardware-test-board-base-board-cli-sti-profiles)
set_tests_properties(ibmpc-hardware.board-base/board_cli_sti_profiles PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-cli-sti-profiles)
add_executable(ibmpc-hardware-test-board-base-board-hlt-profiles ${NXVM_TEST_ROOT}/board-base/board_hlt_profiles_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-hlt-profiles PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_hlt_profiles COMMAND ibmpc-hardware-test-board-base-board-hlt-profiles)
set_tests_properties(ibmpc-hardware.board-base/board_hlt_profiles PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-hlt-profiles)
add_executable(ibmpc-hardware-test-board-base-machine-interrupt-entry ${NXVM_TEST_ROOT}/board-base/machine_interrupt_entry_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-interrupt-entry PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_interrupt_entry COMMAND ibmpc-hardware-test-board-base-machine-interrupt-entry)
set_tests_properties(ibmpc-hardware.board-base/machine_interrupt_entry PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-interrupt-entry)
add_executable(ibmpc-hardware-test-board-base-board-software-int-profiles ${NXVM_TEST_ROOT}/board-base/board_software_int_profiles_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-software-int-profiles PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_software_int_profiles COMMAND ibmpc-hardware-test-board-base-board-software-int-profiles)
set_tests_properties(ibmpc-hardware.board-base/board_software_int_profiles PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-software-int-profiles)
add_executable(ibmpc-hardware-test-board-base-machine-vm86-delivery ${NXVM_TEST_ROOT}/board-base/machine_vm86_delivery_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-vm86-delivery PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_vm86_delivery COMMAND ibmpc-hardware-test-board-base-machine-vm86-delivery)
set_tests_properties(ibmpc-hardware.board-base/machine_vm86_delivery PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-vm86-delivery)
add_executable(ibmpc-hardware-test-board-base-machine-hardware-delivery ${NXVM_TEST_ROOT}/board-base/machine_hardware_delivery_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-hardware-delivery PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_hardware_delivery COMMAND ibmpc-hardware-test-board-base-machine-hardware-delivery)
set_tests_properties(ibmpc-hardware.board-base/machine_hardware_delivery PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-hardware-delivery)
add_executable(ibmpc-hardware-test-board-base-machine-vm86-lgdt-lidt ${NXVM_TEST_ROOT}/board-base/machine_vm86_lgdt_lidt_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-vm86-lgdt-lidt PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_vm86_lgdt_lidt COMMAND ibmpc-hardware-test-board-base-machine-vm86-lgdt-lidt)
set_tests_properties(ibmpc-hardware.board-base/machine_vm86_lgdt_lidt PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-vm86-lgdt-lidt)
add_executable(ibmpc-hardware-test-board-base-board-iret-profiles ${NXVM_TEST_ROOT}/board-base/board_iret_profiles_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-iret-profiles PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_iret_profiles COMMAND ibmpc-hardware-test-board-base-board-iret-profiles)
set_tests_properties(ibmpc-hardware.board-base/board_iret_profiles PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-iret-profiles)
add_executable(ibmpc-hardware-test-board-base-board-interrupt-return-composition
    ${NXVM_TEST_ROOT}/board-base/board_interrupt_return_composition_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-interrupt-return-composition PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_interrupt_return_composition COMMAND ibmpc-hardware-test-board-base-board-interrupt-return-composition)
set_tests_properties(ibmpc-hardware.board-base/board_interrupt_return_composition PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-interrupt-return-composition)
lib_test_register(ibmpc-hardware board-base/display_provider ibmpc-hardware-board-support)
lib_test_register(ibmpc-hardware board-base/board "ibmpc-hardware-xt-binding;ibmpc-hardware-board-base" x86-core-soft)
lib_test_register(ibmpc-hardware board-base/pit_ports ibmpc-hardware-board-support x86-core-soft)
lib_test_register(ibmpc-hardware board-base/dma_ports ibmpc-hardware-board-support x86-core-soft)
lib_test_register(ibmpc-hardware board-at/parity ibmpc-hardware-board-at x86-core-soft)
lib_test_register(ibmpc-hardware board-base/board_kbc_aux_port ibmpc-hardware-board-base x86-core-soft)
target_sources(ibmpc-hardware-test-board-base-board-kbc-aux-port PRIVATE
    "$<TARGET_OBJECTS:board-fixture-at-kbc>")
add_executable(ibmpc-hardware-test-board-at-board-kbc-serial-cadence
    "${NXVM_TEST_ROOT}/board-at/board_kbc_serial_cadence_smoke.c")
target_link_libraries(ibmpc-hardware-test-board-at-board-kbc-serial-cadence PRIVATE ibmpc-hardware-board-at x86-core-soft)
add_test(NAME ibmpc-hardware.board-at/board_kbc_serial_cadence COMMAND ibmpc-hardware-test-board-at-board-kbc-serial-cadence)
set_tests_properties(ibmpc-hardware.board-at/board_kbc_serial_cadence PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-at-board-kbc-serial-cadence)
add_executable(ibmpc-hardware-test-board-base-machine-rtc-storage ${NXVM_TEST_ROOT}/board-base/machine_rtc_storage_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-rtc-storage PRIVATE
    ibmpc-hardware-board-base-observable x86-core-soft-observable)
add_test(NAME ibmpc-hardware.board-base/machine_rtc_storage COMMAND ibmpc-hardware-test-board-base-machine-rtc-storage)
set_tests_properties(ibmpc-hardware.board-base/machine_rtc_storage PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-rtc-storage)

add_executable(ibmpc-hardware-test-board-base-machine-time
    ${NXVM_TEST_ROOT}/board-base/machine_time_smoke.c
    $<TARGET_OBJECTS:board-fixture-composition>)
target_link_libraries(ibmpc-hardware-test-board-base-machine-time PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_time COMMAND ibmpc-hardware-test-board-base-machine-time)
set_tests_properties(ibmpc-hardware.board-base/machine_time PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-time)

add_executable(ibmpc-hardware-test-board-base-machine-competition
    ${NXVM_TEST_ROOT}/board-base/machine_competition_smoke.c
    $<TARGET_OBJECTS:board-fixture-composition>
    ${NXVM_TEST_ROOT}/board-base/support/composition_fixture.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-competition PRIVATE
    ibmpc-hardware-board-base-observable x86-core-soft-observable)
add_test(NAME ibmpc-hardware.board-base/machine_competition COMMAND ibmpc-hardware-test-board-base-machine-competition)
set_tests_properties(ibmpc-hardware.board-base/machine_competition PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-competition)

shared_test_suite(ibmpc-hardware board-disk LINK ibmpc-hardware-ata-dma ibmpc-hardware-xebec ibmpc-hardware-wd1003 ibmpc-hardware-board-base x86-core-soft CASES
    board-base/board_hdc
    board-base/board_xebec_wiring)
shared_test_suite(ibmpc-hardware board-floppy LINK ibmpc-hardware-board-base x86-core-soft CASES
    board-base/board_fdc_topology_port
    board-base/board_fdc_media_change_port
    board-base/board_fdc)
shared_test_suite(ibmpc-hardware board-clock LINK ibmpc-hardware-board-base x86-core-soft CASES
    board-base/board_dma_binding_token
    board-base/board_auxiliary_pit
    board-base/board_pit_divider
    board-base/board_rtc
    board-base/board_rtc_cmos
    board-base/board_dma_rtc_authority)
shared_test_suite(ibmpc-hardware board-data LINK ibmpc-hardware-board-base x86-core-soft CASES
    board-base/board_gpr_mov
    board-base/board_gpr_push_pop
    board-base/board_lea
    board-base/board_moffs
    board-base/board_sign_extend
    board-base/board_xchg
    board-base/board_push_immediate
    board-base/board_pusha_popa
    board-base/board_enter_leave
    board-base/board_legacy_sreg_stack
    board-base/board_les_lds_board
    board-base/board_les_lds
    board-base/board_lss_lfs_lgs
    board-base/board_sreg_mov
    board-base/board_prefix_attributes)
shared_test_suite(ibmpc-hardware board-alu LINK ibmpc-hardware-board-base x86-core-soft CASES
    board-base/board_bit_scan
    board-base/board_bit_test
    board-base/board_double_shift
    board-base/board_imul2
    board-base/board_imul_immediate_profiles
    board-base/board_rotate
    board-base/board_setcc
    board-base/board_direct_flags_board
    board-base/board_lahf_sahf_board
    board-base/board_pushf_popf_board
    board-base/board_inc_dec_first_group_board
    board-base/board_inc_dec_second_group_board
    board-base/board_inc_dec_final_group_board)
shared_test_suite(ibmpc-hardware board-strings LINK ibmpc-hardware-board-base x86-core-soft CASES
    board-base/machine_lods_board
    board-base/machine_movs_board
    board-base/machine_scas_board
    board-base/machine_stos_board
    board-base/machine_cmps_board
    board-base/machine_arpl_board
    board-base/machine_bound_board
    board-base/machine_port_io_board
    board-base/machine_port_strings_board
    board-base/machine_table_register_board)
shared_test_suite(ibmpc-hardware board-video LINK ibmpc-hardware-cga ibmpc-hardware-board-base x86-core-soft CASES
    board-base/board_cga_graphics_port
    board-base/board_cga_640_port
    board-base/board_ega_controller_port
    board-base/board_ega_sequencer_port
    board-base/board_ega_planar_port
    board-base/board_display_authority
    board-base/board_ega_external_port)

add_library(ibmpc-hardware-board-instruction-fixture OBJECT board-base/support/instruction_fixture.c)
target_link_libraries(ibmpc-hardware-board-instruction-fixture PRIVATE ibmpc-hardware-board-base x86-core-soft)
foreach(target IN ITEMS ibmpc-hardware-test-board-base-board-cli-sti-profiles ibmpc-hardware-test-board-base-board-hlt-profiles
        ibmpc-hardware-test-board-base-board-iret-profiles ibmpc-hardware-test-board-base-board-software-int-profiles
        ibmpc-hardware-suite-board-data ibmpc-hardware-suite-board-alu)
    target_link_libraries(${target} PRIVATE ibmpc-hardware-board-instruction-fixture)
endforeach()

shared_test_suite(ibmpc-hardware pic DEFAULT_WORK LINK ibmpc-hardware-board-base x86-core-soft CASES
    board-base/board_pic_irq_lifecycle
    board-base/board_pic_command_priority
    board-base/board_pic_ocw3
    board-base/board_pic_lifecycle)


add_executable(ibmpc-hardware-test-board-base-board-pit-irq0 ${NXVM_TEST_ROOT}/board-base/board_pit_irq0_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-pit-irq0 PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_pit_irq0 COMMAND ibmpc-hardware-test-board-base-board-pit-irq0)
set_tests_properties(ibmpc-hardware.board-base/board_pit_irq0 PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-pit-irq0)

add_executable(ibmpc-hardware-test-board-base-board-dma-channel ${NXVM_TEST_ROOT}/board-base/board_dma_channel_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-dma-channel PRIVATE ibmpc-hardware-board-support x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_dma_channel COMMAND ibmpc-hardware-test-board-base-board-dma-channel)
set_tests_properties(ibmpc-hardware.board-base/board_dma_channel PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-dma-channel)

add_executable(ibmpc-hardware-test-board-base-machine-fpu-irq ${NXVM_TEST_ROOT}/board-base/machine_fpu_irq_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-fpu-irq PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_fpu_irq COMMAND ibmpc-hardware-test-board-base-machine-fpu-irq)
set_tests_properties(ibmpc-hardware.board-base/machine_fpu_irq PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-fpu-irq)
add_executable(ibmpc-hardware-test-board-base-board-kbc-controller
    ${NXVM_TEST_ROOT}/board-base/board_kbc_controller_smoke.c
    ${NXVM_TEST_ROOT}/board-at/support/state_fixture.c
    $<TARGET_OBJECTS:board-fixture-at-kbc>
    ${NXVM_TEST_ROOT}/board-base/kbc_cpu_irq_fixture.c)
target_link_libraries(ibmpc-hardware-test-board-base-board-kbc-controller PRIVATE ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_kbc_controller COMMAND ibmpc-hardware-test-board-base-board-kbc-controller)
set_tests_properties(ibmpc-hardware.board-base/board_kbc_controller PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-kbc-controller)

add_executable(ibmpc-hardware-test-board-base-board-xt-ppi-keyboard
    ${NXVM_TEST_ROOT}/board-base/board_xt_ppi_keyboard_smoke.c
    $<TARGET_OBJECTS:board-fixture-xt-kbc>)
target_link_libraries(ibmpc-hardware-test-board-base-board-xt-ppi-keyboard PRIVATE ibmpc-hardware-xt-binding ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/board_xt_ppi_keyboard COMMAND ibmpc-hardware-test-board-base-board-xt-ppi-keyboard)
set_tests_properties(ibmpc-hardware.board-base/board_xt_ppi_keyboard PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-board-xt-ppi-keyboard)
lib_test_register(ibmpc-hardware board-xt/controller_registration ibmpc-hardware-board-xt x86-core-soft)
target_sources(ibmpc-hardware-test-board-xt-controller-registration PRIVATE
    $<TARGET_OBJECTS:board-fixture-xt-kbc>)

add_executable(ibmpc-hardware-test-board-base-machine-cpu-pic-lifecycle
    ${NXVM_TEST_ROOT}/board-base/machine_cpu_pic_lifecycle_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-cpu-pic-lifecycle PRIVATE
    ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_cpu_pic_lifecycle
    COMMAND ibmpc-hardware-test-board-base-machine-cpu-pic-lifecycle)
set_tests_properties(ibmpc-hardware.board-base/machine_cpu_pic_lifecycle
    PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-cpu-pic-lifecycle)

add_executable(ibmpc-hardware-test-board-base-machine-board-timing-qualification
    ${NXVM_TEST_ROOT}/board-base/machine_board_timing_qualification_smoke.c)
target_link_libraries(ibmpc-hardware-test-board-base-machine-board-timing-qualification PRIVATE ibmpc-hardware-xt-binding
    ibmpc-hardware-board-base x86-core-soft)
add_test(NAME ibmpc-hardware.board-base/machine_board_timing_qualification
    COMMAND ibmpc-hardware-test-board-base-machine-board-timing-qualification)
set_tests_properties(ibmpc-hardware.board-base/machine_board_timing_qualification
    PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ibmpc-hardware-test-board-base-machine-board-timing-qualification)

# PC-composition cases formerly registered by the inner x86 suite.
lib_test_register(ibmpc-hardware board-base/composition/dma_route_rollback x86-core-soft ibmpc-hardware-board-support)
shared_test_suite(ibmpc-hardware board-runtime DEFAULT_WORK LINK ibmpc-hardware-board-base x86-core-soft CASES
    board-base/board_controller_authority
    board-base/composition/machine_instance
    board-base/composition/machine_checked_memory
    board-base/machine_timing_checkpoint
    board-base/composition/machine_cpu_reset_identity
    board-base/composition/machine_explicit_time
    board-base/composition/machine_timeline
    board-base/composition/machine_arithmetic_data_timing
    board-base/composition/machine_legacy_timing_normalization
    board-base/composition/machine_firmware_capability)
foreach(core_case IN ITEMS
    "ibmpc-hardware-test-board-base-machine-input-display|board-base/machine_input_display_smoke.c|ibmpc-hardware-board-base-observable"
    "ibmpc-hardware-test-board-base-composition-machine-board-binding-identity|board-base/composition/machine_board_binding_identity_smoke.c|ibmpc-hardware-board-base"
    "ibmpc-hardware-test-board-base-composition-board-ram-create|board-base/composition/board_ram_create_smoke.c|ibmpc-hardware-board-base"
    "ibmpc-hardware-test-board-base-composition-port-assembly-core|board-base/composition/port_assembly_core_smoke.c|ibmpc-hardware-board-base"
    "ibmpc-hardware-test-board-base-board-plan|board-base/board_plan_smoke.c|ibmpc-hardware-board-base"
    "ibmpc-hardware-test-board-base-composition-board-ega-registration-transaction|board-base/composition/board_ega_registration_transaction_smoke.c|ibmpc-hardware-board-base"
    "ibmpc-hardware-test-board-base-board-planar-parity-nmi|board-base/board_planar_parity_nmi_smoke.c|ibmpc-hardware-board-base"
    "ibmpc-hardware-test-board-base-composition-machine-80386-dma-hold|board-base/composition/machine_80386_dma_hold_smoke.c|ibmpc-hardware-board-base-observable"
    "ibmpc-hardware-test-board-base-composition-board-pic-phase|board-base/composition/board_pic_phase_smoke.c|ibmpc-hardware-board-base-observable"
    "ibmpc-hardware-test-board-base-composition-machine-transaction|board-base/composition/machine_transaction_smoke.c|ibmpc-hardware-board-base-observable"
    "ibmpc-hardware-test-board-base-composition-machine-control-stack-timing|board-base/composition/machine_control_stack_timing_smoke.c|ibmpc-hardware-board-base"
)
    string(REPLACE "|" ";" core_fields "${core_case}")
    list(GET core_fields 0 core_target)
    list(GET core_fields 1 core_source)
    list(GET core_fields 2 core_library)
    string(REGEX REPLACE "_smoke[.]c$" "" core_test "${core_source}")
    add_executable(${core_target} "${core_source}")
    target_link_libraries(${core_target} PRIVATE ${core_library})
    add_test(NAME "ibmpc-hardware.${core_test}" COMMAND ${core_target})
    set_tests_properties("ibmpc-hardware.${core_test}" PROPERTIES LABELS "unit;ibmpc-hardware" TIMEOUT 30)
    list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ${core_target})
endforeach()
target_link_libraries(ibmpc-hardware-test-board-base-composition-machine-transaction PRIVATE x86-core-soft-observable)
target_sources(ibmpc-hardware-test-board-base-composition-machine-transaction PRIVATE
    $<TARGET_OBJECTS:board-fixture-dma>)
target_link_libraries(ibmpc-hardware-test-board-base-machine-input-display PRIVATE ibmpc-hardware-xt-binding x86-core-soft-observable)
target_link_libraries(ibmpc-hardware-test-board-base-composition-machine-board-binding-identity PRIVATE x86-core-soft)
target_sources(ibmpc-hardware-test-board-base-composition-machine-board-binding-identity PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>)
target_link_libraries(ibmpc-hardware-test-board-base-composition-board-ram-create PRIVATE ibmpc-hardware-xt-binding x86-core-soft)
target_sources(ibmpc-hardware-test-board-base-composition-board-ram-create PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>)
target_link_libraries(ibmpc-hardware-test-board-base-composition-port-assembly-core PRIVATE ibmpc-hardware-xt-binding x86-core-soft)
target_link_libraries(ibmpc-hardware-test-board-base-board-plan PRIVATE x86-core-soft)
target_link_libraries(ibmpc-hardware-test-board-base-board-planar-parity-nmi PRIVATE x86-core-soft)
target_sources(ibmpc-hardware-test-board-base-board-planar-parity-nmi PRIVATE
    ${NXVM_TEST_ROOT}/board-base/composition/planar_parity_fixture.c)
target_link_libraries(ibmpc-hardware-test-board-base-composition-board-ega-registration-transaction PRIVATE x86-core-soft)
target_sources(ibmpc-hardware-test-board-base-composition-board-ega-registration-transaction PRIVATE
    ${NXVM_TEST_ROOT}/board-base/video_registration_fixture.c)
target_sources(ibmpc-hardware-test-board-base-board-plan PRIVATE
    ${NXVM_TEST_ROOT}/board-base/composition/plan_core_fixture.c
    $<TARGET_OBJECTS:board-fixture-binding>)
target_sources(ibmpc-hardware-test-board-base-composition-port-assembly-core PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>
    $<TARGET_OBJECTS:board-fixture-ports>)
target_link_libraries(ibmpc-hardware-test-board-base-composition-machine-80386-dma-hold PRIVATE x86-core-soft-observable)
target_sources(ibmpc-hardware-test-board-base-composition-machine-80386-dma-hold PRIVATE
    $<TARGET_OBJECTS:board-fixture-dma>)
target_link_libraries(ibmpc-hardware-test-board-base-composition-board-pic-phase PRIVATE x86-core-soft-observable)

target_link_libraries(ibmpc-hardware-test-board-base-composition-machine-control-stack-timing PRIVATE x86-core-soft)

shared_test_suite(ibmpc-hardware cpu-pic DEFAULT_WORK LINK x86-core-soft-cpu ibmpc-hardware-board-base x86-core-soft CASES
    board-base/chips/cpu/machine_idt_privilege_pic_board
    board-base/chips/cpu/machine_outer_iret_pic_board
    board-base/chips/cpu/machine_protected_far_pic_board
    board-base/chips/cpu/machine_protected_data_pic_board
    board-base/chips/cpu/machine_task_switch16_pic_board)

shared_test_suite(ibmpc-hardware composition LINK ibmpc-hardware-board-base x86-core-soft CASES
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
list(APPEND IBMPC_HARDWARE_TEST_BOARD_TARGETS ${SHARED_IBMPC_HARDWARE_TEST_TARGETS})
foreach(target IN LISTS IBMPC_HARDWARE_TEST_BOARD_TARGETS ITEMS ibmpc-hardware-board-instruction-fixture)
    if(MSVC)
        target_compile_options(${target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -UNDEBUG)
    endif()
endforeach()
target_link_libraries(ibmpc-hardware-test-board-base-composition-port-assembly-core PRIVATE ibmpc-hardware-xebec ibmpc-hardware-wd1003)
add_custom_target(ibmpc-hardware-board-tests DEPENDS ${IBMPC_HARDWARE_TEST_BOARD_TARGETS})

test_fixture_object(board-fixture-at-kbc
    board-at/controller_fixture.c
    ibmpc-hardware-test-board-base-board-kbc-aux-port)
test_fixture_object(board-fixture-xt-kbc
    board-xt/controller_fixture.c
    ibmpc-hardware-test-board-base-board-xt-ppi-keyboard)
test_fixture_object(board-fixture-composition
    board-base/composition/composition_fixture.c
    ibmpc-hardware-test-board-base-machine-time)
test_fixture_object(board-fixture-ports
    board-base/composition/port_assembly_fixture.c
    ibmpc-hardware-test-board-base-composition-port-assembly-core)
target_sources(board-fixture-ports PRIVATE board-base/port_assembly_board_fixture.c
    board-at/support/parity_registration_fixture.c)
test_fixture_object(board-fixture-binding
    board-base/board_binding_fixture.c
    ibmpc-hardware-test-board-base-composition-machine-board-binding-identity)
test_fixture_object(board-fixture-dma
    board-base/dma_competition_fixture.c
    ibmpc-hardware-test-board-base-composition-machine-80386-dma-hold)
