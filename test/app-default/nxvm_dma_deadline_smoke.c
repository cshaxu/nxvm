#include "app-default/machine_config_interface.h"
#include "../ibmpc-machine/runtime/support/dma_deadline_fixture_interface.h"

static lib_i32 app_default_test_configure(ibmpc_hardware_board_base_config *out_configuration)
{
    const ibmpc_hardware_board_base_pc_at_descriptor *profile =
        app_default_default_pc_at_descriptor_get();
    ibmpc_hardware_board_base_pc_at_cpu_contract contract;
    ibmpc_hardware_board_base_controller_timing_rules rules;

    return out_configuration == LIB_NULL || profile == LIB_NULL ||
        !ibmpc_hardware_board_base_pc_at_cpu_contract_select(profile, profile->cpu_profile,
            profile->fpu_profile, &contract) ||
        !ibmpc_hardware_board_base_pc_at_core_config_materialize(profile, &contract,
            out_configuration, &rules);
}

lib_i32 main(void)
{
    if (ibmpc_machine_test_runtime_support_dma_deadline_assert("default-pc-at", app_default_test_configure)) return 1;
    lib_c_printf("DEFAULT-PC-AT-DMA-DEADLINE:OK\n");
    return 0;
}
