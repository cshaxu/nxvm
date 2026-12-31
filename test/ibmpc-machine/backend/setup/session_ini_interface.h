#ifndef IBMPC_MACHINE_TEST_BACKEND_SETUP_SESSION_INI_INTERFACE_H
#define IBMPC_MACHINE_TEST_BACKEND_SETUP_SESSION_INI_INTERFACE_H

#include "lib/types/atomic_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"
#include "ibmpc-machine/media/media_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "ibmpc-machine/backend/ini_interface.h"

typedef struct ibmpc_machine_test_backend_setup_ini_session ibmpc_machine_test_backend_setup_ini_session;

typedef lib_status (*ibmpc_machine_test_backend_setup_ini_session_overlay_transform)(
    ibmpc_machine_test_backend_setup_ini_session *session, void *opaque);

struct ibmpc_machine_test_backend_setup_ini_session {
    ibmpc_machine_backend_request request;
    lib_bool configured;
    ibmpc_machine_runtime_instance *session;
    emulator_machine *emulator_machine;
    lib_atomic_u32 paused_count;
    ibmpc_machine_test_backend_setup_ini_session_overlay_transform transform;
    void *transform_opaque;
};

/* The integration boundary accepts one ini request. VM opens declared
 * external media as discard-only sparse overlays; tests never alter assets. */
lib_i32 ibmpc_machine_test_backend_setup_ini_session_assets_present(
    const ibmpc_machine_backend_request *request);
lib_status ibmpc_machine_test_backend_setup_ini_session_open(const char *directory,
    const char *file_name, ibmpc_machine_test_backend_setup_ini_session *out_session);
lib_status ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(const char *directory,
    const char *file_name, ibmpc_machine_test_backend_setup_ini_session_overlay_transform transform,
    void *opaque, ibmpc_machine_test_backend_setup_ini_session *out_session);
lib_status ibmpc_machine_test_backend_setup_ini_session_overlay_read(const ibmpc_machine_test_backend_setup_ini_session *session,
    ibmpc_hardware_board_base_media_id id, void **out_bytes, lib_size *out_count);
lib_status ibmpc_machine_test_backend_setup_ini_session_overlay_write(ibmpc_machine_test_backend_setup_ini_session *session,
    ibmpc_hardware_board_base_media_id id, const void *bytes, lib_size byte_count);
lib_status ibmpc_machine_test_backend_setup_ini_session_restart(ibmpc_machine_test_backend_setup_ini_session *session);
/* Integration uses the same composed Common executor as the product whenever
 * a test drives a running guest.  Direct Core loops remain for owner-local
 * controller tests that deliberately do not submit host input. */
lib_status ibmpc_machine_test_backend_setup_ini_session_start(ibmpc_machine_test_backend_setup_ini_session *session);
lib_i32 ibmpc_machine_test_backend_setup_ini_session_wait_for_state(const ibmpc_machine_test_backend_setup_ini_session *session,
    emulator_machine_state state, lib_u32 milliseconds);
lib_status ibmpc_machine_test_backend_setup_ini_session_pause(ibmpc_machine_test_backend_setup_ini_session *session,
    lib_u32 milliseconds);
lib_status ibmpc_machine_test_backend_setup_ini_session_resume(ibmpc_machine_test_backend_setup_ini_session *session,
    lib_u32 milliseconds);
/* Wait for a new completed pause, never the pre-resume PAUSED state. */
lib_status ibmpc_machine_test_backend_setup_ini_session_resume_until_paused(ibmpc_machine_test_backend_setup_ini_session *session,
    lib_u32 milliseconds);
lib_status ibmpc_machine_test_backend_setup_ini_session_reset(ibmpc_machine_test_backend_setup_ini_session *session,
    lib_u32 milliseconds);
void ibmpc_machine_test_backend_setup_ini_session_close(ibmpc_machine_test_backend_setup_ini_session *session);

#endif
