#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "../../../ibmpc-machine/runtime/support/guest_input_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/text_interface.h"
#include <stdio.h>

#include <windows.h>

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "test/ibmpc-machine/runtime/support/nxvm_presentation_capture_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_TEXT_CELLS (80u * 25u)
#define APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_BOOT_TIMEOUT_MILLISECONDS 60000u
#define APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_COMMAND_TIMEOUT_MILLISECONDS 5000u
#define APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_DIRECTORY_TIMEOUT_MILLISECONDS 60000u

static lib_i32 app_default_test_integration_windows_windows31_checkpoint_submit_input(ibmpc_machine_runtime_instance *session,
    lib_u16 scan_code, lib_u16 virtual_key, lib_i32 pressed)
{
    ibmpc_machine_test_runtime_support_guest_input_event event = { 0 };

    if (session == LIB_NULL) return 0;
    event.kind = IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY;
    event.data.key.scan_code = scan_code;
    event.data.key.virtual_key = virtual_key;
    event.data.key.pressed = pressed != 0;
    return ibmpc_machine_test_runtime_support_submit_host_input(session, &event) == LIB_STATUS_OK;
}

static lib_i32 app_default_test_integration_windows_windows31_checkpoint_has_text(const ibmpc_machine_runtime_instance *session, const char *text)
{
    ibmpc_hardware_test_adapter_guest_display_frame frame;
    lib_size cell;
    lib_size character;
    lib_size length = lib_text_length(text);

    if (session == LIB_NULL || text == LIB_NULL || length == 0u ||
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK) return 0;
    for (cell = 0u; cell + length <= APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_TEXT_CELLS; ++cell) {
        for (character = 0u; character < length; ++character) {
            if (frame.characters[cell + character] != (lib_u8)text[character]) break;
        }
        if (character == length) return 1;
    }
    return 0;
}

static const char *app_default_test_integration_windows_windows31_checkpoint_wait_for_text(const ibmpc_machine_runtime_instance *session,
    const char *first, const char *second, DWORD timeout)
{
    DWORD elapsed;

    for (elapsed = 0u; elapsed < timeout; elapsed += 10u) {
        if (app_default_test_integration_windows_windows31_checkpoint_has_text(session, first)) return first;
        if (second != LIB_NULL && app_default_test_integration_windows_windows31_checkpoint_has_text(session, second)) return second;
        if (elapsed >= 500u && !ibmpc_machine_test_runtime_support_session_running(session)) {
            return LIB_NULL;
        }
        Sleep(10u);
    }
    return LIB_NULL;
}

static void app_default_test_integration_windows_windows31_checkpoint_submit_key(const ibmpc_machine_runtime_instance *session, lib_u16 scan_code,
    lib_u16 virtual_key)
{
    if (session == LIB_NULL) return;
    if (!app_default_test_integration_windows_windows31_checkpoint_submit_input((ibmpc_machine_runtime_instance *)session, scan_code, virtual_key, 1)) return;
    Sleep(25u);
    (void)app_default_test_integration_windows_windows31_checkpoint_submit_input((ibmpc_machine_runtime_instance *)session, scan_code, virtual_key, 0);
    Sleep(25u);
}

static void app_default_test_integration_windows_windows31_checkpoint_submit_colon(const ibmpc_machine_runtime_instance *session)
{
    if (session == LIB_NULL) return;
    if (!app_default_test_integration_windows_windows31_checkpoint_submit_input((ibmpc_machine_runtime_instance *)session, 0x2au, VK_SHIFT, 1)) return;
    Sleep(25u);
    app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x27u, VK_OEM_1);
    (void)app_default_test_integration_windows_windows31_checkpoint_submit_input((ibmpc_machine_runtime_instance *)session, 0x2au, VK_SHIFT, 0);
    Sleep(25u);
}

static void app_default_test_integration_windows_windows31_checkpoint_report(const ibmpc_machine_runtime_instance *session, const char *stage)
{
    ibmpc_hardware_test_adapter_guest_display_frame frame;
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_size row;
    lib_size column;

    if (session == LIB_NULL) return;
    printf("NXVM:WINDOWS31:CHECKPOINT:FAIL stage=%s running=%d\n", stage,
        ibmpc_machine_test_runtime_support_session_running(session));
    if (!ibmpc_machine_test_runtime_support_session_running(session) &&
        x86_core_base_machine_get_cpu_diagnostic(ibmpc_machine_test_runtime_support_session_observe(session).core, &diagnostic) ==
            LIB_STATUS_OK && diagnostic.first_fault.valid) {
        lib_size index;

        printf("NXVM:FAULT cs=%04X ip=%08X opcode=%02X%02X%02X "
            "eax=%08X ebx=%08X ecx=%08X edx=%08X esi=%08X edi=%08X\n",
            diagnostic.first_fault.point.cs, diagnostic.first_fault.point.eip,
            diagnostic.first_fault.point.bytes[0], diagnostic.first_fault.point.bytes[1],
            diagnostic.first_fault.point.bytes[2], diagnostic.first_fault.eax,
            diagnostic.first_fault.ebx, diagnostic.first_fault.ecx,
            diagnostic.first_fault.edx, diagnostic.first_fault.esi,
            diagnostic.first_fault.edi);
        for (index = 0u; index < diagnostic.recent_count; ++index) {
            printf("NXVM:RECENT cs=%04X ip=%08X opcode=%02X%02X%02X\n",
                diagnostic.recent[index].cs, diagnostic.recent[index].eip,
                diagnostic.recent[index].bytes[0], diagnostic.recent[index].bytes[1],
                diagnostic.recent[index].bytes[2]);
        }
    }
    if (ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK) return;
    for (row = 0u; row < 25u; ++row) {
        for (column = 0u; column < 80u; ++column) {
            lib_u8 character = frame.characters[row * 80u + column];
            printf("%c", character == 0u ? ' ' : character);
        }
        printf("\n");
    }
}

static void app_default_test_integration_windows_windows31_checkpoint_report_frame(const ibmpc_machine_runtime_instance *session)
{
    ibmpc_hardware_test_adapter_guest_display_frame frame;
    lib_size row;
    lib_size column;

    if (session == LIB_NULL || ibmpc_machine_test_runtime_support_machine_capture_presentation(session,
            &frame) != LIB_STATUS_OK) return;
    for (row = 0u; row < 25u; ++row) {
        for (column = 0u; column < 80u; ++column) {
            lib_u8 character = frame.characters[row * 80u + column];
            printf("%c", character == 0u ? ' ' : character);
        }
        printf("\n");
    }
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_u8 hdd_count = 0u;
    lib_u8 hdd_bda[4] = {0};
    lib_i32 c_present;
    const char *drive_result;
    const char *boot_text;
    const char *stage = "create";

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (session == LIB_NULL) goto fail;
    if (ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK) goto fail;
    stage = "date";
    boot_text = app_default_test_integration_windows_windows31_checkpoint_wait_for_text(session, "Enter new date", "A:\\>",
        APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_BOOT_TIMEOUT_MILLISECONDS);
    if (boot_text == LIB_NULL) goto fail;
    if (lib_text_compare(boot_text, "A:\\>") != 0) {
        app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x1cu, VK_RETURN);
    }
    stage = "time";
    if (lib_text_compare(boot_text, "A:\\>") != 0) {
        boot_text = app_default_test_integration_windows_windows31_checkpoint_wait_for_text(session, "Enter new time", "A:\\>",
            APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_BOOT_TIMEOUT_MILLISECONDS);
        if (boot_text == LIB_NULL) goto fail;
        if (lib_text_compare(boot_text, "A:\\>") != 0) {
            app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x1cu, VK_RETURN);
        }
    }
    stage = "prompt";
    if (app_default_test_integration_windows_windows31_checkpoint_wait_for_text(session, "A:\\>", LIB_NULL,
            APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_BOOT_TIMEOUT_MILLISECONDS) == LIB_NULL) {
        goto fail;
    }
    stage = "c-command";
    app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x2eu, 'C');
    app_default_test_integration_windows_windows31_checkpoint_submit_colon(session);
    app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x1cu, VK_RETURN);
    stage = "c-drive";
    drive_result = app_default_test_integration_windows_windows31_checkpoint_wait_for_text(session, "C:\\>",
        "Invalid drive specification", APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_COMMAND_TIMEOUT_MILLISECONDS);
    c_present = drive_result != LIB_NULL && !lib_text_compare(drive_result, "C:\\>");
    if (!c_present) goto fail;
    stage = "c-dir";
    app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x20u, 'D');
    app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x17u, 'I');
    app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x13u, 'R');
    app_default_test_integration_windows_windows31_checkpoint_submit_key(session, 0x1cu, VK_RETURN);
    if (app_default_test_integration_windows_windows31_checkpoint_wait_for_text(session, "file(s)", "File(s)",
            APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_DIRECTORY_TIMEOUT_MILLISECONDS) == LIB_NULL) goto fail;
    if (ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_COMMAND_TIMEOUT_MILLISECONDS) != LIB_STATUS_OK)
        goto fail;
    stage = "bda-hdd-count";
    if (x86_core_base_machine_debug_read_memory(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x0474u, hdd_bda,
            sizeof(hdd_bda)) != LIB_STATUS_OK) goto fail;
    hdd_count = hdd_bda[1];
    /* Stop can cold-reset Core and clear BDA; observe the paused guest first. */
    if (emulator_machine_shutdown(ini_session.emulator_machine) != LIB_STATUS_OK) goto fail;
    ibmpc_machine_test_runtime_support_session_stop(session);
    app_default_test_integration_windows_windows31_checkpoint_report_frame(session);
    if (c_present && hdd_count != 0u) {
        printf("NXVM:WINDOWS31:CHECKPOINT:OK result=c-drive-present "
            "observed_bda_hdd_count=%u\n", hdd_count);
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 0;
    }

fail:
    if (emulator_machine_state_get(ini_session.emulator_machine) == EMULATOR_MACHINE_RUNNING)
        (void)ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, APP_DEFAULT_TEST_INTEGRATION_WINDOWS_WINDOWS31_CHECKPOINT_COMMAND_TIMEOUT_MILLISECONDS);
    app_default_test_integration_windows_windows31_checkpoint_report(session, stage);
    if (session != LIB_NULL) ibmpc_machine_test_runtime_support_session_stop(session);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 1;
}
