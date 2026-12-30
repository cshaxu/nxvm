#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

static lib_i32 ibmpc_hardware_test_board_base_composition_verify_machine_profiles(x86_core_base_cpu_profile cpu_profile,
    x86_core_base_fpu_profile fpu_profile)
{
    ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = cpu_profile,
        .fpu_profile = fpu_profile
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_profile observed_cpu;
    x86_core_base_fpu_profile observed_fpu;
    lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK ||
        x86_core_base_machine_get_cpu_profile(machine, &observed_cpu) != LIB_STATUS_OK ||
        x86_core_base_machine_get_fpu_profile(machine, &observed_fpu) != LIB_STATUS_OK ||
        observed_cpu != cpu_profile || observed_fpu != fpu_profile;

    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    ibmpc_hardware_board_base_config default_config = {
        .memory_bytes = (2u * 1024u * 1024u)
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_test_board_base_composition_verify_machine_profiles(X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_FPU_PROFILE_NONE);
    failed |= ibmpc_hardware_test_board_base_composition_verify_machine_profiles(X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_FPU_PROFILE_NONE);
    failed |= ibmpc_hardware_test_board_base_composition_verify_machine_profiles(X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_FPU_PROFILE_8087);
    failed |= ibmpc_hardware_test_board_base_composition_verify_machine_profiles(X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_FPU_PROFILE_80287);
    failed |= ibmpc_hardware_test_board_base_composition_verify_machine_profiles(X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_FPU_PROFILE_80387);
    failed |= ibmpc_hardware_board_base_create(&default_config, &machine, LIB_NULL) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_get_cpu_profile(machine, &cpu_profile) != LIB_STATUS_OK ||
        cpu_profile != X86_CORE_BASE_CPU_PROFILE_80386;
    failed |= x86_core_base_machine_get_fpu_profile(machine, &fpu_profile) != LIB_STATUS_OK ||
        fpu_profile != X86_CORE_BASE_FPU_PROFILE_NONE;
    x86_core_base_machine_destroy(machine);

    if (failed) return 1;
    lib_c_printf("CPU-FPU-PROFILES:OK\n");
    return 0;
}
