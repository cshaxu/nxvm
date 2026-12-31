#include "lib/types/scalar_interface.h"
#include "lib/base/sync_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"
#include "test/ibmpc-machine/runtime/support/nxvm_presentation_capture_interface.h"

#include <stdio.h>

/* Boot in real mode. INT 13h reads sectors 1-2 into 0000:8000, writes
 * them to 3-4 and reads 3-4 into 0000:9000. Check CF, AH and port 1F7h
 * after each return, then compare both full word streams with SCASW.
 * The guest writes ATAP on success or ATAF at the first failure. */
static lib_status app_default_test_integration_hdd_prepare_transfer(ibmpc_machine_test_backend_setup_ini_session *session, void *opaque)
{
    static const lib_u8 boot[512] = {
        0xfau, 0x31u, 0xc0u, 0x8eu, 0xd0u, 0xbcu, 0x00u, 0x7cu, 0x8eu, 0xc0u,
        0xfcu, 0xbbu, 0x00u, 0x80u, 0xbau, 0x80u, 0x00u, 0xb9u, 0x01u, 0x00u,
        0xb8u, 0x02u, 0x02u, 0xcdu, 0x13u, 0x72u, 0x60u, 0xe8u, 0x4eu, 0x00u,
        0x89u, 0xdfu, 0xb8u, 0x5au, 0x0au, 0xb9u, 0x00u, 0x01u, 0xf3u, 0xafu,
        0x75u, 0x51u, 0xb8u, 0xa5u, 0x5au, 0xb9u, 0x00u, 0x01u, 0xf3u, 0xafu,
        0x75u, 0x47u, 0xb9u, 0x03u, 0x00u, 0xb8u, 0x02u, 0x03u, 0xcdu, 0x13u,
        0x72u, 0x3du, 0xe8u, 0x2bu, 0x00u, 0xbbu, 0x00u, 0x90u, 0xb9u, 0x03u,
        0x00u, 0xb8u, 0x02u, 0x02u, 0xcdu, 0x13u, 0x72u, 0x2du, 0xe8u, 0x1bu,
        0x00u, 0x89u, 0xdfu, 0xb8u, 0x5au, 0x0au, 0xb9u, 0x00u, 0x01u, 0xf3u,
        0xafu, 0x75u, 0x1eu, 0xb8u, 0xa5u, 0x5au, 0xb9u, 0x00u, 0x01u, 0xf3u,
        0xafu, 0x75u, 0x14u, 0xb8u, 0x50u, 0x07u, 0xebu, 0x12u, 0x84u, 0xe4u,
        0x75u, 0x0bu, 0x52u, 0xbau, 0xf7u, 0x01u, 0xecu, 0x5au, 0xa8u, 0x89u,
        0x75u, 0x01u, 0xc3u, 0xb8u, 0x46u, 0x07u, 0xbbu, 0x00u, 0xb8u, 0x8eu,
        0xc3u, 0x26u, 0xc7u, 0x06u, 0x00u, 0x00u, 0x41u, 0x07u, 0x26u, 0xc7u,
        0x06u, 0x02u, 0x00u, 0x54u, 0x07u, 0x26u, 0xc7u, 0x06u, 0x04u, 0x00u,
        0x41u, 0x07u, 0x26u, 0xa3u, 0x06u, 0x00u, 0xfbu, 0xf4u, 0xebu, 0xfdu,
        [510] = 0x55u, 0xaau
    };
    lib_u8 disk[2048] = {0};
    (void)opaque;
    for (lib_size i = 0u; i < 512u; i += 2u) {
        disk[i] = 0x5au;
        disk[i + 1u] = 0x0au;
        disk[512u + i] = 0xa5u;
        disk[513u + i] = 0x5au;
    }
    lib_status status = ibmpc_machine_test_backend_setup_ini_session_overlay_write(session,
        IBMPC_MACHINE_MEDIA_HDD_ID, disk, sizeof(disk));
    if (status != LIB_STATUS_OK) return status;
    return ibmpc_machine_test_backend_setup_ini_session_overlay_write(session, IBMPC_MACHINE_MEDIA_FDD_ID,
        boot, sizeof(boot));
}

static lib_bool app_default_test_integration_hdd_transfer_completed(ibmpc_machine_test_backend_setup_ini_session *session)
{
    ibmpc_hardware_test_adapter_guest_display_frame frame;
    for (lib_u32 elapsed = 0u; elapsed < 10000u; elapsed += 10u) {
        if (ibmpc_machine_test_runtime_support_machine_capture_presentation(session->session, &frame) == LIB_STATUS_OK &&
            frame.kind == IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_TEXT &&
            frame.characters[0] == 'A' && frame.characters[1] == 'T' &&
            frame.characters[2] == 'A') {
            if (frame.characters[3] == 'P') return LIB_TRUE;
            if (frame.characters[3] == 'F') return LIB_FALSE;
        }
        lib_base_sync_sleep_milliseconds(10u);
    }
    return LIB_FALSE;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session session;
    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(
            argv[1], argv[2], app_default_test_integration_hdd_prepare_transfer, LIB_NULL, &session) != LIB_STATUS_OK)
        return 1;
    const lib_bool passed = ibmpc_machine_test_backend_setup_ini_session_start(&session) == LIB_STATUS_OK &&
        app_default_test_integration_hdd_transfer_completed(&session);
    ibmpc_machine_test_backend_setup_ini_session_close(&session);
    if (!passed) {
        fprintf(stderr, "INT 13h did not complete the paired PIO transfers\n");
        return 1;
    }
    puts("NXVM:INT13:PIO:OK");
    return 0;
}
