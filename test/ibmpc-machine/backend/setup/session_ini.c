#include "../setup/ini_fixture_interface.h"
#include "lib/types/atomic_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include <windows.h>

#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"
#include "ibmpc-machine/backend/factory_interface.h"
#include "../../runtime/support/emulator_machine_fixture_interface.h"
#include "../../runtime/support/session_checks_interface.h"
#include "lib/base/sync_interface.h"

/* Each integration executable links its own fixed App binding. */
extern const ibmpc_machine_backend_machine_binding vm_app_machine;

static lib_i32 ibmpc_machine_test_backend_setup_ini_session_find(const char *directory,
    const char *file_name, ibmpc_machine_backend_request *out_request)
{
    lib_u8 path[IBMPC_MACHINE_BACKEND_REQUEST_PATH_MAX];
    if (directory == LIB_NULL || file_name == LIB_NULL ||
        !ibmpc_machine_backend_ini_join(path, sizeof(path), (const lib_u8 *)directory,
            (const lib_u8 *)file_name)) return 0;
    return ibmpc_machine_test_backend_setup_ini_load(path, out_request) == LIB_STATUS_OK;
}

lib_i32 ibmpc_machine_test_backend_setup_ini_session_assets_present(
    const ibmpc_machine_backend_request *request)
{
    lib_size index;

    if (request == LIB_NULL) return 0;
    for (index = 0u; index < request->floppy_count; ++index)
        if (GetFileAttributesA((const char *)request->floppy[index]) == INVALID_FILE_ATTRIBUTES) return 0;
    for (index = 0u; index < request->fixed_disk_count; ++index)
        if (GetFileAttributesA((const char *)request->fixed_disk[index]) == INVALID_FILE_ATTRIBUTES) return 0;
    return 1;
}

static lib_status ibmpc_machine_test_backend_setup_ini_session_release(ibmpc_machine_test_backend_setup_ini_session *session)
{
    lib_status status = ibmpc_machine_test_runtime_support_emulator_machine_release(session->session,
        session->emulator_machine, &ibmpc_machine_test_runtime_support_publisher);
    if (status != LIB_STATUS_OK) return status;
    session->emulator_machine = LIB_NULL;
    status = ibmpc_machine_runtime_destroy(session->session);
    if (status == LIB_STATUS_OK) session->session = LIB_NULL;
    return status;
}

lib_status ibmpc_machine_test_backend_setup_ini_session_restart(ibmpc_machine_test_backend_setup_ini_session *session)
{
    ibmpc_machine_backend_machine composed = {0};
    lib_status status;

    if (session == LIB_NULL || !session->configured) return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_machine_test_backend_setup_ini_session_release(session);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_machine_backend_compose_machine(&vm_app_machine, &session->request, &composed);
    if (status != LIB_STATUS_OK) return status;
    session->session = composed.composition.machine;
    if (session->transform != LIB_NULL) {
        status = session->transform(session, session->transform_opaque);
        if (status != LIB_STATUS_OK) {
            lib_status release = ibmpc_machine_test_backend_setup_ini_session_release(session);
            if (release != LIB_STATUS_OK) return release;
        }
    }
    return status;
}

static void ibmpc_machine_test_backend_setup_ini_session_state_fact(void *context,
    emulator_machine_state state, lib_u32 run_generation)
{
    ibmpc_machine_test_backend_setup_ini_session *session = context;

    (void)run_generation;
    if (state == EMULATOR_MACHINE_PAUSED) {
        (void)lib_atomic_u32_fetch_add_explicit(&session->paused_count,
            1u, LIB_MEMORY_ORDER_SEQ_CST);
    }
}

lib_status ibmpc_machine_test_backend_setup_ini_session_start(ibmpc_machine_test_backend_setup_ini_session *session)
{
    emulator_machine_driver driver;

    if (session == LIB_NULL || session->session == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (session->emulator_machine == LIB_NULL) {
        lib_atomic_u32_initialize(&session->paused_count, 0u);
        if (ibmpc_machine_runtime_describe_emulator_driver(session->session, &driver) != LIB_STATUS_OK ||
            ibmpc_machine_test_runtime_support_emulator_machine_create(&driver, &ibmpc_machine_test_runtime_support_publisher, &session->emulator_machine) != LIB_STATUS_OK ||
            ibmpc_machine_runtime_bind_emulator_machine(session->session, session->emulator_machine) !=
                LIB_STATUS_OK) return LIB_STATUS_INTERNAL_ERROR;
        emulator_machine_set_state_sink(session->emulator_machine,
            ibmpc_machine_test_backend_setup_ini_session_state_fact, session);
    }
    return emulator_machine_start(session->emulator_machine) ? LIB_STATUS_OK :
        LIB_STATUS_INVALID_STATE;
}

lib_i32 ibmpc_machine_test_backend_setup_ini_session_wait_for_state(const ibmpc_machine_test_backend_setup_ini_session *session,
    emulator_machine_state state, lib_u32 milliseconds)
{
    lib_u32 elapsed;

    if (session == LIB_NULL || session->emulator_machine == LIB_NULL) return 0;
    for (elapsed = 0u; elapsed < milliseconds; ++elapsed) {
        if (emulator_machine_state_get(session->emulator_machine) == state) return 1;
        lib_base_sync_sleep_milliseconds(1u);
    }
    return emulator_machine_state_get(session->emulator_machine) == state;
}

lib_status ibmpc_machine_test_backend_setup_ini_session_pause(ibmpc_machine_test_backend_setup_ini_session *session,
    lib_u32 milliseconds)
{
    if (session == LIB_NULL || session->emulator_machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (!ibmpc_machine_test_backend_setup_ini_session_wait_for_state(session, EMULATOR_MACHINE_RUNNING,
            milliseconds)) return LIB_STATUS_INVALID_STATE;
    if (!emulator_machine_pause(session->emulator_machine)) return LIB_STATUS_INVALID_STATE;
    return ibmpc_machine_test_backend_setup_ini_session_wait_for_state(session, EMULATOR_MACHINE_PAUSED,
        milliseconds) ? LIB_STATUS_OK : LIB_STATUS_INTERNAL_ERROR;
}

lib_status ibmpc_machine_test_backend_setup_ini_session_resume(ibmpc_machine_test_backend_setup_ini_session *session,
    lib_u32 milliseconds)
{
    (void)milliseconds;
    if (session == LIB_NULL || session->emulator_machine == LIB_NULL ||
        !emulator_machine_resume(session->emulator_machine)) return LIB_STATUS_INVALID_STATE;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_test_backend_setup_ini_session_resume_until_paused(ibmpc_machine_test_backend_setup_ini_session *session,
    lib_u32 milliseconds)
{
    lib_u32 before_pause;
    lib_u32 elapsed;
    lib_status status;

    if (session == LIB_NULL || session->emulator_machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    before_pause = lib_atomic_u32_load_explicit(&session->paused_count,
        LIB_MEMORY_ORDER_SEQ_CST);
    status = ibmpc_machine_test_backend_setup_ini_session_resume(session, milliseconds);
    if (status != LIB_STATUS_OK) return status;
    for (elapsed = 0u; elapsed < milliseconds; ++elapsed) {
        if (lib_atomic_u32_load_explicit(&session->paused_count,
                LIB_MEMORY_ORDER_SEQ_CST) != before_pause) return LIB_STATUS_OK;
        lib_base_sync_sleep_milliseconds(1u);
    }
    return lib_atomic_u32_load_explicit(&session->paused_count,
        LIB_MEMORY_ORDER_SEQ_CST) != before_pause ? LIB_STATUS_OK : LIB_STATUS_INTERNAL_ERROR;
}

lib_status ibmpc_machine_test_backend_setup_ini_session_reset(ibmpc_machine_test_backend_setup_ini_session *session,
    lib_u32 milliseconds)
{
    lib_u32 generation;
    lib_u32 elapsed;

    if (session == LIB_NULL || session->emulator_machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    generation = emulator_machine_run_generation(session->emulator_machine);
    if (!emulator_machine_reset(session->emulator_machine)) return LIB_STATUS_INVALID_STATE;
    for (elapsed = 0u; elapsed < milliseconds; ++elapsed) {
        if (emulator_machine_run_generation(session->emulator_machine) != generation &&
            emulator_machine_state_get(session->emulator_machine) == EMULATOR_MACHINE_PAUSED)
            return LIB_STATUS_OK;
        lib_base_sync_sleep_milliseconds(1u);
    }
    return emulator_machine_run_generation(session->emulator_machine) != generation &&
        emulator_machine_state_get(session->emulator_machine) == EMULATOR_MACHINE_PAUSED ?
        LIB_STATUS_OK : LIB_STATUS_INTERNAL_ERROR;
}

lib_status ibmpc_machine_test_backend_setup_ini_session_open(const char *directory,
    const char *file_name, ibmpc_machine_test_backend_setup_ini_session *out_session)
{
    return ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(directory, file_name,
        LIB_NULL, LIB_NULL, out_session);
}

lib_status ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(const char *directory,
    const char *file_name, ibmpc_machine_test_backend_setup_ini_session_overlay_transform transform,
    void *opaque, ibmpc_machine_test_backend_setup_ini_session *out_session)
{
    lib_status status;

    if (out_session == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(out_session, 0, sizeof(*out_session));
    if (!ibmpc_machine_test_backend_setup_ini_session_find(directory, file_name, &out_session->request)) {
        lib_c_fprintf(lib_c_stderr, "NXVM:INI-SESSION:%s:REQUEST-NOT-FOUND\n",
            file_name == LIB_NULL ? "(null)" : file_name);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!ibmpc_machine_test_backend_setup_ini_session_assets_present(&out_session->request)) {
        lib_c_fprintf(lib_c_stderr, "NXVM:INI-SESSION:%s:DECLARED-ASSET-UNAVAILABLE\n",
            file_name);
        return LIB_STATUS_UNSUPPORTED;
    }
    out_session->configured = LIB_TRUE;
    out_session->transform = transform;
    out_session->transform_opaque = opaque;
    status = ibmpc_machine_test_backend_setup_ini_session_restart(out_session);
    if (status != LIB_STATUS_OK || out_session->session == LIB_NULL) {
        lib_c_fprintf(lib_c_stderr, "NXVM:INI-SESSION:%s:OPEN-FAILED:%d\n",
            file_name, (lib_i32)status);
        ibmpc_machine_test_backend_setup_ini_session_close(out_session);
        return status == LIB_STATUS_OK ? LIB_STATUS_INTERNAL_ERROR : status;
    }
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_test_backend_setup_ini_session_overlay_read(const ibmpc_machine_test_backend_setup_ini_session *session,
    ibmpc_hardware_board_base_media_id id, void **out_bytes, lib_size *out_count)
{
    if (session == LIB_NULL || session->session == LIB_NULL ||
        out_bytes == LIB_NULL || out_count == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_machine_test_runtime_support_session_overlay_read(session->session, id, out_bytes, out_count);
}

lib_status ibmpc_machine_test_backend_setup_ini_session_overlay_write(ibmpc_machine_test_backend_setup_ini_session *session,
    ibmpc_hardware_board_base_media_id id, const void *bytes, lib_size byte_count)
{
    if (session == LIB_NULL || session->session == LIB_NULL || bytes == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    return ibmpc_machine_test_runtime_support_session_overlay_write(session->session, id, bytes, byte_count);
}

void ibmpc_machine_test_backend_setup_ini_session_close(ibmpc_machine_test_backend_setup_ini_session *session)
{
    if (session == LIB_NULL) return;
    ibmpc_machine_test_runtime_support_require_release(ibmpc_machine_test_backend_setup_ini_session_release(session));
    lib_memory_set(session, 0, sizeof(*session));
}
