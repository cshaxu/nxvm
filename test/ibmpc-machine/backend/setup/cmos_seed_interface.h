#ifndef IBMPC_MACHINE_TEST_BACKEND_SETUP_CMOS_SEED_INTERFACE_H
#define IBMPC_MACHINE_TEST_BACKEND_SETUP_CMOS_SEED_INTERFACE_H

#include "session_ini_interface.h"
#include "../../runtime/support/session_checks_interface.h"
#include "../../../ibmpc-hardware/board-base/composition/composition_fixture_interface.h"

static lib_bool ibmpc_machine_test_backend_setup_ini_session_cmos_matches(const char *directory,
    const char *file_name, lib_u8 index, lib_u8 expected)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    lib_u8 observed;

    if (ibmpc_machine_test_backend_setup_ini_session_open(directory, file_name, &ini_session) !=
        LIB_STATUS_OK) return LIB_FALSE;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(ini_session.session);
    ibmpc_hardware_test_board_base_composition_write_port_after_run(view.core,
        0x0070u, index);
    observed = (lib_u8)ibmpc_hardware_test_board_base_composition_read_port_after_run(
        view.core, 0x0071u);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return observed == expected;
}

#endif
