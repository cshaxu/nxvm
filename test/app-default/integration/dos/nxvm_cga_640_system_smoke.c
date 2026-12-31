#include "ibmpc-machine/media/media_interface.h"
#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include <stdio.h>

#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define APP_DEFAULT_TEST_INTEGRATION_DOS_CGA254_BOOT_BUDGET 500000u

static lib_status app_default_test_integration_dos_cga254_boot_fixture(ibmpc_machine_test_backend_setup_ini_session *session,
    void *opaque)
{
    static const lib_u8 boot_code[] = {
        0x31u, 0xc0u, 0x8eu, 0xd8u,
        0xb8u, 0x06u, 0x00u, 0xcdu, 0x10u,
        0xb8u, 0x00u, 0xb8u, 0x8eu, 0xc0u, 0x31u, 0xffu,
        0xb0u, 0xa0u, 0xaau, 0xbfu, 0x00u, 0x20u, 0xb0u, 0x40u, 0xaau,
        0xb8u, 0x03u, 0x00u, 0xcdu, 0x10u,
        0xebu, 0xfeu
    };
    lib_u8 *image = LIB_NULL;
    lib_size image_size = 0u;
    lib_status status;

    (void)opaque;
    status = ibmpc_machine_test_backend_setup_ini_session_overlay_read(session, IBMPC_MACHINE_MEDIA_FDD_ID,
        (void **)&image, &image_size);
    if (status == LIB_STATUS_OK && image_size >= 512u) {
        lib_memory_set(image, 0, 512u);
        lib_memory_copy(image, boot_code, sizeof(boot_code));
        image[510u] = 0x55u;
        image[511u] = 0xaau;
        status = ibmpc_machine_test_backend_setup_ini_session_overlay_write(session,
            IBMPC_MACHINE_MEDIA_FDD_ID, image, image_size);
    } else if (status == LIB_STATUS_OK) {
        status = LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_release(image);
    return status;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    ibmpc_hardware_chips_video_snapshot snapshot;
    ibmpc_machine_runtime_instance *session;
    lib_u8 mode = 0u;
    lib_u32 instruction;
    lib_i32 saw_cga = 0;
    lib_i32 saw_text = 0;

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(
            argv[1], argv[2], app_default_test_integration_dos_cga254_boot_fixture, LIB_NULL,
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    for (instruction = 0u; instruction < APP_DEFAULT_TEST_INTEGRATION_DOS_CGA254_BOOT_BUDGET; ++instruction) {
        lib_status capture_status;

        if (x86_core_base_machine_run(view.core, budget, &result) != LIB_STATUS_OK ||
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) goto done;
        capture_status = ibmpc_hardware_board_base_capture_display_snapshot(view.board, &snapshot);
        if (capture_status != LIB_STATUS_OK && capture_status != LIB_STATUS_UNSUPPORTED) goto done;
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_bool advanced = LIB_FALSE;

            if (ibmpc_machine_test_runtime_support_session_advance_wait(session, &result, &advanced) !=
                    LIB_STATUS_OK || !advanced) goto done;
        }
        if (capture_status != LIB_STATUS_OK) continue;
        if (snapshot.kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2 &&
            snapshot.pixels[0] == 1u && snapshot.pixels[1] == 0u &&
            snapshot.pixels[2] == 1u && snapshot.pixels[640u] == 0u &&
            snapshot.pixels[641u] == 1u && snapshot.palette_rgb[0] == 0u &&
            snapshot.palette_rgb[1] == 0xffffffu &&
            x86_core_base_machine_memory_read(view.core, 0x0449u, &mode,
                sizeof(mode)) == LIB_STATUS_OK && mode == 0x06u) {
            saw_cga = 1;
        }
        if (saw_cga && snapshot.kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT &&
            x86_core_base_machine_memory_read(view.core, 0x0449u, &mode,
                sizeof(mode)) == LIB_STATUS_OK && mode == 0x03u) {
            saw_text = 1;
            break;
        }
    }

done:
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    if (!saw_cga || !saw_text) return 1;
    printf("NXVM:CGA-640:SYSTEM:OK\n");
    return 0;
}
