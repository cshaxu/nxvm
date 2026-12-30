#include "lib/types/file_interface.h"
#include "cpu_board_limit_fixture.h"
static lib_i32 ibmpc_hardware_test_board_base_scan_test_read_failure(void)
{
    static const lib_u8 codes[][5] = {
        {0x0fu,0xbcu,0x0eu,0x10u,0u},
        {0x0fu,0xbdu,0x0eu,0x10u,0u}
    };
    const lib_u32 flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF;
    lib_u8 index;

    for (index = 0u; index < 2u; ++index) {
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        x86_core_base_cpu_debug_register_patch patch = {0};
        lib_i32 failed = !ibmpc_hardware_test_board_base_cpu_board_limit_prepare(&machine,
            codes[index], sizeof(codes[index]), LIB_TRUE, LIB_TRUE);

        if (!failed) {
            patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
            patch.values[X86_CORE_BASE_CPU_DEBUG_ECX] = 0xaabbccddu;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = flags;
            failed |= x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                    LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(machine,
                    (x86_core_base_machine_run_budget){ 1u, 0u }, &result),
                &result) ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                after.ecx != 0xaabbccddu || after.eflags != flags ||
                after.eip != 0u;
        }
        x86_core_base_machine_destroy(machine);
        if (failed) return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_scan_test_read_failure()) return 1;
    lib_c_printf("BIT-SCAN:OK\n");
    lib_c_printf("BIT-SCAN-PROFILES:OK\n");
    return 0;
}
