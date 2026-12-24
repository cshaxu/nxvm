#ifndef NXVM_PRODUCT_TEST_SETUP_CMOS_SEED_INTERFACE_H
#define NXVM_PRODUCT_TEST_SETUP_CMOS_SEED_INTERFACE_H

#include "session_ini_interface.h"
#include "../../nxvm-machine/runtime/support/session_checks_interface.h"
#include "../../nxvm-hardware/board-base/composition/composition_fixture_interface.h"

static lib_bool nxvm_product_test_setup_ini_session_cmos_matches(const char *directory,
    const char *file_name, lib_u8 index, lib_u8 expected)
{
    nxvm_product_test_setup_ini_session ini_session;
    lib_u8 observed;

    if (nxvm_product_test_setup_ini_session_open(directory, file_name, &ini_session) !=
        LIB_STATUS_OK) return LIB_FALSE;
    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(ini_session.session);
    nxvm_hardware_test_board_base_composition_write_port_after_run(view.core,
        0x0070u, index);
    observed = (lib_u8)nxvm_hardware_test_board_base_composition_read_port_after_run(
        view.core, 0x0071u);
    nxvm_product_test_setup_ini_session_close(&ini_session);
    return observed == expected;
}

#endif
