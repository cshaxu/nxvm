# Included by the package's single CMake entry; no second project or graph.
set(NXVM_HARDWARE_TEST_BOARD_TARGETS)
set(NXVM_TEST_ROOT "${CMAKE_CURRENT_LIST_DIR}")

add_executable(nxvm-hardware-test-board-base-profile-contract ${NXVM_TEST_ROOT}/board-base/profile_contract_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-profile-contract PRIVATE nxvm-hardware-board-support)
add_test(NAME nxvm-hardware.board-base/profile_contract COMMAND nxvm-hardware-test-board-base-profile-contract)
set_tests_properties(nxvm-hardware.board-base/profile_contract PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-profile-contract)
lib_test_register(nxvm-hardware board-base/construction_helpers nxvm-hardware-board-support)
lib_test_register(nxvm-hardware board-base/board_neutral_controller nxvm-hardware-board-base)
lib_test_register(nxvm-hardware board-base/at_contract nxvm-hardware-board-support)
lib_test_register(nxvm-hardware board-base/at_assembly nxvm-hardware-board-support)
add_executable(nxvm-hardware-test-board-base-rom-mapping ${NXVM_TEST_ROOT}/board-base/rom_mapping_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-rom-mapping PRIVATE nxvm-hardware-board-support)
if(MSVC)
    target_compile_options(nxvm-hardware-test-board-base-rom-mapping PRIVATE /UNDEBUG)
else()
    target_compile_options(nxvm-hardware-test-board-base-rom-mapping PRIVATE -UNDEBUG)
endif()
add_test(NAME nxvm-hardware.board-base/rom_mapping COMMAND nxvm-hardware-test-board-base-rom-mapping)
set_tests_properties(nxvm-hardware.board-base/rom_mapping PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-rom-mapping)

add_executable(nxvm-hardware-test-adapter-keyboard-mapper ${NXVM_TEST_ROOT}/adapter/keyboard_mapper_smoke.c)
target_link_libraries(nxvm-hardware-test-adapter-keyboard-mapper PRIVATE
    nxvm-hardware-adapter nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.adapter/keyboard_mapper COMMAND nxvm-hardware-test-adapter-keyboard-mapper)
set_tests_properties(nxvm-hardware.adapter/keyboard_mapper PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-adapter-keyboard-mapper)
lib_test_register(nxvm-hardware adapter/mouse_mapper nxvm-hardware-adapter)
add_executable(nxvm-hardware-test-board-base-machine-provider-composition ${NXVM_TEST_ROOT}/board-base/machine_provider_composition_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-provider-composition PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_provider_composition COMMAND nxvm-hardware-test-board-base-machine-provider-composition)
set_tests_properties(nxvm-hardware.board-base/machine_provider_composition PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-provider-composition)


add_executable(nxvm-hardware-test-board-base-machine-arbitration ${NXVM_TEST_ROOT}/board-base/machine_arbitration_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-arbitration PRIVATE
    nxvm-hardware-board-base-observable x86-core-machine-observable)
add_test(NAME nxvm-hardware.board-base/machine_arbitration COMMAND nxvm-hardware-test-board-base-machine-arbitration)
set_tests_properties(nxvm-hardware.board-base/machine_arbitration PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-arbitration)

add_executable(nxvm-hardware-test-board-base-composition-machine-reset-rom-alias
    ${NXVM_TEST_ROOT}/board-base/composition/machine_reset_rom_alias_smoke.c ${NXVM_TEST_ROOT}/board-base/absent_memory_fixture.c)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-reset-rom-alias PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/composition/machine_reset_rom_alias COMMAND nxvm-hardware-test-board-base-composition-machine-reset-rom-alias)
set_tests_properties(nxvm-hardware.board-base/composition/machine_reset_rom_alias PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-composition-machine-reset-rom-alias)

# Observe the real Core scheduler's outgoing CPU grant at its owning test.
add_executable(nxvm-hardware-test-board-base-board-media-provider
    ${NXVM_TEST_ROOT}/board-base/board_media_provider_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-board-media-provider PRIVATE nxvm-hardware-board-support)
add_test(NAME nxvm-hardware.board-base/board_media_provider COMMAND nxvm-hardware-test-board-base-board-media-provider)
set_tests_properties(nxvm-hardware.board-base/board_media_provider PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-media-provider)
foreach(board_case IN ITEMS port-ownership debug-state control-state)
    string(REPLACE "-" "_" board_file "${board_case}")
    set(board_target "nxvm-hardware-test-board-base-machine-${board_case}-board")
    add_executable(${board_target} "${NXVM_TEST_ROOT}/board-base/machine_${board_file}_board_smoke.c")
    target_link_libraries(${board_target} PRIVATE nxvm-hardware-board-base x86-core-machine)
    add_test(NAME "nxvm-hardware.board-base/machine_${board_file}_board" COMMAND ${board_target})
    set_tests_properties("nxvm-hardware.board-base/machine_${board_file}_board" PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
    list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS ${board_target})
endforeach()
add_executable(nxvm-hardware-test-board-base-machine-cli-sti-interrupt ${NXVM_TEST_ROOT}/board-base/machine_cli_sti_interrupt_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-cli-sti-interrupt PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_cli_sti_interrupt COMMAND nxvm-hardware-test-board-base-machine-cli-sti-interrupt)
set_tests_properties(nxvm-hardware.board-base/machine_cli_sti_interrupt PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-cli-sti-interrupt)
add_executable(nxvm-hardware-test-board-base-board-cli-sti-profiles ${NXVM_TEST_ROOT}/board-base/board_cli_sti_profiles_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-board-cli-sti-profiles PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_cli_sti_profiles COMMAND nxvm-hardware-test-board-base-board-cli-sti-profiles)
set_tests_properties(nxvm-hardware.board-base/board_cli_sti_profiles PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-cli-sti-profiles)
add_executable(nxvm-hardware-test-board-base-board-hlt-profiles ${NXVM_TEST_ROOT}/board-base/board_hlt_profiles_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-board-hlt-profiles PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_hlt_profiles COMMAND nxvm-hardware-test-board-base-board-hlt-profiles)
set_tests_properties(nxvm-hardware.board-base/board_hlt_profiles PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-hlt-profiles)
add_executable(nxvm-hardware-test-board-base-machine-interrupt-entry ${NXVM_TEST_ROOT}/board-base/machine_interrupt_entry_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-interrupt-entry PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_interrupt_entry COMMAND nxvm-hardware-test-board-base-machine-interrupt-entry)
set_tests_properties(nxvm-hardware.board-base/machine_interrupt_entry PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-interrupt-entry)
add_executable(nxvm-hardware-test-board-base-board-software-int-profiles ${NXVM_TEST_ROOT}/board-base/board_software_int_profiles_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-board-software-int-profiles PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_software_int_profiles COMMAND nxvm-hardware-test-board-base-board-software-int-profiles)
set_tests_properties(nxvm-hardware.board-base/board_software_int_profiles PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-software-int-profiles)
add_executable(nxvm-hardware-test-board-base-machine-vm86-delivery ${NXVM_TEST_ROOT}/board-base/machine_vm86_delivery_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-vm86-delivery PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_vm86_delivery COMMAND nxvm-hardware-test-board-base-machine-vm86-delivery)
set_tests_properties(nxvm-hardware.board-base/machine_vm86_delivery PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-vm86-delivery)
add_executable(nxvm-hardware-test-board-base-machine-hardware-delivery ${NXVM_TEST_ROOT}/board-base/machine_hardware_delivery_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-hardware-delivery PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_hardware_delivery COMMAND nxvm-hardware-test-board-base-machine-hardware-delivery)
set_tests_properties(nxvm-hardware.board-base/machine_hardware_delivery PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-hardware-delivery)
add_executable(nxvm-hardware-test-board-base-machine-vm86-lgdt-lidt ${NXVM_TEST_ROOT}/board-base/machine_vm86_lgdt_lidt_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-vm86-lgdt-lidt PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_vm86_lgdt_lidt COMMAND nxvm-hardware-test-board-base-machine-vm86-lgdt-lidt)
set_tests_properties(nxvm-hardware.board-base/machine_vm86_lgdt_lidt PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-vm86-lgdt-lidt)
add_executable(nxvm-hardware-test-board-base-board-iret-profiles ${NXVM_TEST_ROOT}/board-base/board_iret_profiles_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-board-iret-profiles PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_iret_profiles COMMAND nxvm-hardware-test-board-base-board-iret-profiles)
set_tests_properties(nxvm-hardware.board-base/board_iret_profiles PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-iret-profiles)
add_executable(nxvm-hardware-test-board-base-board-interrupt-return-composition
    ${NXVM_TEST_ROOT}/board-base/board_interrupt_return_composition_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-board-interrupt-return-composition PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_interrupt_return_composition COMMAND nxvm-hardware-test-board-base-board-interrupt-return-composition)
set_tests_properties(nxvm-hardware.board-base/board_interrupt_return_composition PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-interrupt-return-composition)
lib_test_register(nxvm-hardware board-base/display_provider nxvm-hardware-board-support)
lib_test_register(nxvm-hardware board-base/board "nxvm-hardware-xt-binding;nxvm-hardware-board-base" x86-core-machine)
lib_test_register(nxvm-hardware board-base/pit_ports nxvm-hardware-board-support x86-core-machine)
lib_test_register(nxvm-hardware board-base/dma_ports nxvm-hardware-board-support x86-core-machine)
lib_test_register(nxvm-hardware board-at/parity nxvm-hardware-board-at x86-core-machine)
lib_test_register(nxvm-hardware board-base/board_kbc_aux_port nxvm-hardware-board-base x86-core-machine)
target_sources(nxvm-hardware-test-board-base-board-kbc-aux-port PRIVATE
    "$<TARGET_OBJECTS:board-fixture-at-kbc>")
add_executable(nxvm-hardware-test-board-at-board-kbc-serial-cadence
    "${NXVM_TEST_ROOT}/board-at/board_kbc_serial_cadence_smoke.c")
target_link_libraries(nxvm-hardware-test-board-at-board-kbc-serial-cadence PRIVATE nxvm-hardware-board-at x86-core-machine)
add_test(NAME nxvm-hardware.board-at/board_kbc_serial_cadence COMMAND nxvm-hardware-test-board-at-board-kbc-serial-cadence)
set_tests_properties(nxvm-hardware.board-at/board_kbc_serial_cadence PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-at-board-kbc-serial-cadence)
add_executable(nxvm-hardware-test-board-base-machine-rtc-storage ${NXVM_TEST_ROOT}/board-base/machine_rtc_storage_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-rtc-storage PRIVATE
    nxvm-hardware-board-base-observable x86-core-machine-observable)
add_test(NAME nxvm-hardware.board-base/machine_rtc_storage COMMAND nxvm-hardware-test-board-base-machine-rtc-storage)
set_tests_properties(nxvm-hardware.board-base/machine_rtc_storage PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-rtc-storage)

add_executable(nxvm-hardware-test-board-base-machine-time
    ${NXVM_TEST_ROOT}/board-base/machine_time_smoke.c
    $<TARGET_OBJECTS:board-fixture-composition>)
target_link_libraries(nxvm-hardware-test-board-base-machine-time PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_time COMMAND nxvm-hardware-test-board-base-machine-time)
set_tests_properties(nxvm-hardware.board-base/machine_time PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-time)

add_executable(nxvm-hardware-test-board-base-machine-competition
    ${NXVM_TEST_ROOT}/board-base/machine_competition_smoke.c
    $<TARGET_OBJECTS:board-fixture-composition>
    ${NXVM_TEST_ROOT}/board-base/support/composition_fixture.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-competition PRIVATE
    nxvm-hardware-board-base-observable x86-core-machine-observable)
add_test(NAME nxvm-hardware.board-base/machine_competition COMMAND nxvm-hardware-test-board-base-machine-competition)
set_tests_properties(nxvm-hardware.board-base/machine_competition PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-competition)

nxvm_hardware_test_suite(board-disk LINK nxvm-hardware-ata-dma nxvm-hardware-xebec nxvm-hardware-wd1003 nxvm-hardware-board-base x86-core-machine CASES
    board-base/board_hdc
    board-base/board_xebec_wiring)
nxvm_hardware_test_suite(board-floppy LINK nxvm-hardware-board-base x86-core-machine CASES
    board-base/board_fdc_topology_port
    board-base/board_fdc_media_change_port
    board-base/board_fdc)
nxvm_hardware_test_suite(board-clock LINK nxvm-hardware-board-base x86-core-machine CASES
    board-base/board_dma_binding_token
    board-base/board_auxiliary_pit
    board-base/board_pit_divider
    board-base/board_rtc
    board-base/board_rtc_cmos
    board-base/board_dma_rtc_authority)
nxvm_hardware_test_suite(board-data LINK nxvm-hardware-board-base x86-core-machine CASES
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
nxvm_hardware_test_suite(board-alu LINK nxvm-hardware-board-base x86-core-machine CASES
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
nxvm_hardware_test_suite(board-strings LINK nxvm-hardware-board-base x86-core-machine CASES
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
nxvm_hardware_test_suite(board-video LINK nxvm-hardware-cga nxvm-hardware-board-base x86-core-machine CASES
    board-base/board_cga_graphics_port
    board-base/board_cga_640_port
    board-base/board_ega_controller_port
    board-base/board_ega_sequencer_port
    board-base/board_ega_planar_port
    board-base/board_display_authority
    board-base/board_ega_external_port)

add_library(nxvm-hardware-board-instruction-fixture OBJECT board-base/support/instruction_fixture.c)
target_link_libraries(nxvm-hardware-board-instruction-fixture PRIVATE nxvm-hardware-board-base x86-core-machine)
foreach(target IN ITEMS nxvm-hardware-test-board-base-board-cli-sti-profiles nxvm-hardware-test-board-base-board-hlt-profiles
        nxvm-hardware-test-board-base-board-iret-profiles nxvm-hardware-test-board-base-board-software-int-profiles
        nxvm-hardware-suite-board-data nxvm-hardware-suite-board-alu)
    target_link_libraries(${target} PRIVATE nxvm-hardware-board-instruction-fixture)
endforeach()

foreach(pic_case IN ITEMS irq-lifecycle command-priority ocw3 lifecycle)
    string(REPLACE "-" "_" pic_file "${pic_case}")
    set(pic_target "nxvm-hardware-test-board-base-board-pic-${pic_case}")
    add_executable(${pic_target} "${NXVM_TEST_ROOT}/board-base/board_pic_${pic_file}_smoke.c")
    target_link_libraries(${pic_target} PRIVATE nxvm-hardware-board-base x86-core-machine)
    add_test(NAME "nxvm-hardware.board-base/board_pic_${pic_file}" COMMAND ${pic_target})
    set_tests_properties("nxvm-hardware.board-base/board_pic_${pic_file}" PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
    list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS ${pic_target})
endforeach()

add_executable(nxvm-hardware-test-board-base-board-pit-irq0 ${NXVM_TEST_ROOT}/board-base/board_pit_irq0_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-board-pit-irq0 PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_pit_irq0 COMMAND nxvm-hardware-test-board-base-board-pit-irq0)
set_tests_properties(nxvm-hardware.board-base/board_pit_irq0 PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-pit-irq0)

add_executable(nxvm-hardware-test-board-base-board-dma-channel ${NXVM_TEST_ROOT}/board-base/board_dma_channel_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-board-dma-channel PRIVATE nxvm-hardware-board-support x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_dma_channel COMMAND nxvm-hardware-test-board-base-board-dma-channel)
set_tests_properties(nxvm-hardware.board-base/board_dma_channel PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-dma-channel)

add_executable(nxvm-hardware-test-board-base-machine-fpu-irq ${NXVM_TEST_ROOT}/board-base/machine_fpu_irq_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-fpu-irq PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_fpu_irq COMMAND nxvm-hardware-test-board-base-machine-fpu-irq)
set_tests_properties(nxvm-hardware.board-base/machine_fpu_irq PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-fpu-irq)
add_executable(nxvm-hardware-test-board-base-board-kbc-controller
    ${NXVM_TEST_ROOT}/board-base/board_kbc_controller_smoke.c
    ${NXVM_TEST_ROOT}/board-at/support/state_fixture.c
    $<TARGET_OBJECTS:board-fixture-at-kbc>
    ${NXVM_TEST_ROOT}/board-base/kbc_cpu_irq_fixture.c)
target_link_libraries(nxvm-hardware-test-board-base-board-kbc-controller PRIVATE nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_kbc_controller COMMAND nxvm-hardware-test-board-base-board-kbc-controller)
set_tests_properties(nxvm-hardware.board-base/board_kbc_controller PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-kbc-controller)

add_executable(nxvm-hardware-test-board-base-board-xt-ppi-keyboard
    ${NXVM_TEST_ROOT}/board-base/board_xt_ppi_keyboard_smoke.c
    $<TARGET_OBJECTS:board-fixture-xt-kbc>)
target_link_libraries(nxvm-hardware-test-board-base-board-xt-ppi-keyboard PRIVATE nxvm-hardware-xt-binding nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/board_xt_ppi_keyboard COMMAND nxvm-hardware-test-board-base-board-xt-ppi-keyboard)
set_tests_properties(nxvm-hardware.board-base/board_xt_ppi_keyboard PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-board-xt-ppi-keyboard)
lib_test_register(nxvm-hardware board-xt/controller_registration nxvm-hardware-board-xt x86-core-machine)
target_sources(nxvm-hardware-test-board-xt-controller-registration PRIVATE
    $<TARGET_OBJECTS:board-fixture-xt-kbc>)

add_executable(nxvm-hardware-test-board-base-machine-cpu-pic-lifecycle
    ${NXVM_TEST_ROOT}/board-base/machine_cpu_pic_lifecycle_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-cpu-pic-lifecycle PRIVATE
    nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_cpu_pic_lifecycle
    COMMAND nxvm-hardware-test-board-base-machine-cpu-pic-lifecycle)
set_tests_properties(nxvm-hardware.board-base/machine_cpu_pic_lifecycle
    PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-cpu-pic-lifecycle)

add_executable(nxvm-hardware-test-board-base-machine-board-timing-qualification
    ${NXVM_TEST_ROOT}/board-base/machine_board_timing_qualification_smoke.c)
target_link_libraries(nxvm-hardware-test-board-base-machine-board-timing-qualification PRIVATE nxvm-hardware-xt-binding
    nxvm-hardware-board-base x86-core-machine)
add_test(NAME nxvm-hardware.board-base/machine_board_timing_qualification
    COMMAND nxvm-hardware-test-board-base-machine-board-timing-qualification)
set_tests_properties(nxvm-hardware.board-base/machine_board_timing_qualification
    PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS nxvm-hardware-test-board-base-machine-board-timing-qualification)

# PC-composition cases formerly registered by the inner x86 suite.
lib_test_register(nxvm-hardware board-base/composition/dma_route_rollback x86-core-machine nxvm-hardware-board-support)
foreach(core_case IN ITEMS
    "nxvm-hardware-test-board-base-machine-input-display|board-base/machine_input_display_smoke.c|nxvm-hardware-board-base-observable"
    "nxvm-hardware-test-board-base-board-controller-authority|board-base/board_controller_authority_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-board-binding-identity|board-base/composition/machine_board_binding_identity_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-board-ram-create|board-base/composition/board_ram_create_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-port-assembly-core|board-base/composition/port_assembly_core_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-board-plan|board-base/board_plan_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-instance|board-base/composition/machine_instance_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-checked-memory|board-base/composition/machine_checked_memory_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-machine-timing-checkpoint|board-base/machine_timing_checkpoint_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-board-ega-registration-transaction|board-base/composition/board_ega_registration_transaction_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-board-planar-parity-nmi|board-base/board_planar_parity_nmi_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-80386-dma-hold|board-base/composition/machine_80386_dma_hold_smoke.c|nxvm-hardware-board-base-observable"
    "nxvm-hardware-test-board-base-composition-board-pic-phase|board-base/composition/board_pic_phase_smoke.c|nxvm-hardware-board-base-observable"
    "nxvm-hardware-test-board-base-composition-machine-cpu-reset-identity|board-base/composition/machine_cpu_reset_identity_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-transaction|board-base/composition/machine_transaction_smoke.c|nxvm-hardware-board-base-observable"
    "nxvm-hardware-test-board-base-composition-machine-explicit-time|board-base/composition/machine_explicit_time_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-timeline|board-base/composition/machine_timeline_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-arithmetic-data-timing|board-base/composition/machine_arithmetic_data_timing_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-control-stack-timing|board-base/composition/machine_control_stack_timing_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-legacy-timing-normalization|board-base/composition/machine_legacy_timing_normalization_smoke.c|nxvm-hardware-board-base"
    "nxvm-hardware-test-board-base-composition-machine-firmware-capability|board-base/composition/machine_firmware_capability_smoke.c|nxvm-hardware-board-base"
)
    string(REPLACE "|" ";" core_fields "${core_case}")
    list(GET core_fields 0 core_target)
    list(GET core_fields 1 core_source)
    list(GET core_fields 2 core_library)
    string(REGEX REPLACE "_smoke[.]c$" "" core_test "${core_source}")
    add_executable(${core_target} "${core_source}")
    target_link_libraries(${core_target} PRIVATE ${core_library})
    add_test(NAME "nxvm-hardware.${core_test}" COMMAND ${core_target})
    set_tests_properties("nxvm-hardware.${core_test}" PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
    list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS ${core_target})
endforeach()
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-transaction PRIVATE x86-core-machine-observable)
target_sources(nxvm-hardware-test-board-base-composition-machine-transaction PRIVATE
    $<TARGET_OBJECTS:board-fixture-dma>)
target_link_libraries(nxvm-hardware-test-board-base-machine-input-display PRIVATE nxvm-hardware-xt-binding x86-core-machine-observable)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-firmware-capability PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-board-controller-authority PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-board-binding-identity PRIVATE x86-core-machine)
target_sources(nxvm-hardware-test-board-base-composition-machine-board-binding-identity PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>)
target_link_libraries(nxvm-hardware-test-board-base-composition-board-ram-create PRIVATE nxvm-hardware-xt-binding x86-core-machine)
target_sources(nxvm-hardware-test-board-base-composition-board-ram-create PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>)
target_link_libraries(nxvm-hardware-test-board-base-composition-port-assembly-core PRIVATE nxvm-hardware-xt-binding x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-board-plan PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-instance PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-checked-memory PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-machine-timing-checkpoint PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-board-planar-parity-nmi PRIVATE x86-core-machine)
target_sources(nxvm-hardware-test-board-base-board-planar-parity-nmi PRIVATE
    ${NXVM_TEST_ROOT}/board-base/composition/planar_parity_fixture.c)
target_link_libraries(nxvm-hardware-test-board-base-composition-board-ega-registration-transaction PRIVATE x86-core-machine)
target_sources(nxvm-hardware-test-board-base-composition-board-ega-registration-transaction PRIVATE
    ${NXVM_TEST_ROOT}/board-base/video_registration_fixture.c)
target_sources(nxvm-hardware-test-board-base-board-plan PRIVATE
    ${NXVM_TEST_ROOT}/board-base/composition/plan_core_fixture.c
    $<TARGET_OBJECTS:board-fixture-binding>)
target_sources(nxvm-hardware-test-board-base-composition-port-assembly-core PRIVATE
    $<TARGET_OBJECTS:board-fixture-binding>
    $<TARGET_OBJECTS:board-fixture-ports>)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-80386-dma-hold PRIVATE x86-core-machine-observable)
target_sources(nxvm-hardware-test-board-base-composition-machine-80386-dma-hold PRIVATE
    $<TARGET_OBJECTS:board-fixture-dma>)
target_link_libraries(nxvm-hardware-test-board-base-composition-board-pic-phase PRIVATE x86-core-machine-observable)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-cpu-reset-identity PRIVATE x86-core-machine)

target_link_libraries(nxvm-hardware-test-board-base-composition-machine-timeline PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-explicit-time PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-arithmetic-data-timing PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-control-stack-timing PRIVATE x86-core-machine)
target_link_libraries(nxvm-hardware-test-board-base-composition-machine-legacy-timing-normalization PRIVATE x86-core-machine)

foreach(cpu_pic_case IN ITEMS idt-privilege outer-iret protected-far protected-data task-switch16)
    string(REPLACE "-" "_" cpu_pic_file "${cpu_pic_case}")
    set(cpu_pic_target "nxvm-hardware-test-board-base-chips-cpu-machine-${cpu_pic_case}-pic-board")
    add_executable(${cpu_pic_target}
        "${NXVM_TEST_ROOT}/board-base/chips/cpu/machine_${cpu_pic_file}_pic_board_smoke.c")
    target_link_libraries(${cpu_pic_target} PRIVATE x86-core-soft-cpu nxvm-hardware-board-base x86-core-machine)
    add_test(NAME "nxvm-hardware.board-base/chips/cpu/machine_${cpu_pic_file}_pic_board" COMMAND ${cpu_pic_target})
    set_tests_properties("nxvm-hardware.board-base/chips/cpu/machine_${cpu_pic_file}_pic_board" PROPERTIES LABELS "unit;nxvm-hardware" TIMEOUT 30)
    list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS ${cpu_pic_target})
endforeach()
nxvm_hardware_test_suite(composition LINK nxvm-hardware-board-base x86-core-machine CASES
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
list(APPEND NXVM_HARDWARE_TEST_BOARD_TARGETS ${SHARED_NXVM_HARDWARE_TEST_TARGETS})
foreach(target IN LISTS NXVM_HARDWARE_TEST_BOARD_TARGETS ITEMS nxvm-hardware-board-instruction-fixture)
    if(MSVC)
        target_compile_options(${target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -UNDEBUG)
    endif()
endforeach()
target_link_libraries(nxvm-hardware-test-board-base-composition-port-assembly-core PRIVATE nxvm-hardware-xebec nxvm-hardware-wd1003)
add_custom_target(nxvm-hardware-board-tests DEPENDS ${NXVM_HARDWARE_TEST_BOARD_TARGETS})

test_fixture_object(board-fixture-at-kbc
    board-at/controller_fixture.c
    nxvm-hardware-test-board-base-board-kbc-aux-port)
test_fixture_object(board-fixture-xt-kbc
    board-xt/controller_fixture.c
    nxvm-hardware-test-board-base-board-xt-ppi-keyboard)
test_fixture_object(board-fixture-composition
    board-base/composition/composition_fixture.c
    nxvm-hardware-test-board-base-machine-time)
test_fixture_object(board-fixture-ports
    board-base/composition/port_assembly_fixture.c
    nxvm-hardware-test-board-base-composition-port-assembly-core)
target_sources(board-fixture-ports PRIVATE board-base/port_assembly_board_fixture.c
    board-at/support/parity_registration_fixture.c)
test_fixture_object(board-fixture-binding
    board-base/board_binding_fixture.c
    nxvm-hardware-test-board-base-composition-machine-board-binding-identity)
test_fixture_object(board-fixture-dma
    board-base/dma_competition_fixture.c
    nxvm-hardware-test-board-base-composition-machine-80386-dma-hold)
