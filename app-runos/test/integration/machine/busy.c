#include "lib/types/file.h"
#include "lib/types/test.h"
#include "lib/types/win32/clock.h"
#include "x86-core-base/machine/machine_interface.h"

static lib_u64 process_time_100ns(void)
{
    FILETIME created, exited, kernel, user;
    lib_test_assert(GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user));
    return (((lib_u64)kernel.dwHighDateTime << 32) | kernel.dwLowDateTime) +
        (((lib_u64)user.dwHighDateTime << 32) | user.dwLowDateTime);
}

static void load_busy_guest(x86_core_machine *machine)
{
    static const lib_u8 code[] = {
        0x66, 0x31, 0xc0,                  /* xor eax,eax */
        0x66, 0xb9, 0x00, 0x00, 0x00, 0x04, /* mov ecx,0x04000000 */
        0x66, 0x83, 0xc0, 0x07,            /* add eax,7 */
        0x66, 0x49, 0x75, 0xf8,            /* dec ecx; jnz add */
        0x66, 0xa3, 0x00, 0x05, 0xf4       /* mov [0500],eax; hlt */
    };
    const lib_u32 clear = 0u;
    lib_test_assert(x86_core_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_memory_write(machine, 0x1000u, code, sizeof(code)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_memory_write(machine, 0x500u, &clear, sizeof(clear)) == LIB_STATUS_OK);
}

void runos_check_busy(x86_core_machine *machine)
{
    const x86_core_machine_run_budget slice = {.ticks = 1000000u};
    const x86_core_machine_run_budget limit = {.ticks = 2000000000u};
    x86_core_machine_run_result result;
    lib_test_assert(x86_core_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    load_busy_guest(machine);
    lib_test_assert(x86_core_machine_run(machine, slice, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_BUDGET && result.ticks >= slice.ticks);
    lib_c_printf("busy slice ticks=%llu\n", result.ticks);
    lib_test_assert(x86_core_machine_request_stop(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_run(machine, slice, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_REQUESTED && result.ticks == 0u);

    lib_win32_counter frequency;
    lib_test_assert(lib_win32_query_performance_frequency(&frequency));
    lib_c_printf("busy qpc_hz=%llu iterations=67108864 warmup_index=0\n", (lib_u64)frequency.QuadPart);
    for (lib_u32 sample = 0u; sample <= 7u; ++sample) {
        load_busy_guest(machine);
        lib_win32_counter start, end;
        const lib_u64 cpu = process_time_100ns();
        lib_test_assert(lib_win32_query_performance_counter(&start));
        lib_test_assert(x86_core_machine_run(machine, limit, &result) == LIB_STATUS_OK);
        lib_test_assert(lib_win32_query_performance_counter(&end));
        const lib_u64 used = process_time_100ns() - cpu;
        lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
        lib_test_assert(result.ticks > 0u && result.ticks == result.elapsed_ticks);
        lib_u32 value;
        lib_test_assert(x86_core_machine_memory_read(machine, 0x500u, &value, sizeof(value)) == LIB_STATUS_OK);
        lib_test_assert(value == 7u * 0x04000000u);
        lib_c_printf("busy sample=%u wall_qpc=%llu cpu_100ns=%llu ticks=%llu value=%08X\n",
            sample, (lib_u64)(end.QuadPart - start.QuadPart), used, result.ticks, value);
    }
}
