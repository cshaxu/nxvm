# Machine-owned registration; included by the package root.
add_test(NAME x86-core-soft.machine/chip-boundary COMMAND "${CMAKE_COMMAND}"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_boundary.cmake")
set_tests_properties(x86-core-soft.machine/chip-boundary PROPERTIES
    LABELS "unit;x86-core-soft" TIMEOUT 30)
add_library(x86-core-soft-machine-prefetch-scheduler-test OBJECT
    "${X86_CORE_ROOT}/machine/machine_scheduler.c")
target_link_libraries(x86-core-soft-machine-prefetch-scheduler-test PRIVATE x86-core-soft)
target_compile_definitions(x86-core-soft-machine-prefetch-scheduler-test PRIVATE
    x86_core_soft_cpu_execution_advance_prefetch_reservation=x86_core_soft_test_machine_cpu_prefetch_grant
    x86_core_soft_cpu_execution_advance_bus=x86_core_soft_test_machine_cpu_bus_service)
add_executable(x86-core-soft-test-machine-machine-prefetch-locality ${CMAKE_CURRENT_LIST_DIR}/machine_prefetch_locality_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-prefetch-locality PRIVATE
    x86-core-soft-machine-prefetch-scheduler-test x86-core-soft)
add_test(NAME x86-core-soft.machine/machine_prefetch_locality COMMAND x86-core-soft-test-machine-machine-prefetch-locality)
set_tests_properties(x86-core-soft.machine/machine_prefetch_locality PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-prefetch-locality)

add_executable(x86-core-soft-test-machine-machine-vm86-iret ${CMAKE_CURRENT_LIST_DIR}/machine_vm86_iret_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-vm86-iret PRIVATE x86-core-soft)
add_test(NAME x86-core-soft.machine/machine_vm86_iret COMMAND x86-core-soft-test-machine-machine-vm86-iret)
set_tests_properties(x86-core-soft.machine/machine_vm86_iret PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-vm86-iret)
add_executable(x86-core-soft-test-machine-machine-protected-iret ${CMAKE_CURRENT_LIST_DIR}/machine_protected_iret_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-protected-iret PRIVATE x86-core-soft)
add_test(NAME x86-core-soft.machine/machine_protected_iret COMMAND x86-core-soft-test-machine-machine-protected-iret)
set_tests_properties(x86-core-soft.machine/machine_protected_iret PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-protected-iret)
foreach(core_case IN ITEMS call-gate tss-iomap-port-authorization task-switch-cross-width
        80286-instruction-timing-ledger)
    string(REPLACE "-" "_" core_file "${core_case}")
    set(core_target "x86-core-soft-test-machine-machine-${core_case}")
    add_executable(${core_target} "${CMAKE_CURRENT_LIST_DIR}/machine_${core_file}_smoke.c")
    target_link_libraries(${core_target} PRIVATE x86-core-soft)
    add_test(NAME "x86-core-soft.machine/machine_${core_file}" COMMAND ${core_target})
    set_tests_properties("x86-core-soft.machine/machine_${core_file}" PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
    list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS ${core_target})
endforeach()
add_executable(x86-core-soft-machine-neutral-link-smoke ${CMAKE_CURRENT_LIST_DIR}/neutral_link.c)
target_link_libraries(x86-core-soft-machine-neutral-link-smoke PRIVATE x86-core-soft)
add_test(NAME x86-core-soft.machine/neutral-link-smoke COMMAND x86-core-soft-machine-neutral-link-smoke)
set_tests_properties(x86-core-soft.machine/neutral-link-smoke PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-machine-neutral-link-smoke)

shared_test_suite(x86-core-soft machine-state DEFAULT_WORK LINK x86-core-soft CASES
    machine/machine_port_registration
    machine/machine_attachment_phases
    machine/machine_configuration
    machine/machine_memory_device_registration
    machine/machine_retirement_observation
    machine/machine_scheduler
    machine/machine_rom_route_transaction
    machine/machine_immutable_rom_mapping
    machine/machine_rational_clock
    machine/executor_run
    machine/memory_inspection
    machine/machine_cpu_profile_gate
    machine/machine_lifecycle
    machine/machine_stopped_lifecycle
    machine/machine_memory_reconfigure
    machine/machine_debug
    machine/non_pc_board)
shared_test_suite(x86-core-soft machine-execution DEFAULT_WORK LINK x86-core-soft CASES
    machine/real_mode_386_address
    machine/real_mode_386_rep_cmps
    machine/real_mode_corpus
    machine/real_mode_tick
    machine/cpu_int_ivt
    machine/machine_fpu_8087
    machine/descriptor_system
    machine/core_contract)
shared_test_suite(x86-core-soft machine-observable DEFAULT_WORK LINK x86-core-soft-observable CASES
    machine/machine_transaction_lifecycle
    machine/machine_transaction
    machine/machine_cpu_timing_preview
    machine/80386_paging
    machine/machine_trace
    machine/machine_external_time_trace)
shared_test_suite(x86-core-soft machine-timing DEFAULT_WORK LINK x86-core-soft CASES
    machine/machine_instruction_timing_ledger
    machine/machine_80386_protected_io_timing
    machine/machine_string_io_timing
    machine/machine_80386_privileged_timing
    machine/machine_8086_instruction_timing_ledger
    machine/machine_80186_instruction_timing_ledger
    machine/machine_80386_secondary_integer_timing
    machine/machine_instruction_timing)

lib_test_register(x86-core-soft machine/system_power x86-core-soft)
lib_test_register(x86-core-soft machine/machine_v30_time x86-core-soft)
lib_test_register(x86-core-soft machine/machine_v30_execution x86-core-soft)
add_executable(x86-core-soft-test-machine-machine-fpu-interface ${CMAKE_CURRENT_LIST_DIR}/machine_fpu_interface_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-fpu-interface PRIVATE x86-core-soft)
add_test(NAME x86-core-soft.machine/machine_fpu_interface COMMAND x86-core-soft-test-machine-machine-fpu-interface)
set_tests_properties(x86-core-soft.machine/machine_fpu_interface PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-fpu-interface)
add_executable(x86-core-soft-test-machine-machine-entry-plan ${CMAKE_CURRENT_LIST_DIR}/machine_entry_plan_smoke.c)
target_link_libraries(x86-core-soft-test-machine-machine-entry-plan PRIVATE x86-core-soft)
add_test(NAME x86-core-soft.machine/machine_entry_plan COMMAND x86-core-soft-test-machine-machine-entry-plan)
set_tests_properties(x86-core-soft.machine/machine_entry_plan PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-test-machine-machine-entry-plan)
