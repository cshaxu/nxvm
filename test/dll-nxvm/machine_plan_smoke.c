#include "dll-nxvm/machine_config_interface.h"
#include "lib/types/scalar_interface.h"

lib_i32 main(void)
{
    const dll_nxvm_default_at_request request = {
        DLL_NXVM_DEFAULT_AT_SESSION_OPTION_CPU_FPU |
        DLL_NXVM_DEFAULT_AT_SESSION_OPTION_MEMORY |
        DLL_NXVM_DEFAULT_AT_SESSION_OPTION_FLOPPY,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_FPU_PROFILE_NONE,
        32u * 1024u * 1024u, 0x40u};
    ibmpc_hardware_board_base_pc_at_plan_snapshot profile;

    return dll_nxvm_default_at_plan_create(&request, &profile) != LIB_STATUS_OK ||
        profile.values.core.configuration.cpu_profile != X86_CORE_BASE_CPU_PROFILE_80386 ||
        profile.values.core.configuration.memory_bytes != 32u * 1024u * 1024u ||
        profile.values.core.configuration.kbc_output_pulse_ticks != 0u ||
        profile.values.allowed_session_options !=
            (DLL_NXVM_DEFAULT_AT_SESSION_OPTION_CPU_FPU |
             DLL_NXVM_DEFAULT_AT_SESSION_OPTION_MEMORY |
             DLL_NXVM_DEFAULT_AT_SESSION_OPTION_FLOPPY) ||
        profile.descriptor.cmos.floppy_type != 0x40u;
}
