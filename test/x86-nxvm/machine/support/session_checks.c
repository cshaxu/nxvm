#include "session_checks.h"
#include "media.h"
#include "x86-nxvm/machine/machine_private.h"

test_x86_nxvm_session_view test_x86_nxvm_session_observe(const x86_nxvm_machine *session)
{
    return (test_x86_nxvm_session_view){
        .core = session->x86_core_machine,
        .board = session->board,
        .construction = &session->construction
    };
}

lib_bool test_x86_nxvm_session_fdd_matches(const x86_nxvm_machine *session,
    lib_u32 cylinders, lib_u32 heads, lib_u32 sectors)
{
    const x86_nxvm_board_media_info info = vm_test_fdd_info(session->floppy[0]);

    return info.geometry.cylinders == cylinders && info.geometry.heads == heads &&
        info.geometry.sectors_per_track == sectors;
}

lib_bool test_x86_nxvm_session_reset(x86_nxvm_machine *session)
{
    emulator_machine_driver driver;

    return x86_nxvm_machine_describe_emulator_driver(session, &driver) == LIB_STATUS_OK &&
        driver.reset(driver.context);
}
