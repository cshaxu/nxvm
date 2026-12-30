#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/debug_interface.h"

#include "support/rom/session_assets_interface.h"

lib_i32 main(void)
{
    ibmpc_machine_runtime_instance *machine = LIB_NULL;
    x86_core_base_cpu_state cpu;
    lib_u32 eax;

    if (dll_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL || ibmpc_machine_test_runtime_support_session_observe(machine).core == LIB_NULL ||
        x86_core_base_machine_get_cpu_state(ibmpc_machine_test_runtime_support_session_observe(machine).core, &cpu) != LIB_STATUS_OK ||
        cpu.cs != 0xf000u || cpu.eip != 0xfff0u ||
        x86_core_base_machine_debug_write_register(ibmpc_machine_test_runtime_support_session_observe(machine).core,
            X86_CORE_BASE_CPU_DEBUG_EAX, 0x12345678u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_register(ibmpc_machine_test_runtime_support_session_observe(machine).core,
            X86_CORE_BASE_CPU_DEBUG_EAX, &eax) != LIB_STATUS_OK || eax != 0x12345678u) {
        ibmpc_machine_runtime_destroy(machine);
        return 1;
    }
    if (ibmpc_machine_runtime_destroy(machine) != LIB_STATUS_OK) return 1;
    puts("CORE-EXECUTOR-STORAGE:OK");
    return 0;
}
