#include "app-my5160/machine_config.h"
#include "../../nxvm-machine/runtime/support/dma_deadline_fixture_interface.h"

static lib_i32 configure(nxvm_hardware_board_base_config *out_configuration)
{
    vm_profile_xt_5160_268_plan_snapshot profile;

    if (vm_profile_xt_5160_268_plan_create(&profile, LIB_FALSE) != LIB_STATUS_OK) return 1;
    *out_configuration = profile.values.core.configuration;
    return 0;
}

lib_i32 main(void)
{
    if (nxvm_machine_test_runtime_support_dma_deadline_assert("ibm-5160-model-268", configure)) return 1;
    lib_c_printf("IBM-5160-DMA-DEADLINE:OK\n");
    return 0;
}
