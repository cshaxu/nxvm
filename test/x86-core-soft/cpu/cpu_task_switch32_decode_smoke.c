#include "lib/types/memory_interface.h"
#include "support/cpu_task_switch16_fixture.h"
#include "lib/types/file_interface.h"

static lib_bool x86_core_soft_test_cpu_task32_expect_decode(x86_core_base_cpu_profile profile,
    x86_core_soft_test_cpu_support_task16_case test_case, lib_u16 expected_saved_ip)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after = {0};
    lib_u16 saved_ip = 0u;

    x86_core_soft_test_cpu_support_task16_prepare(&fixture, profile, test_case);
    x86_core_soft_test_cpu_support_task16_refresh(&fixture, 8u);
    after = fixture.cpu;
    lib_memory_copy(&saved_ip, fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_A_BASE + 0x0eu,
        sizeof(saved_ip));
    if (!fixture.fault.valid && !fixture.delivered_exception.valid &&
        after.data.flagHalt && after.data.tr.selector == 0x30u &&
        after.data.eax == 0xffff2222u && saved_ip == expected_saved_ip)
        return LIB_TRUE;
    lib_c_fprintf(lib_c_stderr, "task32 decode case=%u halt=%u tr=%04x eax=%08x saved=%04x fault=%u delivered=%u\n",
        (unsigned)test_case, (unsigned)after.data.flagHalt,
        after.data.tr.selector, (unsigned)after.data.eax,
        saved_ip, (unsigned)fixture.fault.valid,
        (unsigned)fixture.delivered_exception.valid);
    return LIB_FALSE;
}

int main(void)
{
    const struct {
        x86_core_soft_test_cpu_support_task16_case test_case;
        lib_u16 expected_saved_ip;
    } cases[] = {
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_OPERAND32, 0x000bu},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_INDIRECT_OPERAND32, 0x0008u},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_INDIRECT_ADDRESS32, 0x000au},
        {X86_CORE_SOFT_TEST_CPU_SUPPORT_TASK16_INDIRECT_OPERAND_ADDRESS32, 0x000bu}
    };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_size index;

    for (lib_size profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
        for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
            if (!x86_core_soft_test_cpu_task32_expect_decode(profiles[profile], cases[index].test_case,
                    cases[index].expected_saved_ip)) {
                lib_c_fprintf(lib_c_stderr, "%s", "TASK32-DECODE:FAIL\n");
                return 1;
            }
    lib_c_printf("%s\n", "TASK32-DECODE:OK");
    return 0;
}
