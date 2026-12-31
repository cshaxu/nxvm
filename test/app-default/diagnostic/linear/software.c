#include "probe.h"

x86_core_base_machine_executor_config app_default_test_diagnostic_linear_probe_config(void)
{
    return (x86_core_base_machine_executor_config){
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .ticks_per_instruction = 2u
    };
}

void app_default_test_diagnostic_linear_probe_collect(app_default_test_diagnostic_linear_linear_surface *s, lib_bool mapped)
{
    (void)mapped;
    lib_c_printf("software stores %u\n", s->transfers);
    lib_test_assert(s->transfers >= 4096u && s->dirty[0] == 15u);
}
