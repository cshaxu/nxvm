#include "app-my5170/machine_config_interface.h"
#include "../nxvm-machine/runtime/support/dma_deadline_fixture_interface.h"

static lib_i32 app_my5170_test_configure(nxvm_hardware_board_base_config *out_configuration)
{
    const nxvm_hardware_board_base_pc_at_descriptor *profile =
        app_my5170_model_339_descriptor_get();
    nxvm_hardware_board_base_pc_at_cpu_contract contract;
    nxvm_hardware_board_base_controller_timing_rules rules;

    return out_configuration == LIB_NULL || profile == LIB_NULL ||
        !nxvm_hardware_board_base_pc_at_cpu_contract_select(profile, profile->cpu_profile,
            profile->fpu_profile, &contract) ||
        !nxvm_hardware_board_base_pc_at_core_config_materialize(profile, &contract,
            out_configuration, &rules);
}

lib_i32 main(void)
{
    if (nxvm_machine_test_runtime_support_dma_deadline_assert("ibm-5170-model-339", app_my5170_test_configure)) return 1;
    lib_c_printf("IBM-5170-DMA-DEADLINE:OK\n");
    return 0;
}
