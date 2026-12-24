#ifndef TEST_NXVM_SETUP_CMOS_SEED_H
#define TEST_NXVM_SETUP_CMOS_SEED_H

#include "session_ini_interface.h"
#include "../../nxvm-machine/runtime/support/session_checks_interface.h"
#include "../../nxvm-hardware/board-base/composition/composition_fixture_interface.h"

static lib_bool integration_ini_session_cmos_matches(const char *directory,
    const char *file_name, lib_u8 index, lib_u8 expected)
{
    integration_ini_session ini_session;
    lib_u8 observed;

    if (integration_ini_session_open(directory, file_name, &ini_session) !=
        LIB_STATUS_OK) return LIB_FALSE;
    const test_nxvm_session_view view = test_nxvm_session_observe(ini_session.session);
    test_nxvm_write_port_after_run(view.core,
        0x0070u, index);
    observed = (lib_u8)test_nxvm_read_port_after_run(
        view.core, 0x0071u);
    integration_ini_session_close(&ini_session);
    return observed == expected;
}

#endif
