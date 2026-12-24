# Machine-owned registration; included by the package root.
add_test(NAME x86-core-soft.machine/chip-boundary COMMAND "${CMAKE_COMMAND}"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_boundary.cmake")
set_tests_properties(x86-core-soft.machine/chip-boundary PROPERTIES
    LABELS "unit;x86-core-soft" TIMEOUT 30)
add_library(x86-core-soft-machine-prefetch-scheduler-test OBJECT
    "${X86_CORE_ROOT}/machine/machine_scheduler.c")
target_link_libraries(x86-core-soft-machine-prefetch-scheduler-test PRIVATE x86-core-machine)
target_compile_definitions(x86-core-soft-machine-prefetch-scheduler-test PRIVATE
    x86_core_cpu_execution_advance_prefetch_reservation=test_cpu_prefetch_grant
    x86_core_cpu_execution_advance_bus=test_cpu_bus_service)
add_executable(x86-core-soft-test-machine-machine-prefetch-locality ${CMAKE_CURRENT_LIST_DIR}/machine_prefetch_locality_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-prefetch-locality PRIVATE
    x86-core-soft-machine-prefetch-scheduler-test x86-core-machine)
add_test(NAME x86-core-soft.machine/machine_prefetch_locality COMMAND x86-core-soft-test-machine-machine-prefetch-locality)
set_tests_properties(x86-core-soft.machine/machine_prefetch_locality PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-prefetch-locality)

add_executable(x86-core-soft-test-machine-machine-vm86-iret ${CMAKE_CURRENT_LIST_DIR}/machine_vm86_iret_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-vm86-iret PRIVATE x86-core-machine)
add_test(NAME x86-core-soft.machine/machine_vm86_iret COMMAND x86-core-soft-test-machine-machine-vm86-iret)
set_tests_properties(x86-core-soft.machine/machine_vm86_iret PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-vm86-iret)
add_executable(x86-core-soft-test-machine-machine-protected-iret ${CMAKE_CURRENT_LIST_DIR}/machine_protected_iret_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-protected-iret PRIVATE x86-core-machine)
add_test(NAME x86-core-soft.machine/machine_protected_iret COMMAND x86-core-soft-test-machine-machine-protected-iret)
set_tests_properties(x86-core-soft.machine/machine_protected_iret PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-protected-iret)
foreach(core_case IN ITEMS call-gate tss-iomap-port-authorization task-switch-cross-width
        80286-instruction-timing-ledger)
    string(REPLACE "-" "_" core_file "${core_case}")
    set(core_target "x86-core-soft-test-machine-machine-${core_case}")
    add_executable(${core_target} "${CMAKE_CURRENT_LIST_DIR}/machine_${core_file}_smoke.c")
    target_link_libraries(${core_target} PRIVATE x86-core-machine)
    add_test(NAME "x86-core-soft.machine/machine_${core_file}" COMMAND ${core_target})
    set_tests_properties("x86-core-soft.machine/machine_${core_file}" PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
    list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS ${core_target})
endforeach()
add_executable(x86-core-soft-machine-neutral-link-smoke ${CMAKE_CURRENT_LIST_DIR}/neutral_link.c)
target_link_libraries(x86-core-soft-machine-neutral-link-smoke PRIVATE x86-core-machine)
add_test(NAME x86-core-soft.machine/neutral-link-smoke COMMAND x86-core-soft-machine-neutral-link-smoke)
set_tests_properties(x86-core-soft.machine/neutral-link-smoke PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-machine-neutral-link-smoke)

foreach(core_case IN ITEMS
    "x86-core-soft-test-machine-machine-port-registration|machine_port_registration_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-attachment-phases|machine_attachment_phases_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-real-mode-386-address|real_mode_386_address_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-real-mode-386-rep-cmps|real_mode_386_rep_cmps_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-real-mode-corpus|real_mode_corpus_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-real-mode-tick|real_mode_tick_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-cpu-int-ivt|cpu_int_ivt_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-configuration|machine_configuration_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-memory-device-registration|machine_memory_device_registration_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-retirement-observation|machine_retirement_observation_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-fpu-8087|machine_fpu_8087_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-transaction-lifecycle|machine_transaction_lifecycle_smoke.c|x86-core-machine-observable"
    "x86-core-soft-test-machine-machine-transaction|machine_transaction_smoke.c|x86-core-machine-observable"
    "x86-core-soft-test-machine-machine-instruction-timing-ledger|machine_instruction_timing_ledger_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-scheduler|machine_scheduler_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-cpu-timing-preview|machine_cpu_timing_preview_smoke.c|x86-core-machine-observable"
    "x86-core-soft-test-machine-machine-rom-route-transaction|machine_rom_route_transaction_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-immutable-rom-mapping|machine_immutable_rom_mapping_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-rational-clock|machine_rational_clock_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-executor-run|executor_run_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-memory-inspection|memory_inspection_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-80386-protected-io-timing|machine_80386_protected_io_timing_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-string-io-timing|machine_string_io_timing_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-80386-privileged-timing|machine_80386_privileged_timing_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-8086-instruction-timing-ledger|machine_8086_instruction_timing_ledger_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-80186-instruction-timing-ledger|machine_80186_instruction_timing_ledger_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-80386-secondary-integer-timing|machine_80386_secondary_integer_timing_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-cpu-profile-gate|machine_cpu_profile_gate_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-instruction-timing|machine_instruction_timing_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-descriptor-system|descriptor_system_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-80386-paging|80386_paging_smoke.c|x86-core-machine-observable"
    "x86-core-soft-test-machine-core-contract|core_contract_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-lifecycle|machine_lifecycle_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-stopped-lifecycle|machine_stopped_lifecycle_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-memory-reconfigure|machine_memory_reconfigure_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-machine-trace|machine_trace_smoke.c|x86-core-machine-observable"
    "x86-core-soft-test-machine-machine-external-time-trace|machine_external_time_trace_smoke.c|x86-core-machine-observable"
    "x86-core-soft-test-machine-machine-debug|machine_debug_smoke.c|x86-core-machine"
    "x86-core-soft-test-machine-non-pc-board|non_pc_board_smoke.c|x86-core-machine"
)
    string(REPLACE "|" ";" core_fields "${core_case}")
    list(GET core_fields 0 core_target)
    list(GET core_fields 1 core_source)
    list(GET core_fields 2 core_library)
    string(REGEX REPLACE "_smoke[.]c$" "" core_test "${core_source}")
    add_executable(${core_target} "${CMAKE_CURRENT_LIST_DIR}/${core_source}")
    target_link_libraries(${core_target} PRIVATE ${core_library})
    add_test(NAME "x86-core-soft.machine/${core_test}" COMMAND ${core_target})
    set_tests_properties("x86-core-soft.machine/${core_test}" PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
    list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS ${core_target})
endforeach()

lib_test_register(x86-core-soft machine/system_power x86-core-machine)
lib_test_register(x86-core-soft machine/machine_v30_time x86-core-machine)
lib_test_register(x86-core-soft machine/machine_v30_execution x86-core-machine)
add_executable(x86-core-soft-test-machine-machine-fpu-interface ${CMAKE_CURRENT_LIST_DIR}/machine_fpu_interface_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-fpu-interface PRIVATE x86-core-machine)
add_test(NAME x86-core-soft.machine/machine_fpu_interface COMMAND x86-core-soft-test-machine-machine-fpu-interface)
set_tests_properties(x86-core-soft.machine/machine_fpu_interface PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-fpu-interface)
add_executable(x86-core-soft-test-machine-machine-entry-plan ${CMAKE_CURRENT_LIST_DIR}/machine_entry_plan_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-entry-plan PRIVATE x86-core-machine)
add_test(NAME x86-core-soft.machine/machine_entry_plan COMMAND x86-core-soft-test-machine-machine-entry-plan)
set_tests_properties(x86-core-soft.machine/machine_entry_plan PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-entry-plan)
