#include "support/rom/session_assets_interface.h"
#include "../nxvm-machine/runtime/support/session_cases_interface.h"

lib_i32 main(void)
{
    return nxvm_machine_test_runtime_support_check_runner_error_propagation(app_nxvm_test_support_rom_default_pc_at_session_create);
}
