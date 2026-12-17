#include "../support/rom/session_assets_interface.h"
#include "../../x86-nxvm/machine/support/session_cases_interface.h"

lib_i32 main(void)
{
    return test_x86_nxvm_check_runner_error_propagation(vm_test_default_pc_at_session_create);
}
