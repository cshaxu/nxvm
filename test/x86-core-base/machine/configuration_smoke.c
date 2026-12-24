#include "lib/types/test_interface.h"
#include "x86-core-base/machine/machine_interface.h"

int main(void)
{
    static const struct {
        x86_core_base_cpu_profile cpu;
        lib_bool allows_fpu;
        lib_bool allows_physical;
    } profiles[] = {
        {X86_CORE_BASE_CPU_PROFILE_8086, LIB_TRUE, LIB_TRUE},
        {X86_CORE_BASE_CPU_PROFILE_8088, LIB_TRUE, LIB_TRUE},
        {X86_CORE_BASE_CPU_PROFILE_80186, LIB_TRUE, LIB_TRUE},
        {X86_CORE_BASE_CPU_PROFILE_80286, LIB_TRUE, LIB_TRUE},
        {X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, LIB_TRUE},
        {X86_CORE_BASE_CPU_PROFILE_80486SX, LIB_FALSE, LIB_TRUE},
        {X86_CORE_BASE_CPU_PROFILE_V30, LIB_FALSE, LIB_FALSE},
        {X86_CORE_BASE_CPU_PROFILE_AM386SXLV, LIB_TRUE, LIB_FALSE}
    };
    x86_core_base_machine_executor_config config = {0};
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(LIB_NULL));
    config.memory_bytes = 4096u;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    for (lib_size i = 0; i < sizeof(profiles) / sizeof(profiles[0]); ++i) {
        config.cpu_profile = profiles[i].cpu;
        for (int fpu = X86_CORE_BASE_FPU_PROFILE_NONE; fpu <= X86_CORE_BASE_FPU_PROFILE_80387; ++fpu) {
            config.fpu_profile = (x86_core_base_fpu_profile)fpu;
            const lib_bool valid = profiles[i].allows_fpu || fpu == X86_CORE_BASE_FPU_PROFILE_NONE;
            config.time_axis = (x86_core_base_machine_time_axis){0};
            config.retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_DETERMINISTIC;
            lib_test_assert(x86_core_base_machine_neutral_config_is_valid(&config) == valid);
            config.retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL;
            lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
            config.time_axis = (x86_core_base_machine_time_axis){
                X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL, 1000000u};
            lib_test_assert(x86_core_base_machine_neutral_config_is_valid(&config) ==
                (valid && profiles[i].allows_physical));
        }
    }
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386;
    config.fpu_profile = (x86_core_base_fpu_profile)99;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    config.fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE;
    config.transaction_contract.external_cycle_timing.page_bytes = 3u;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    config.transaction_contract.external_cycle_timing.page_bytes = 4096u;
    lib_test_assert(x86_core_base_machine_neutral_config_is_valid(&config));
    const x86_core_base_machine_retirement_eligibility_key entries[
        X86_CORE_BASE_MACHINE_RETIREMENT_QUALIFICATION_CAPACITY] = {0};
    x86_core_base_machine_retirement_qualification_descriptor descriptor = {entries, 0u};
    config.retirement_qualification = &descriptor;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    descriptor.entry_count = X86_CORE_BASE_MACHINE_RETIREMENT_QUALIFICATION_CAPACITY;
    lib_test_assert(x86_core_base_machine_neutral_config_is_valid(&config));
    ++descriptor.entry_count;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    descriptor.entry_count = 1u;
    descriptor.entries = LIB_NULL;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    config = (x86_core_base_machine_executor_config){
        .memory_bytes = 4096u,
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE
    };
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    config.required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE;
    lib_test_assert(x86_core_base_machine_neutral_config_is_valid(&config));
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_DEFAULT;
    config.fpu_profile = X86_CORE_BASE_FPU_PROFILE_80387;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    config.fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE;
    config.time_axis.kind = X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL;
    lib_test_assert(!x86_core_base_machine_neutral_config_is_valid(&config));
    return 0;
}
