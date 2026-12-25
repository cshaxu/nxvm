#include "../../../nxvm-machine/runtime/support/session_checks_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include <windows.h>
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include <stdio.h>
#include "lib/types/text_interface.h"

#include "test/nxvm-machine/runtime/support/nxvm_presentation_capture_interface.h"
#include "test/nxvm-product/setup/session_ini_interface.h"

#define APP_NXVM_TEST_DIAGNOSTIC_DOS_DOS_FDISK_FDISK_CELLS (80u * 25u)

static DWORD WINAPI app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_run(void *opaque)
{
    nxvm_machine_test_runtime_support_session_start(opaque);
    return 0u;
}

static lib_i32 app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_has_text(const nxvm_machine_runtime_instance *session, const char *text)
{
    nxvm_hardware_test_adapter_guest_display_frame frame;
    lib_size cell;
    lib_size character;
    lib_size length = lib_text_length(text);

    if (session == LIB_NULL || text == LIB_NULL || length == 0u ||
        nxvm_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK) return 0;
    for (cell = 0u; cell + length <= APP_NXVM_TEST_DIAGNOSTIC_DOS_DOS_FDISK_FDISK_CELLS; ++cell) {
        for (character = 0u; character < length; ++character) {
            if (frame.characters[cell + character] != (lib_u8)text[character]) break;
        }
        if (character == length) return 1;
    }
    return 0;
}

static lib_i32 app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_wait(const nxvm_machine_runtime_instance *session, const char *text,
    DWORD timeout)
{
    DWORD elapsed;

    for (elapsed = 0u; elapsed < timeout; elapsed += 10u) {
        if (app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_has_text(session, text)) return 1;
        if (elapsed >= 500u && !nxvm_machine_test_runtime_support_session_running(session)) {
            return 0;
        }
        Sleep(10u);
    }
    return 0;
}

static lib_i32 app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_submit(const nxvm_machine_runtime_instance *session, const lib_u8 *codes,
    lib_size count)
{
    lib_size index;

    if (session == LIB_NULL || codes == LIB_NULL) return 0;
    for (index = 0u; index < count; ++index) {
        if (nxvm_machine_test_runtime_support_session_receive_key(session,
                codes[index]) != LIB_STATUS_OK) return 0;
    }
    return 1;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    nxvm_product_test_setup_ini_session ini_session;
    const lib_u8 enter[] = {0x5au};
    const lib_u8 four_make[] = {0x25u};
    const lib_u8 four_break[] = {0xf0u, 0x25u};
    const lib_u8 fdisk[] = {0x2bu, 0xf0u, 0x2bu, 0x23u, 0xf0u, 0x23u,
        0x43u, 0xf0u, 0x43u, 0x1bu, 0xf0u, 0x1bu, 0x42u, 0xf0u, 0x42u, 0x5au};
    HANDLE thread = LIB_NULL;
    nxvm_machine_runtime_instance *session = LIB_NULL;
    lib_i32 passed = 0;

    if (argc != 3 || nxvm_product_test_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if ((thread = CreateThread(LIB_NULL, 0u,
            app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_run, session, 0u, LIB_NULL)) == LIB_NULL) goto done;
    if (!app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_wait(session, "Enter new date", 60000u) ||
        !app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_submit(session, enter, sizeof(enter)) ||
        !app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_wait(session, "Enter new time", 60000u) ||
        !app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_submit(session, enter, sizeof(enter)) ||
        !app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_wait(session, "A:\\>", 60000u) ||
        !app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_submit(session, fdisk, sizeof(fdisk)) ||
        !app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_wait(session, "FDISK Options", 60000u)) goto done;
    Sleep(3000u);
    if (!app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_submit(session, four_make, sizeof(four_make))) goto done;
    Sleep(100u);
    if (!app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_submit(session, four_break, sizeof(four_break))) goto done;
    Sleep(100u);
    if (!app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_submit(session, enter, sizeof(enter))) goto done;
    if (!app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_wait(session, "Display Partition Information", 60000u)) goto done;
    Sleep(1000u);
    if (!app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_has_text(session, "Display Partition Information") ||
        !app_nxvm_test_diagnostic_dos_dos_fdisk_fdisk_has_text(session, "Press Esc to continue")) goto done;
    passed = 1;

done:
    if (session != LIB_NULL) nxvm_machine_test_runtime_support_session_stop(session);
    if (thread != LIB_NULL) {
        WaitForSingleObject(thread, 2000u);
        CloseHandle(thread);
    }
    nxvm_product_test_setup_ini_session_close(&ini_session);
    if (!passed) return 1;
    printf("NXVM:FDISK:OPTION4:EXTERNAL:OK\n");
    return 0;
}
