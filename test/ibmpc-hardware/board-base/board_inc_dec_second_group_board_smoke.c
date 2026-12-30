#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "cpu_board_fault_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_inc_dec_second_group_protected_faults(void)
{
    static const ibmpc_hardware_test_board_base_cpu_board_fault_case cases[] = {
        {{0x84u,0x16u,0x10u,0u},4u,LIB_TRUE,LIB_TRUE,0xffffu,
            0u,0x11228000u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF},
        {{0x85u,0x16u,0x10u,0u},4u,LIB_TRUE,LIB_TRUE,0xffffu,
            0u,0x11228000u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF},
        {{0x66u,0x85u,0x16u,0x10u,0u},5u,LIB_TRUE,LIB_TRUE,0xffffu,
            0u,0x11228000u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF},
        {{0x01u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0xffffu,
            0u,1u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF},
        {{0x01u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_FALSE,0xffffu,
            0u,1u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF},
        {{0x11u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0xffffu,
            0u,0u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF},
        {{0x19u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_TRUE,0u,
            0u,0u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF},
        {{0x19u,0x16u,0x10u,0u},4u,LIB_FALSE,LIB_FALSE,0u,
            0u,0u,X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF}
    };

    return ibmpc_hardware_test_board_base_cpu_board_faults(cases,
        sizeof(cases) / sizeof(cases[0]));
}

int main(void)
{
    if (!ibmpc_hardware_test_board_base_inc_dec_second_group_protected_faults()) {
        lib_c_fprintf(lib_c_stderr, "%s", "BOARD-TEST-ADD-ADC-SBB:FAIL\n");
        return 1;
    }
    lib_c_printf("%s\n", "BOARD-TEST-ADD-ADC-SBB:OK");
    return 0;
}
