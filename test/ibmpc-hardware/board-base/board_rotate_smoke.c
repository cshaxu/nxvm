#include "lib/types/file_interface.h"
#include "cpu_board_limit_fixture.h"
#include "x86-core-base/machine/debug_interface.h"
static lib_i32 ibmpc_hardware_test_board_base_rotate_access_failure(lib_bool shift)
{
    const lib_u32 flags = shift ?
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF :
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF;
    lib_u8 group, pass;

    for (group = 0u; group < (shift ? 3u : 1u); ++group)
    for (pass = 0u; pass < 2u; ++pass) {
        const lib_u8 code[] = {
            0xc1u,
            shift ? (lib_u8)(((group == 2u ? 7u : group + 4u) << 3u) |
                0x06u) : 0x06u,
            0x10u, 0u, 1u
        };
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        x86_core_base_cpu_debug_register_patch patch = {0};
        lib_u16 before = 0x8123u, observed = 0u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_cpu_board_limit_prepare(&machine, code,
            sizeof(code), pass == 0u, pass == 0u);

        if (!failed) {
            patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(
                X86_CORE_BASE_CPU_DEBUG_EFLAGS);
            patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = flags;
            failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x3010u, &before,
                    sizeof(before)) != LIB_STATUS_OK ||
                !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(machine,
                    (x86_core_base_machine_run_budget){1u, 0u}, &result), &result) ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_debug_read_real(machine, 0x0301u, 0u, &observed,
                    sizeof(observed)) != LIB_STATUS_OK || observed != before ||
                after.eflags != flags || after.eip != 0u;
        }
        x86_core_base_machine_destroy(machine);
        if (failed) return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_rotate_access_failure(LIB_FALSE) ||
        !ibmpc_hardware_test_board_base_rotate_access_failure(LIB_TRUE)) return 1;
    lib_c_printf("ROTATE-BOARD:OK\n");
    lib_c_printf("SHIFT-BOARD:OK\n");
    return 0;
}
