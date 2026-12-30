#include "support/rom/session_assets_interface.h"
#include "../ibmpc-machine/runtime/support/session_cases_interface.h"

lib_i32 main(void)
{
    return ibmpc_machine_test_runtime_support_check_fault_outcome_runner(dll_nxvm_test_support_rom_default_pc_at_session_create);
}
