#include "controller_fixture_interface.h"
#include "lib/types/file_interface.h"

lib_i32 main(void)
{
    if (ibmpc_hardware_test_board_xt_xt_construction_rollback()) return 1;
    lib_c_printf("XT-PPI-REGISTRATION:OK\n");
    return 0;
}
