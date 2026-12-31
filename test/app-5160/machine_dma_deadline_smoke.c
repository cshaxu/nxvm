#include "app-5160/machine_config.h"
#include "../ibmpc-machine/runtime/support/dma_deadline_fixture_interface.h"

static lib_i32 app_5160_test_configure(ibmpc_hardware_board_base_config *out_configuration)
{
    app_5160_plan_snapshot profile;

    if (app_5160_plan_create(&profile, LIB_FALSE) != LIB_STATUS_OK) return 1;
    *out_configuration = profile.values.core.configuration;
    return 0;
}

lib_i32 main(void)
{
    if (ibmpc_machine_test_runtime_support_dma_deadline_assert("ibm-5160-model-268", app_5160_test_configure)) return 1;
    lib_c_printf("IBM-5160-DMA-DEADLINE:OK\n");
    return 0;
}
