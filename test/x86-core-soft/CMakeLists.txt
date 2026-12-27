cmake_minimum_required(VERSION 3.23)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(shared-test-x86-core-soft LANGUAGES C)
    enable_testing()
endif()
if(DEFINED REPOSITORY_TEST_WORK)
    set(test_work "${REPOSITORY_TEST_WORK}/x86-core-soft")
else()
    set(test_work "${CMAKE_CURRENT_BINARY_DIR}")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
get_filename_component(X86_CORE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../src/x86-core-soft" ABSOLUTE)
if(NOT TARGET x86-core-soft-cpu)
    add_subdirectory("${X86_CORE_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/x86-core-soft")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../register.cmake")
set(SHARED_X86_CORE_SOFT_TEST_TARGETS)

# CPU/FPU registrations move here without changing their assertions.
lib_test_register(x86-core-soft fpu/fpu_contract x86-core-soft-fpu)
lib_test_register(x86-core-soft cpu/cpu_contract x86-core-soft-cpu x86-core-base)
lib_test_register(x86-core-soft cpu/cpu_completion x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_native x86-core-soft-cpu x86-core-base)
lib_test_register(x86-core-soft cpu/cpu_v30_nominal_transfer x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_elapsed x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_interrupt x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_software_arbitration x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_bit_nibble x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_packed_bcd x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_bit_field x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_conditional_repeat x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_memory_transfer x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_port_transfer x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_block_transfer x86-core-soft-cpu)
set_tests_properties(x86-core-soft.cpu/cpu_v30_block_transfer PROPERTIES TIMEOUT 90)
lib_test_register(x86-core-soft cpu/cpu_v30_shift_rotate x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_form_admission x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_stack x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_segment x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_transfer x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_alu x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_decimal x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_bus_lock x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_escape x86-core-soft-cpu)
lib_test_register(x86-core-soft cpu/cpu_v30_multiply_divide x86-core-soft-cpu)
set_tests_properties(x86-core-soft.cpu/cpu_v30_multiply_divide PROPERTIES TIMEOUT 90)
lib_test_register(x86-core-soft cpu/cpu_v30_control_flow x86-core-soft-cpu)
set_tests_properties(x86-core-soft.cpu/cpu_v30_control_flow PROPERTIES TIMEOUT 90)
lib_test_register(x86-core-soft cpu/cpu_v30_flags x86-core-soft-cpu)
set_tests_properties(x86-core-soft.cpu/cpu_v30_flags PROPERTIES TIMEOUT 90)
lib_test_register(x86-core-soft cpu/cpu_v30_software_entry x86-core-soft-cpu)
set_tests_properties(x86-core-soft.cpu/cpu_v30_software_entry PROPERTIES TIMEOUT 90)
lib_test_register(x86-core-soft cpu/cpu_v30_mode_transition x86-core-soft-cpu)
set_tests_properties(x86-core-soft.cpu/cpu_v30_mode_transition PROPERTIES TIMEOUT 90)
lib_test_register(x86-core-soft cpu/cpu_v30_emulation x86-core-soft-cpu)
set_tests_properties(x86-core-soft.cpu/cpu_v30_emulation PROPERTIES TIMEOUT 90)
shared_test_suite(x86-core-soft alu LINK x86-core-soft-cpu CASES
    cpu/cpu_inc_dec_first_group
    cpu/cpu_inc_dec_second_group
    cpu/cpu_inc_dec_final_group
    cpu/cpu_legacy_alu
    cpu/cpu_rotate
    cpu/cpu_direct_flags
    cpu/cpu_lahf_sahf
    cpu/cpu_pushf_popf
    cpu/cpu_xchg
    cpu/cpu_gpr_mov
    cpu/cpu_fpu_profile_closure
    cpu/cpu_bswap
    cpu/cpu_xadd
    cpu/cpu_cmpxchg
    cpu/cpu_test_register
    cpu/cpu_tlb
    cpu/cpu_cache
    cpu/cpu_cpuid_flags
    cpu/cpu_486_nominal_timing
    cpu/cpu_486_repeat_timing)
shared_test_suite(x86-core-soft stack LINK x86-core-soft-cpu CASES
    cpu/cpu_gpr_push_pop
    cpu/cpu_push_immediate
    cpu/cpu_pusha_popa
    cpu/cpu_enter_leave
    cpu/cpu_fs_gs_stack
    cpu/cpu_legacy_sreg_stack
    cpu/cpu_les_lds
    cpu/cpu_les_lds_profile_matrix
    cpu/cpu_lss_lfs_lgs
    cpu/cpu_sreg_mov
    cpu/cpu_segment_selector)
shared_test_suite(x86-core-soft strings LINK x86-core-soft-cpu CASES
    cpu/cpu_moffs
    cpu/cpu_movs
    cpu/cpu_lods
    cpu/cpu_stos
    cpu/cpu_scas
    cpu/cpu_cmps
    cpu/cpu_port_io
    cpu/cpu_port_strings)
shared_test_suite(x86-core-soft system LINK x86-core-soft-cpu CASES
    cpu/cpu_arpl
    cpu/cpu_bound
    cpu/cpu_lar_lsl
    cpu/cpu_verr_verw
    cpu/cpu_descriptor_system
    cpu/cpu_descriptor_table_register
    cpu/cpu_lgdt_lidt
    cpu/cpu_sgdt_sidt
    cpu/cpu_control_state
    cpu/cpu_rmw_access
    cpu/cpu_integer_multiply_divide
    cpu/cpu_alignment_access
    cpu/cpu_debug_state)
shared_test_suite(x86-core-soft execution LINK x86-core-soft-cpu CASES
    cpu/cpu_execution_bus
    cpu/cpu_bus_timing
    cpu/cpu_execution_lifecycle
    cpu/cpu_smm
    cpu/cpu_execution_signal_prefetch
    cpu/cpu_execution_paging
    cpu/cpu_execution_fault_event
    cpu/cpu_decode_admission
    cpu/cpu_address_span
    cpu/cpu_transfer_boundary
    cpu/cpu_outer_return
    cpu/cpu_protected_far
    cpu/cpu_protected_data_access
    cpu/cpu_task_switch16
    cpu/cpu_task_switch32_decode
    cpu/cpu_task_switch32_state)
shared_test_suite(x86-core-soft transfer LINK x86-core-soft-cpu CASES
    cpu/cpu_setcc
    cpu/cpu_movx
    cpu/cpu_lea
    cpu/cpu_bit_test
    cpu/cpu_sign_extend
    cpu/cpu_double_shift
    cpu/cpu_bit_scan
    cpu/cpu_imul2
    cpu/cpu_operand_address
    cpu/cpu_prefix_attributes
    cpu/cpu_legacy_lock
    cpu/cpu_imul_immediate)
shared_test_suite(x86-core-soft control LINK x86-core-soft-cpu CASES
    cpu/cpu_control_transfer_branch
    cpu/cpu_control_transfer_near
    cpu/cpu_control_transfer_far
    cpu/cpu_idt_privilege_entry
    cpu/cpu_software_int_state
    cpu/cpu_fpu_interface_state
    cpu/cpu_vme
    cpu/cpu_vm86_delivery_state
    cpu/cpu_vm86_iret_state
    cpu/cpu_protected_iret_state
    cpu/cpu_iret_state
    cpu/cpu_task_switch_cross_width_state
    cpu/cpu_eflags_local
    cpu/cpu_execution_context)

foreach(profile IN ITEMS 80186 80286 80386)
    set(target "x86-core-soft-inventory-${profile}")
    add_executable(${target} "cpu/cpu_${profile}_decoder_inventory_runner.c")
    target_link_libraries(${target} PRIVATE x86-core-soft-cpu)
    if(MSVC)
        target_compile_options(${target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -UNDEBUG)
    endif()
    set(output "${test_work}/results/${profile}-decoder-inventory.json")
    file(MAKE_DIRECTORY "${test_work}/results")
    target_compile_definitions(${target} PRIVATE PROJECT_TEST_${profile}_DECODER_PATH="${output}")
    add_test(NAME "x86-core-soft.cpu/inventory-${profile}" COMMAND "${CMAKE_COMMAND}"
        "-DRUNNER=$<TARGET_FILE:${target}>" "-DINVENTORY=${output}"
        "-DLOCAL_COPY=${test_work}/decoder-${profile}.json"
        -P "${CMAKE_CURRENT_LIST_DIR}/decoder_inventory.cmake")
    set_tests_properties("x86-core-soft.cpu/inventory-${profile}" PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
    list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS ${target})
endforeach()

foreach(check IN ITEMS address_span decode_admission host_arithmetic stack_frame)
    string(REPLACE "_" "-" name "${check}")
    add_test(NAME "x86-core-soft.cpu/${name}-boundary" COMMAND "${CMAKE_COMMAND}"
        "-DX86_ROOT=${X86_CORE_ROOT}" -P "${CMAKE_CURRENT_LIST_DIR}/cpu/verify_${check}.cmake")
    set_tests_properties("x86-core-soft.cpu/${name}-boundary" PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
endforeach()
foreach(check IN ITEMS host_arithmetic stack_frame)
    string(REPLACE "_" "-" name "${check}")
    add_test(NAME "x86-core-soft.cpu/${name}-verifier-negative" COMMAND "${CMAKE_COMMAND}"
        "-DPROBE_ROOT=${test_work}/${name}-negative"
        -P "${CMAKE_CURRENT_LIST_DIR}/cpu/verify_${check}_negative.cmake")
    set_tests_properties("x86-core-soft.cpu/${name}-verifier-negative" PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
endforeach()

foreach(root IN ITEMS source test)
    if(root STREQUAL "source")
        set(manifest_root "${X86_CORE_ROOT}")
    else()
        set(manifest_root "${CMAKE_CURRENT_LIST_DIR}")
    endif()
    add_test(NAME "x86-core-soft.${root}-manifest" COMMAND "${CMAKE_COMMAND}"
        "-DCORPUS_ROOT=${manifest_root}" -P "${X86_CORE_ROOT}/verify_manifest.cmake")
    set_tests_properties("x86-core-soft.${root}-manifest" PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
endforeach()
add_test(NAME x86-core-soft.corpus COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${X86_CORE_ROOT}" -P "${X86_CORE_ROOT}/verify_corpus.cmake")
add_test(NAME x86-core-soft.test-types-boundary COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOTS=${CMAKE_CURRENT_LIST_DIR}"
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_types_boundary.cmake")
add_test(NAME x86-core-soft.test-ownership COMMAND "${CMAKE_COMMAND}"
    "-DTEST_ROOT=${CMAKE_CURRENT_LIST_DIR}" -DTEST_LAYER=x86-core-soft
    -P "${CMAKE_CURRENT_LIST_DIR}/../verify_test_boundaries.cmake")
add_test(NAME x86-core-soft.verifier-negative COMMAND "${CMAKE_COMMAND}"
    "-DCORPUS_ROOT=${X86_CORE_ROOT}" "-DPROBE_ROOT=${test_work}/verifier-probe"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_negative.cmake")
set_tests_properties(x86-core-soft.corpus x86-core-soft.test-types-boundary x86-core-soft.test-ownership
    x86-core-soft.verifier-negative
    PROPERTIES LABELS "unit;x86-core-soft" TIMEOUT 30)
include("${CMAKE_CURRENT_LIST_DIR}/machine/tests.cmake")
shared_register_machine_contract(x86-core-soft x86-core-soft)
list(APPEND SHARED_X86_CORE_SOFT_TEST_TARGETS x86-core-soft-machine-contract)
shared_verify_test_registration(x86-core-soft)
add_custom_target(x86-core-soft-tests DEPENDS ${SHARED_X86_CORE_SOFT_TEST_TARGETS})
