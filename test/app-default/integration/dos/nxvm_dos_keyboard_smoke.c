#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "../../../ibmpc-machine/runtime/support/guest_input_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include <ctype.h>
#include <stdio.h>

#include <windows.h>
#undef exception_code

#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "test/ibmpc-machine/runtime/support/nxvm_presentation_capture_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_BASE 0x000b8000u
#define APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS (80u * 25u)

static lib_i32 app_default_test_integration_dos_dos_keyboard_submit_key(ibmpc_machine_runtime_instance *session,
    lib_u16 scan_code, lib_u16 virtual_key, lib_i32 pressed)
{
    ibmpc_machine_test_runtime_support_guest_input_event event = { 0 };
    lib_status status;

    if (session == LIB_NULL) return 0;
    event.kind = IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY;
    event.data.key.scan_code = scan_code;
    event.data.key.virtual_key = virtual_key;
    event.data.key.pressed = pressed != 0;
    status = ibmpc_machine_test_runtime_support_submit_host_input(session, &event);
    if (status != LIB_STATUS_OK) {
        printf("keyboard input rejected: scan=%04x key=%04x pressed=%u status=%u\n",
            scan_code, virtual_key, (unsigned)(pressed != 0), (unsigned)status);
    }
    return status == LIB_STATUS_OK;
}

static lib_i32 app_default_test_integration_dos_dos_keyboard_submit_return(ibmpc_machine_runtime_instance *session)
{
    if (!app_default_test_integration_dos_dos_keyboard_submit_key(session, 0x1cu, VK_RETURN, 1)) return 0;
    Sleep(25u);
    return app_default_test_integration_dos_dos_keyboard_submit_key(session, 0x1cu, VK_RETURN, 0);
}

static lib_i32 app_default_test_integration_dos_dos_keyboard_has_text(const ibmpc_machine_runtime_instance *session,
    const char *text)
{
    ibmpc_machine_test_runtime_support_dos_text frame;
    lib_size cell;
    lib_size character;
    lib_size length = lib_text_length(text);

    if (ibmpc_machine_test_runtime_support_machine_capture_dos_text(session, &frame) != LIB_STATUS_OK) return 0;
    for (cell = 0u; cell + length <= APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS; ++cell) {
        for (character = 0u; character < length; ++character) {
            if (frame.characters[cell + character] != (lib_u8)text[character]) break;
        }
        if (character == length) return 1;
    }
    return 0;
}

static lib_i32 app_default_test_integration_dos_dos_keyboard_has_prompt(const ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_test_runtime_support_dos_text frame;
    lib_size cell;

    if (ibmpc_machine_test_runtime_support_machine_capture_dos_text(session, &frame) != LIB_STATUS_OK) return 0;
    for (cell = 0u; cell + 3u < APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS; ++cell) {
        if (isalpha(frame.characters[cell]) &&
            frame.characters[cell + 1u] == ':' &&
            frame.characters[cell + 2u] == '\\' &&
            frame.characters[cell + 3u] == '>') return 1;
    }
    return 0;
}

static lib_i32 app_default_test_integration_dos_dos_keyboard_has_date_prompt(const ibmpc_machine_runtime_instance *session)
{
    return app_default_test_integration_dos_dos_keyboard_has_text(session, "Enter new date (mm-dd-yy):");
}

static lib_i32 app_default_test_integration_dos_dos_keyboard_has_time_prompt(const ibmpc_machine_runtime_instance *session)
{
    return app_default_test_integration_dos_dos_keyboard_has_text(session, "Enter new time:");
}

static lib_i32 app_default_test_integration_dos_dos_keyboard_has_edit_menu(const ibmpc_machine_runtime_instance *session)
{
    return app_default_test_integration_dos_dos_keyboard_has_text(session, "File  Edit  Search") &&
        app_default_test_integration_dos_dos_keyboard_has_text(session, "Options") &&
        app_default_test_integration_dos_dos_keyboard_has_text(session, "Help");
}

static lib_i32 app_default_test_integration_dos_dos_keyboard_verify_text_frame(ibmpc_machine_runtime_instance *session)
{
    ibmpc_hardware_chips_video_snapshot frame;
    lib_u8 text[APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS * 2u];
    lib_size cell;
    lib_size title_cell = APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS;

    if (session == LIB_NULL ||
        x86_core_base_machine_debug_read_memory(ibmpc_machine_test_runtime_support_session_observe(session).core, APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_BASE,
            text, sizeof(text)) != LIB_STATUS_OK) {
        printf("edit display: text memory unavailable\n");
        return 0;
    }
    /* Paused inspection compares frozen Core values. The published UI frame
     * may precede pause by one cadence; observers cannot enter its producer. */
    if (ibmpc_hardware_board_base_capture_display_snapshot(ibmpc_machine_test_runtime_support_session_observe(session).board, &frame) != LIB_STATUS_OK) {
        printf("edit display: paused frame unavailable\n");
        return 0;
    }
    if (frame.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT || frame.columns != 80u ||
        frame.rows != 25u) {
        printf("edit display: kind=%u columns=%u rows=%u\n", frame.kind,
            frame.columns, frame.rows);
        return 0;
    }
    for (cell = 0u; cell < APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS; ++cell) {
        if (frame.characters[cell] != text[cell * 2u] ||
            frame.attributes[cell] != text[cell * 2u + 1u]) {
            printf("edit display mismatch: cell=%u raw=%02x/%02x "
                "frame=%02x/%02x\n", (unsigned)cell, text[cell * 2u],
                text[cell * 2u + 1u], frame.characters[cell],
                frame.attributes[cell]);
            return 0;
        }
        if (cell + 8u <= APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS &&
            lib_memory_compare(&frame.characters[cell], "UNTITLED", 8u) == 0) {
            title_cell = cell;
        }
    }
    if (title_cell != APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS) {
        printf("NXVM:EDIT-ATTR title=%02x body=%02x\n",
            frame.attributes[title_cell], frame.attributes[80u]);
    }
    return 1;
}

static void app_default_test_integration_dos_dos_keyboard_report_failure(const ibmpc_machine_runtime_instance *session,
    const x86_core_base_cpu_state *state)
{
    ibmpc_machine_test_runtime_support_dos_text frame;
    lib_u16 head = 0u;
    lib_u16 tail = 0u;
    lib_u8 video_mode = 0u;
    lib_u8 scan_set = 0u;
    lib_u8 instructions[8] = { 0u };
    lib_size cell;
    lib_size index;

    if (session == LIB_NULL || state == LIB_NULL) return;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    (void)x86_core_base_machine_debug_read_memory(view.core, 0x041au,
        &head, sizeof(head));
    (void)x86_core_base_machine_debug_read_memory(view.core, 0x041cu,
        &tail, sizeof(tail));
    (void)x86_core_base_machine_debug_read_memory(view.core, 0x0449u,
        &video_mode, sizeof(video_mode));
    (void)x86_core_base_machine_debug_read_memory(view.core,
        state->cs_base + state->eip, instructions, sizeof(instructions));
    (void)ibmpc_hardware_board_base_keyboard_get_native_scan_set(view.board,
        &scan_set);
    printf("keyboard smoke timed out: BDA head=%04x tail=%04x\n", head, tail);
    if (ibmpc_machine_test_runtime_support_machine_capture_dos_text(session, &frame) == LIB_STATUS_OK) {
        for (cell = 0u; cell < 25u; ++cell) {
            for (index = 0u; index < 80u; ++index) {
                lib_u8 character = frame.characters[cell * 80u + index];
                printf("%c", character == 0u ? ' ' : character);
            }
            printf("\n");
        }
    } else {
        printf("keyboard display unavailable\n");
    }
    printf("edit state: mode=%02x BDA head=%04x tail=%04x halt=%u bytes="
        "%02x %02x %02x %02x %02x %02x %02x %02x\n", video_mode, head, tail,
        state->halted, instructions[0], instructions[1], instructions[2],
        instructions[3], instructions[4], instructions[5], instructions[6],
        instructions[7]);
    printf("keyboard controller: scan_set=%u\n", scan_set);
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    DWORD elapsed;
    const lib_u8 scan_codes[] = { 0x12u, 0x20u, 0x17u, 0x14u, 0x1cu };
    const lib_u8 virtual_keys[] = { 'E', 'D', 'I', 'T', VK_RETURN };
    lib_size index;
    DWORD prompt_timeout = argc == 4 ? 20000u : 3000u;
    DWORD edit_timeout = argc == 4 ? 20000u : 5000u;
    lib_i32 display_ok = 0;
    const char *stage = "start";

    if ((argc != 3 && argc != 4) || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK) goto fail;
    stage = "prompt";
    for (elapsed = 0u; elapsed < prompt_timeout; elapsed += 10u) {
        if (app_default_test_integration_dos_dos_keyboard_has_prompt(session) ||
            app_default_test_integration_dos_dos_keyboard_has_date_prompt(session)) break;
        Sleep(10u);
    }
    if (elapsed == prompt_timeout) {
        x86_core_base_cpu_state state;

        if (ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 500u) == LIB_STATUS_OK &&
            x86_core_base_machine_debug_read_cpu(ibmpc_machine_test_runtime_support_session_observe(session).core, &state) ==
                LIB_STATUS_OK) {
            printf("prompt pause: %04x:%08x flags=%08x\n", state.cs,
                state.eip, state.eflags);
            app_default_test_integration_dos_dos_keyboard_report_failure(session, &state);
        }
        goto fail;
    }
    if (app_default_test_integration_dos_dos_keyboard_has_date_prompt(session)) {
        stage = "date-input";
        if (!app_default_test_integration_dos_dos_keyboard_submit_return(session)) goto fail;
        for (elapsed = 0u; elapsed < prompt_timeout; elapsed += 10u) {
            if (app_default_test_integration_dos_dos_keyboard_has_time_prompt(session)) break;
            Sleep(10u);
        }
        stage = "time-input";
        if (elapsed == prompt_timeout || !app_default_test_integration_dos_dos_keyboard_submit_return(session)) goto fail;
        for (elapsed = 0u; elapsed < prompt_timeout; elapsed += 10u) {
            if (app_default_test_integration_dos_dos_keyboard_has_prompt(session)) break;
            Sleep(10u);
        }
        if (elapsed == prompt_timeout) {
            x86_core_base_cpu_state state;

            if (ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 500u) == LIB_STATUS_OK &&
                x86_core_base_machine_debug_read_cpu(ibmpc_machine_test_runtime_support_session_observe(session).core, &state) ==
                    LIB_STATUS_OK) {
                printf("date input pause: %04x:%08x flags=%08x\n", state.cs,
                    state.eip, state.eflags);
                app_default_test_integration_dos_dos_keyboard_report_failure(session, &state);
            }
            goto fail;
        }
    }
    stage = "command-input";
    for (index = 0u; index < sizeof(scan_codes); ++index) {
        if (!app_default_test_integration_dos_dos_keyboard_submit_key(session, scan_codes[index],
                virtual_keys[index], 1)) goto fail;
        Sleep(25u);
        if (!app_default_test_integration_dos_dos_keyboard_submit_key(session, scan_codes[index],
                virtual_keys[index], 0)) goto fail;
        Sleep(25u);
    }
    for (elapsed = 0u; elapsed < edit_timeout; elapsed += 10u) {
        if (app_default_test_integration_dos_dos_keyboard_has_edit_menu(session)) break;
        Sleep(10u);
    }
    if (elapsed == edit_timeout) {
        ibmpc_machine_runtime_information outcome;
        x86_core_base_cpu_state state;

        if (ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 500u) == LIB_STATUS_OK &&
            x86_core_base_machine_debug_read_cpu(ibmpc_machine_test_runtime_support_session_observe(session).core, &state) ==
                LIB_STATUS_OK) {
            printf("edit pause: %04x:%08x flags=%08x\n", state.cs,
                state.eip, state.eflags);
            app_default_test_integration_dos_dos_keyboard_report_failure(session, &state);
        }

        if (ibmpc_machine_runtime_get_information(session, &outcome) == LIB_STATUS_OK &&
            outcome.fault_valid) {
            printf("edit fault: detail=%08x pc=%08x mask=%08x code=%08x\n",
                outcome.fault_detail, outcome.fault_linear_pc,
                outcome.fault_exception_mask,
                outcome.fault_exception_code);
        } else {
            printf("edit run state: %s\n",
                emulator_machine_state_get(ini_session.emulator_machine) == EMULATOR_MACHINE_RUNNING ?
                    "running" : "stopped");
        }
    }
    if (elapsed != edit_timeout) {
        if (ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 500u) == LIB_STATUS_OK) {
            display_ok = app_default_test_integration_dos_dos_keyboard_verify_text_frame(session);
        } else {
            printf("edit display: pause unavailable\n");
        }
    }
    ibmpc_machine_test_runtime_support_session_stop(session);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    if (elapsed == edit_timeout || !display_ok) return 1;
    printf("NXVM:EDIT:DOS:OK\n");
    return 0;

fail:
    printf("keyboard smoke failed: stage=%s active=%u state=%u\n", stage,
        session == LIB_NULL ? 0u : (unsigned)ibmpc_machine_test_runtime_support_session_active(session),
        ini_session.emulator_machine == LIB_NULL ? 0u :
        (unsigned)emulator_machine_state_get(ini_session.emulator_machine));
    if (session != LIB_NULL) ibmpc_machine_test_runtime_support_session_stop(session);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 1;
}
