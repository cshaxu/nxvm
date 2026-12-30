#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "cpu_board_fault_fixture.h"
#include "cpu_board_de_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_inc_dec_final_group_protected_faults(void)
{
    static const ibmpc_hardware_test_board_base_cpu_board_fault_case cases[] = {
        {{0x09u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0x8000u,
            0u,1u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF},
        {{0x09u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_FALSE,0x8000u,
            0u,1u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF},
        {{0x21u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0x8081u,
            0u,0xffffu,X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF},
        {{0x21u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_FALSE,0x8081u,
            0u,0xffffu,X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF},
        {{0x29u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0u,
            0u,1u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF},
        {{0x29u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_FALSE,0u,
            0u,1u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF},
        {{0x31u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0u,
            0u,0xffffu,X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF},
        {{0x31u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_FALSE,0u,
            0u,0xffffu,X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF},
        {{0x39u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0u,
            0u,1u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF},
        {{0x3bu,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0u,
            0u,1u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF}
    };

    return ibmpc_hardware_test_board_base_cpu_board_faults(cases,
        sizeof(cases) / sizeof(cases[0]));
}

static lib_i32 ibmpc_hardware_test_board_base_inc_dec_final_group_aam_zero(void)
{
    const ibmpc_hardware_test_board_base_cpu_board_de_case entry = {
        .code = {0xd4u,0u}, .bytes = 2u, .eax = 0x1122332fu,
        .flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF
    };
    return ibmpc_hardware_test_board_base_cpu_board_de_delivery(&entry);
}

static lib_i32 ibmpc_hardware_test_board_base_inc_dec_final_group_xlat_fault(void)
{
    static const lib_u8 code[] = {0xd7u};
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_debug_register_patch patch = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_machine_run_result result = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_cpu_board_limit_prepare(&machine, code,
        sizeof(code), LIB_FALSE, LIB_TRUE);

    if (!failed) {
        patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
        patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = 0x11223304u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EBX] = 0x10u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF;
        failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){1u,0u}, &result), &result) ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            after.eax != 0x11223304u || after.ebx != 0x10u ||
            after.eflags != X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF || after.eip != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

int main(void)
{
    if (!ibmpc_hardware_test_board_base_inc_dec_final_group_protected_faults() ||
        !ibmpc_hardware_test_board_base_inc_dec_final_group_aam_zero() ||
        !ibmpc_hardware_test_board_base_inc_dec_final_group_xlat_fault()) {
        lib_c_fprintf(lib_c_stderr, "%s", "BOARD-LOGICAL-DECIMAL-XLAT:FAIL\n");
        return 1;
    }
    lib_c_printf("%s\n", "BOARD-LOGICAL-DECIMAL-XLAT:OK");
    return 0;
}
