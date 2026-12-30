if(NOT DEFINED PROJECT_CPU_FIXTURE_LIFECYCLE_SOURCE_DIR OR
    NOT DEFINED PROJECT_STRICT_CPU_SMOKE_INVENTORY_FILE)
    message(FATAL_ERROR "CPU fixture lifecycle verifier needs source and inventory paths.")
endif()

if(NOT EXISTS "${PROJECT_STRICT_CPU_SMOKE_INVENTORY_FILE}")
    message(FATAL_ERROR "CPU fixture lifecycle inventory is missing.")
endif()

file(STRINGS "${PROJECT_STRICT_CPU_SMOKE_INVENTORY_FILE}" project_cpu_fixture_lifecycle_inventory)
list(LENGTH project_cpu_fixture_lifecycle_inventory project_cpu_fixture_lifecycle_count)
if(NOT project_cpu_fixture_lifecycle_count EQUAL 44)
    message(FATAL_ERROR "CPU fixture lifecycle inventory must contain 44 owner smokes.")
endif()

set(project_cpu_fixture_lifecycle_wrapper_sources
    "test/ibmpc-hardware/board-base/board_cli_sti_profiles_smoke.c"
    "test/ibmpc-hardware/board-base/board_hlt_profiles_smoke.c"
    "test/ibmpc-hardware/board-base/board_iret_profiles_smoke.c"
    "test/ibmpc-hardware/board-base/board_software_int_profiles_smoke.c")
set(project_cpu_fixture_lifecycle_neutral_core_sources
    "test/x86-core-soft/machine/machine_fpu_interface_smoke.c")
set(project_cpu_fixture_lifecycle_inherited_sources
    "test/ibmpc-hardware/board-base/machine_interrupt_entry_smoke.c"
    "test/ibmpc-hardware/board-base/machine_cli_sti_interrupt_smoke.c"
    "test/x86-core-soft/machine/machine_protected_iret_smoke.c")
set(project_cpu_fixture_lifecycle_public_board_sources
    "test/x86-core-soft/machine/machine_protected_iret_smoke.c"
    "test/ibmpc-hardware/board-base/machine_interrupt_entry_smoke.c"
    "test/ibmpc-hardware/board-base/machine_cli_sti_interrupt_smoke.c"
    "test/ibmpc-hardware/board-base/machine_debug_state_board_smoke.c"
    "test/ibmpc-hardware/board-base/composition/board_legacy_alu_smoke.c"
    "test/ibmpc-hardware/board-base/composition/board_legacy_lock_smoke.c"
    "test/ibmpc-hardware/board-base/board_bit_scan_smoke.c"
    "test/ibmpc-hardware/board-base/board_bit_test_smoke.c"
    "test/ibmpc-hardware/board-base/board_double_shift_smoke.c"
    "test/ibmpc-hardware/board-base/board_imul2_smoke.c"
    "test/ibmpc-hardware/board-base/board_imul_immediate_profiles_smoke.c"
    "test/ibmpc-hardware/board-base/board_rotate_smoke.c"
    "test/ibmpc-hardware/board-base/board_setcc_smoke.c"
    "test/ibmpc-hardware/board-base/board_sign_extend_smoke.c"
    "test/ibmpc-hardware/board-base/board_les_lds_board_smoke.c"
    "test/ibmpc-hardware/board-base/board_les_lds_smoke.c"
    "test/ibmpc-hardware/board-base/board_lss_lfs_lgs_smoke.c"
    "test/ibmpc-hardware/board-base/board_legacy_sreg_stack_smoke.c"
    "test/ibmpc-hardware/board-base/composition/board_fs_gs_stack_smoke.c"
    "test/ibmpc-hardware/board-base/board_enter_leave_smoke.c"
    "test/ibmpc-hardware/board-base/board_xchg_smoke.c"
    "test/ibmpc-hardware/board-base/board_gpr_push_pop_smoke.c"
    "test/ibmpc-hardware/board-base/board_push_immediate_smoke.c"
    "test/ibmpc-hardware/board-base/board_pusha_popa_smoke.c"
    "test/ibmpc-hardware/board-base/board_gpr_mov_smoke.c"
    "test/ibmpc-hardware/board-base/board_moffs_smoke.c"
    "test/ibmpc-hardware/board-base/board_lea_smoke.c"
    "test/ibmpc-hardware/board-base/composition/board_movx_smoke.c"
    "test/ibmpc-hardware/board-base/composition/board_segment_selector_smoke.c"
    "test/ibmpc-hardware/board-base/board_sreg_mov_smoke.c"
    "test/ibmpc-hardware/board-base/composition/board_operand_address_smoke.c"
    "test/ibmpc-hardware/board-base/board_prefix_attributes_smoke.c")
set(project_cpu_fixture_lifecycle_public_limit_sources
    "test/ibmpc-hardware/board-base/board_bit_scan_smoke.c"
    "test/ibmpc-hardware/board-base/board_bit_test_smoke.c"
    "test/ibmpc-hardware/board-base/board_double_shift_smoke.c"
    "test/ibmpc-hardware/board-base/board_imul2_smoke.c"
    "test/ibmpc-hardware/board-base/board_imul_immediate_profiles_smoke.c"
    "test/ibmpc-hardware/board-base/board_rotate_smoke.c"
    "test/ibmpc-hardware/board-base/board_setcc_smoke.c")
set(project_cpu_fixture_lifecycle_cpu_instruction_fixture_sources
    "cpu/cpu_debug_state_smoke.c"
    "cpu/cpu_control_state_smoke.c"
    "cpu/cpu_control_transfer_branch_smoke.c"
    "cpu/cpu_control_transfer_near_smoke.c"
    "cpu/cpu_control_transfer_far_smoke.c"
    "cpu/cpu_outer_return_smoke.c"
    "cpu/cpu_idt_privilege_entry_smoke.c"
    "cpu/cpu_protected_far_smoke.c"
    "cpu/cpu_protected_data_access_smoke.c"
    "cpu/cpu_descriptor_system_smoke.c"
    "cpu/cpu_descriptor_table_register_smoke.c"
    "cpu/cpu_lar_lsl_smoke.c"
    "cpu/cpu_lgdt_lidt_smoke.c"
    "cpu/cpu_sgdt_sidt_smoke.c"
    "cpu/cpu_verr_verw_smoke.c")
set(project_cpu_fixture_lifecycle_task_switch16_cpu_fixture_sources
    "cpu/cpu_task_switch16_smoke.c"
    "cpu/cpu_task_switch32_decode_smoke.c"
    )
set(project_cpu_fixture_lifecycle_task_switch32_cpu_fixture_sources
    "cpu/cpu_task_switch32_state_smoke.c")
set(project_cpu_fixture_lifecycle_protected_cpu_fixture_sources
    "cpu/cpu_protected_far_smoke.c"
    "cpu/cpu_protected_data_access_smoke.c")
set(project_cpu_fixture_lifecycle_outer_return_cpu_fixture_sources
    "cpu/cpu_outer_return_smoke.c")
set(project_cpu_fixture_lifecycle_descriptor_query_fixture_sources
    "cpu/cpu_lar_lsl_smoke.c"
    "cpu/cpu_verr_verw_smoke.c")

file(READ "${PROJECT_CPU_FIXTURE_LIFECYCLE_SOURCE_DIR}/test/ibmpc-hardware/board-base/cpu_board_limit_fixture.h"
    project_cpu_fixture_lifecycle_limit_helper)
foreach(operation ibmpc_hardware_board_base_create x86_core_base_machine_freeze_execution_providers
        x86_core_base_machine_reset x86_core_base_machine_debug_patch_registers)
    if(NOT project_cpu_fixture_lifecycle_limit_helper MATCHES "${operation}[ \t\r\n]*\\(")
        message(FATAL_ERROR "Public board limit helper misses ${operation}.")
    endif()
endforeach()

function(project_cpu_fixture_lifecycle_source_path source out)
    if(source MATCHES "^cpu/")
        set(path "${PROJECT_CPU_FIXTURE_LIFECYCLE_SOURCE_DIR}/test/x86-core-soft/${source}")
    else()
        set(path "${PROJECT_CPU_FIXTURE_LIFECYCLE_SOURCE_DIR}/${source}")
    endif()
    set(${out} "${path}" PARENT_SCOPE)
endfunction()

function(project_cpu_fixture_lifecycle_require_shared_lifecycle source)
    project_cpu_fixture_lifecycle_source_path("${source}" path)
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "CPU fixture source is missing: ${source}")
    endif()
    file(READ "${path}" content)
    set(project_cpu_fixture_lifecycle_cpu_source "${source}")
    string(REGEX REPLACE "^test/x86-core-soft/" ""
        project_cpu_fixture_lifecycle_cpu_source
        "${project_cpu_fixture_lifecycle_cpu_source}")
    if(source IN_LIST project_cpu_fixture_lifecycle_neutral_core_sources)
        foreach(operation x86_core_base_machine_neutral_create x86_core_base_machine_bind_execution_provider
                x86_core_base_machine_freeze_execution_providers x86_core_base_machine_reset
                x86_core_base_machine_debug_patch_registers)
            if(NOT content MATCHES "${operation}[ \t\r\n]*\\(")
                message(FATAL_ERROR "Neutral Core fixture misses ${operation}: ${source}")
            endif()
        endforeach()
        if(NOT content MATCHES "debug_fixture[.]h" OR
           NOT content MATCHES "exception_fixture[.]h" OR
           content MATCHES "ibmpc/|machine_cpu_fixture|executor_cpu")
            message(FATAL_ERROR "Neutral Core fixture restores board/private setup: ${source}")
        endif()
        return()
    endif()
    if(source IN_LIST project_cpu_fixture_lifecycle_public_board_sources)
        if(source IN_LIST project_cpu_fixture_lifecycle_public_limit_sources)
            if(NOT content MATCHES "cpu_board_limit_fixture[.]h" OR
                NOT content MATCHES "ibmpc_hardware_test_board_base_cpu_board_limit_prepare[ \t\r\n]*\\(")
                message(FATAL_ERROR "Public board fixture misses shared limit setup: ${source}")
            endif()
        else()
            if(content MATCHES "ibmpc_hardware_test_board_base_support_instruction_prepare[ \t\r\n]*\\(")
                if(NOT content MATCHES "support/instruction_fixture[.]h")
                    message(FATAL_ERROR "Board instruction fixture missing: ${source}")
                endif()
                file(READ "${PROJECT_CPU_FIXTURE_LIFECYCLE_SOURCE_DIR}/test/ibmpc-hardware/board-base/support/instruction_fixture.c" setup)
                string(APPEND content "\n${setup}")
            endif()
            set(project_cpu_fixture_lifecycle_constructor ibmpc_hardware_board_base_create)
            if(source STREQUAL "test/x86-core-soft/machine/machine_protected_iret_smoke.c")
                set(project_cpu_fixture_lifecycle_constructor x86_core_base_machine_neutral_create)
            endif()
            foreach(operation ${project_cpu_fixture_lifecycle_constructor} x86_core_base_machine_freeze_execution_providers
                    x86_core_base_machine_reset x86_core_base_machine_debug_patch_registers)
                if(NOT content MATCHES "${operation}[ \t\r\n]*\\(")
                    message(FATAL_ERROR "Public board fixture misses ${operation}: ${source}")
                endif()
            endforeach()
        endif()
        if(content MATCHES "x86_core_base_machine_bind_execution_provider|executor_cpu|machine_cpu_fixture")
            message(FATAL_ERROR "Public board fixture restores private CPU setup: ${source}")
        endif()
        return()
    endif()
    if(project_cpu_fixture_lifecycle_cpu_source STREQUAL
            "cpu/cpu_eflags_local_smoke.c")
        if(NOT content MATCHES "support/cpu_bus_fixture[.]h" OR
            NOT content MATCHES "x86_core_soft_test_cpu_support_bus_prepare" OR
            content MATCHES "core_(base_)?machine_(create|bind_execution_provider|freeze_execution_providers)[ \\t]*\\(")
            message(FATAL_ERROR "CPU-local FLAGS test must use its chip fixture without board lifecycle")
        endif()
        return()
    endif()
    if(project_cpu_fixture_lifecycle_cpu_source IN_LIST
            project_cpu_fixture_lifecycle_descriptor_query_fixture_sources)
        if(NOT content MATCHES "support/cpu_descriptor_query_fixture[.]h" OR
            content MATCHES "core_(base_)?machine_(create|bind_execution_provider|freeze_execution_providers)[ \\t]*\\(")
            message(FATAL_ERROR "CPU-local descriptor-query test must use only its instruction fixture: ${source}")
        endif()
        return()
    endif()
    if(project_cpu_fixture_lifecycle_cpu_source IN_LIST
            project_cpu_fixture_lifecycle_protected_cpu_fixture_sources)
        if(NOT content MATCHES "support/cpu_protected_fixture[.]h" OR
            NOT content MATCHES "x86_core_soft_test_cpu_support_protected_prepare_(far|data)" OR
            content MATCHES "core_(base_)?machine_(create|bind_execution_provider|freeze_execution_providers)[ \t]*\\(")
            message(FATAL_ERROR "CPU-local protected test must use only its protected instruction fixture: ${source}")
        endif()
        return()
    endif()
    if(project_cpu_fixture_lifecycle_cpu_source IN_LIST
            project_cpu_fixture_lifecycle_outer_return_cpu_fixture_sources)
        if(NOT content MATCHES "support/cpu_outer_return_fixture[.]h" OR
            NOT content MATCHES "x86_core_soft_test_cpu_support_outer_return_prepare[ \t\r\n]*\\(" OR
            content MATCHES "core_(base_)?machine_(create|bind_execution_provider|freeze_execution_providers)[ \t]*\\(")
            message(FATAL_ERROR "CPU-local outer-return test must use its outer-return fixture: ${source}")
        endif()
        return()
    endif()
    if(project_cpu_fixture_lifecycle_cpu_source IN_LIST
            project_cpu_fixture_lifecycle_cpu_instruction_fixture_sources)
        if(NOT content MATCHES "support/cpu_instruction_fixture[.]h" OR
            NOT content MATCHES "x86_core_soft_test_cpu_support_instruction_prepare[ \\t\\r\\n]*\\(" OR
            content MATCHES "core_(base_)?machine_(create|bind_execution_provider|freeze_execution_providers)[ \\t]*\\(")
            message(FATAL_ERROR "CPU-local table-register test must use only its instruction fixture: ${source}")
        endif()
        return()
    endif()
    if(project_cpu_fixture_lifecycle_cpu_source IN_LIST
            project_cpu_fixture_lifecycle_task_switch16_cpu_fixture_sources)
        if(NOT content MATCHES "support/cpu_task_switch16_fixture[.]h" OR
            NOT content MATCHES "x86_core_soft_test_cpu_support_task16_prepare[ \\t\\r\\n]*\\(" OR
            content MATCHES "core_(base_)?machine_(create|bind_execution_provider|freeze_execution_providers)[ \\t]*\\(")
            message(FATAL_ERROR "CPU-local task-switch test must use only its task-switch fixture: ${source}")
        endif()
        return()
    endif()
    if(project_cpu_fixture_lifecycle_cpu_source IN_LIST
            project_cpu_fixture_lifecycle_task_switch32_cpu_fixture_sources)
        if(NOT content MATCHES "support/cpu_instruction_fixture[.]h" OR
            NOT content MATCHES "x86_core_soft_test_cpu_support_instruction_prepare[ \\t\\r\\n]*\\(" OR
            content MATCHES "core_(base_)?machine_(create|bind_execution_provider|freeze_execution_providers)[ \\t]*\\(")
            message(FATAL_ERROR "CPU-local TSS32 state test must use its instruction fixture without board lifecycle: ${source}")
        endif()
        return()
    endif()
    if(NOT "${content}" MATCHES "(machine_cpu|core_machine_board)_fixture[.]h" OR
        NOT "${content}" MATCHES
        "ibmpc_hardware_test_board_base_machine_fixture_(create_bind_freeze_reset|bind_freeze_reset)")
        message(FATAL_ERROR "CPU fixture source omits shared setup: ${source}")
    endif()
    if("${content}" MATCHES "x86_core_base_machine_bind_execution_provider" OR
        "${content}" MATCHES "x86_core_base_machine_freeze_execution_providers")
        message(FATAL_ERROR "CPU fixture source restores direct bind/freeze: ${source}")
    endif()
endfunction()

foreach(project_cpu_fixture_lifecycle_entry IN LISTS project_cpu_fixture_lifecycle_inventory)
    string(REPLACE "|" ";" project_cpu_fixture_lifecycle_fields "${project_cpu_fixture_lifecycle_entry}")
    list(GET project_cpu_fixture_lifecycle_fields 1 project_cpu_fixture_lifecycle_source)
    project_cpu_fixture_lifecycle_source_path("${project_cpu_fixture_lifecycle_source}" project_cpu_fixture_lifecycle_path)
    if(NOT EXISTS "${project_cpu_fixture_lifecycle_path}")
        message(FATAL_ERROR "CPU fixture source is missing: ${project_cpu_fixture_lifecycle_source}")
    endif()
    file(READ "${project_cpu_fixture_lifecycle_path}" project_cpu_fixture_lifecycle_content)
    list(FIND project_cpu_fixture_lifecycle_wrapper_sources "${project_cpu_fixture_lifecycle_source}"
        project_cpu_fixture_lifecycle_wrapper_index)
    if(project_cpu_fixture_lifecycle_wrapper_index EQUAL -1)
        project_cpu_fixture_lifecycle_require_shared_lifecycle("${project_cpu_fixture_lifecycle_source}")
    elseif(NOT "${project_cpu_fixture_lifecycle_content}" MATCHES "#include \".*\\.c\"")
        message(FATAL_ERROR
            "CPU fixture wrapper omits its inherited lifecycle owner: ${project_cpu_fixture_lifecycle_source}")
    endif()
    if(NOT project_cpu_fixture_lifecycle_source IN_LIST project_cpu_fixture_lifecycle_public_board_sources AND
       NOT project_cpu_fixture_lifecycle_source IN_LIST project_cpu_fixture_lifecycle_neutral_core_sources AND
       ("${project_cpu_fixture_lifecycle_content}" MATCHES "x86_core_base_machine_bind_execution_provider" OR
        "${project_cpu_fixture_lifecycle_content}" MATCHES "x86_core_base_machine_freeze_execution_providers"))
        message(FATAL_ERROR
            "CPU fixture owner restores direct bind/freeze setup: ${project_cpu_fixture_lifecycle_source}")
    endif()
endforeach()

foreach(project_cpu_fixture_lifecycle_source IN LISTS project_cpu_fixture_lifecycle_inherited_sources)
    project_cpu_fixture_lifecycle_require_shared_lifecycle("${project_cpu_fixture_lifecycle_source}")
endforeach()

set(project_cpu_fixture_lifecycle_positive
    "ibmpc_hardware_test_board_base_machine_fixture_bind_freeze_reset(machine, provider, owner)")
set(project_cpu_fixture_lifecycle_negative "x86_core_base_machine_freeze_execution_providers(machine)")
if(NOT project_cpu_fixture_lifecycle_positive MATCHES "ibmpc_hardware_test_board_base_machine_fixture_(create_bind_freeze_reset|bind_freeze_reset)" OR
    NOT project_cpu_fixture_lifecycle_negative MATCHES "x86_core_base_machine_freeze_execution_providers")
    message(FATAL_ERROR "CPU fixture lifecycle verifier self-check failed.")
endif()

message(STATUS "CPU fixture lifecycle closure passed: 44 owners use shared setup, explicit public board setup or CPU-local fixtures.")
