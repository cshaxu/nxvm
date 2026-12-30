#include "lib/types/file_interface.h"
#include "cpu_board_limit_fixture.h"
#include "x86-core-base/machine/debug_interface.h"
static lib_i32 ibmpc_hardware_test_board_base_shift_test_access_failure(void)
{
    static const lib_u8 shld[] = {0x0fu, 0xa4u, 0x0eu, 0x10u, 0u, 1u};
    static const lib_u8 shrd[] = {0x0fu, 0xacu, 0x0eu, 0x10u, 0u, 1u};
    const lib_u32 flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF;
    lib_u8 pass;

    for (pass = 0u; pass < 2u; ++pass) {
        x86_core_base_machine_context *machine = LIB_NULL;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        x86_core_base_cpu_debug_register_patch patch = {0};
        lib_u16 before = 0x8123u, observed = 0u;
        lib_i32 failed = !ibmpc_hardware_test_board_base_cpu_board_limit_prepare(&machine,
            pass ? shrd : shld, sizeof(shld), pass == 0u, pass == 0u);

        if (!failed) {
            lib_status patch_status, write_status, run_status;
            lib_status snapshot_status, read_status;
            patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
            patch.values[X86_CORE_BASE_CPU_DEBUG_ECX] = 0x7654u;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = flags;
            patch_status = x86_core_base_machine_debug_patch_registers(machine, &patch);
            write_status = x86_core_base_machine_memory_write(machine, 0x3010u, &before,
                sizeof(before));
            run_status = x86_core_base_machine_run(machine,
                (x86_core_base_machine_run_budget){1u, 0u}, &result);
            snapshot_status = x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after);
            read_status = x86_core_base_machine_debug_read_real(machine, 0x0301u, 0u,
                &observed, sizeof(observed));
            failed |= patch_status != LIB_STATUS_OK ||
                write_status != LIB_STATUS_OK ||
                !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(run_status, &result) ||
                snapshot_status != LIB_STATUS_OK ||
                read_status != LIB_STATUS_OK || observed != before ||
                after.eflags != flags || after.eip != 0u;
        }
        x86_core_base_machine_destroy(machine);
        if (failed) {
            lib_c_fprintf(lib_c_stderr, "shift board pass=%u eip=%u flags=%u memory=%u\n",
                (unsigned)pass,
                (unsigned)after.eip, (unsigned)after.eflags,
                (unsigned)observed);
            return 0;
        }
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_shift_test_access_failure()) return 1;
    lib_c_printf("DOUBLE-SHIFT:OK\n");
    lib_c_printf("DOUBLE-SHIFT-PROFILES:OK\n");
    return 0;
}
