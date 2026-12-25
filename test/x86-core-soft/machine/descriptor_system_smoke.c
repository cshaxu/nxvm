#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "lib/types/file_interface.h"

lib_i32 main(void)
{
    static const lib_u8 code[] = {
        0x26u, 0xc7u, 0x47u, 0x02u, 0xffu, 0xffu, 0xf4u
    };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX)
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u16 observed = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0u, code, sizeof(code)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){32u, 0u}, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
        diagnostic.first_fault.valid ||
        x86_core_base_machine_memory_read(machine, 2u, &observed, sizeof(observed)) != LIB_STATUS_OK ||
        observed != 0xffffu;

    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("M5::CONTROL-STATE:OK\n");
    return 0;
}
