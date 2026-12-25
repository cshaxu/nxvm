#include "lib/types/test_interface.h"
#include "x86-core-base/machine/machine_interface.h"

void app_runos_test_integration_machine_check_busy(x86_core_base_machine_context *machine)
{
    static const lib_u8 code[] = {
        0x66, 0x31, 0xc0,                  /* xor eax,eax */
        0x66, 0xb9, 0x00, 0x00, 0x00, 0x04, /* mov ecx,0x04000000 */
        0x66, 0x83, 0xc0, 0x07,            /* add eax,7 */
        0x66, 0x49, 0x75, 0xf8,            /* dec ecx; jnz add */
        0x66, 0xa3, 0x00, 0x05, 0xf4       /* mov [0500],eax; hlt */
    };
    const lib_u32 clear = 0u;
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x1000u, code, sizeof(code)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x500u, &clear, sizeof(clear)) == LIB_STATUS_OK);

    const x86_core_base_machine_run_budget slice = {.ticks = 1000000u};
    const x86_core_base_machine_run_budget limit = {.ticks = 2000000000u};
    x86_core_base_machine_run_result result;
    lib_test_assert(x86_core_base_machine_run(machine, slice, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.ticks >= slice.ticks);
    const lib_u64 partial = result.ticks;
    lib_test_assert(x86_core_base_machine_run(machine, limit, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(result.ticks > 0u && partial + result.ticks == result.elapsed_ticks);
    lib_u32 value;
    lib_test_assert(x86_core_base_machine_memory_read(machine, 0x500u, &value, sizeof(value)) == LIB_STATUS_OK);
    lib_test_assert(value == 7u * 0x04000000u);

    /* Consuming a latched stop cold-resets RAM, so verify the result first. */
    lib_test_assert(x86_core_base_machine_request_stop(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine, slice, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_REQUESTED && result.ticks == 0u);
}
