#include "app-my5160/machine_config.h"
#include "../nxvm-machine/runtime/support/dma_deadline_fixture_interface.h"

static lib_i32 app_my5160_test_configure(nxvm_hardware_board_base_config *out_configuration)
{
    app_my5160_plan_snapshot profile;

    if (app_my5160_plan_create(&profile, LIB_FALSE) != LIB_STATUS_OK) return 1;
    *out_configuration = profile.values.core.configuration;
    return 0;
}

lib_i32 main(void)
{
    if (nxvm_machine_test_runtime_support_dma_deadline_assert("ibm-5160-model-268", app_my5160_test_configure)) return 1;
    lib_c_printf("IBM-5160-DMA-DEADLINE:OK\n");
    return 0;
}
