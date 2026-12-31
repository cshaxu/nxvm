#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "../../../ibmpc-machine/runtime/support/guest_input_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "../../../ibmpc-hardware/board-base/support/controller_fixture_interface.h"
#include "lib/types/text_interface.h"
#include <stdio.h>

#include <windows.h>
#undef exception_code

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "test/ibmpc-machine/runtime/support/nxvm_presentation_capture_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_TEXT_CELLS (80u * 25u)
#define APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_BOOT_TIMEOUT_MILLISECONDS 60000u
#define APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_SETUP_TIMEOUT_MILLISECONDS 20000u
#define APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_FAULT_OBSERVATION_MILLISECONDS 60000u
#define APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_POST_COPY_TIMEOUT_MILLISECONDS 720000u

static lib_i32 app_default_test_diagnostic_windows_windows31_setup_submit_input(ibmpc_machine_runtime_instance *session,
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

static lib_i32 app_default_test_diagnostic_windows_windows31_setup_has_text(const ibmpc_machine_runtime_instance *session, const char *text)
{
    ibmpc_hardware_test_adapter_guest_display_frame frame;
    lib_size cell;
    lib_size character;
    lib_size length = lib_text_length(text);

    if (session == LIB_NULL || text == LIB_NULL || length == 0u ||
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK) return 0;
    for (cell = 0u; cell + length <= APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_TEXT_CELLS; ++cell) {
        for (character = 0u; character < length; ++character) {
            if (frame.characters[cell + character] != (lib_u8)text[character]) break;
        }
        if (character == length) return 1;
    }
    return 0;
}

static lib_i32 app_default_test_diagnostic_windows_windows31_setup_has_prompt(const ibmpc_machine_runtime_instance *session)
{
    ibmpc_hardware_test_adapter_guest_display_frame frame;
    lib_size cell;

    if (session == LIB_NULL || ibmpc_machine_test_runtime_support_machine_capture_presentation(session,
            &frame) != LIB_STATUS_OK) return 0;
    for (cell = 0u; cell + 1u < APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_TEXT_CELLS; ++cell) {
        if (frame.characters[cell] == 'C' && frame.characters[cell + 1u] == '>') {
            return 1;
        }
        if (cell + 3u < APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_TEXT_CELLS && frame.characters[cell] == 'C' &&
            frame.characters[cell + 1u] == ':' && frame.characters[cell + 2u] == '\\' &&
            frame.characters[cell + 3u] == '>') {
            return 1;
        }
    }
    return 0;
}

static lib_i32 app_default_test_diagnostic_windows_windows31_setup_wait_for(const ibmpc_machine_runtime_instance *session, const char *text,
    DWORD timeout)
{
    DWORD elapsed;

    for (elapsed = 0u; elapsed < timeout; elapsed += 10u) {
        if ((text == LIB_NULL && app_default_test_diagnostic_windows_windows31_setup_has_prompt(session)) ||
            (text != LIB_NULL && app_default_test_diagnostic_windows_windows31_setup_has_text(session, text))) return 1;
        if (elapsed >= 500u && !ibmpc_machine_test_runtime_support_session_running(session)) {
            return 0;
        }
        Sleep(10u);
    }
    return 0;
}

static lib_i32 app_default_test_diagnostic_windows_windows31_setup_submit_return(ibmpc_machine_runtime_instance *session)
{
    if (!app_default_test_diagnostic_windows_windows31_setup_submit_input(session, 0x1cu, VK_RETURN, 1)) return 0;
    Sleep(25u);
    return app_default_test_diagnostic_windows_windows31_setup_submit_input(session, 0x1cu, VK_RETURN, 0);
}

static lib_i32 app_default_test_diagnostic_windows_windows31_setup_type_setup(ibmpc_machine_runtime_instance *session)
{
    static const lib_u8 scan_codes[] = {
        0x2bu, 0x12u, 0x11u, 0x17u, 0x31u, 0x04u, 0x02u, 0x2bu, 0x1fu,
        0x12u, 0x14u, 0x16u, 0x19u, 0x34u, 0x12u, 0x2du, 0x12u, 0x1cu
    };
    static const lib_u8 virtual_keys[] = {
        VK_OEM_5, 'E', 'W', 'I', 'N', '3', '1', VK_OEM_5, 'S', 'E', 'T',
        'U', 'P', VK_OEM_PERIOD, 'E', 'X', 'E', VK_RETURN
    };
    lib_size index;

    if (session == LIB_NULL) return 0;
    for (index = 0u; index < sizeof(scan_codes); ++index) {
        if (!app_default_test_diagnostic_windows_windows31_setup_submit_input(session, scan_codes[index], virtual_keys[index], 1)) {
            return 0;
        }
        Sleep(25u);
        if (!app_default_test_diagnostic_windows_windows31_setup_submit_input(session, scan_codes[index], virtual_keys[index], 0)) {
            return 0;
        }
        Sleep(25u);
    }
    return 1;
}

static lib_i32 app_default_test_diagnostic_windows_windows31_setup_type_windows(ibmpc_machine_runtime_instance *session)
{
    static const lib_u8 scan_codes[] = {
        0x11u, 0x17u, 0x31u, 0x20u, 0x18u, 0x11u, 0x1fu, 0x1cu
    };
    static const lib_u8 virtual_keys[] = {
        'W', 'I', 'N', 'D', 'O', 'W', 'S', VK_RETURN
    };
    lib_size index;

    if (session == LIB_NULL) return 0;
    for (index = 0u; index < sizeof(scan_codes); ++index) {
        if (!app_default_test_diagnostic_windows_windows31_setup_submit_input(session, scan_codes[index], virtual_keys[index], 1)) {
            return 0;
        }
        Sleep(25u);
        if (!app_default_test_diagnostic_windows_windows31_setup_submit_input(session, scan_codes[index], virtual_keys[index], 0)) {
            return 0;
        }
        Sleep(25u);
    }
    return 1;
}

static void app_default_test_diagnostic_windows_windows31_setup_print_frame(const ibmpc_machine_runtime_instance *session)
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

static void app_default_test_diagnostic_windows_windows31_setup_report_fault(ibmpc_machine_test_backend_setup_ini_session *ini_session, const char *stage)
{
    ibmpc_machine_runtime_instance *session = ini_session->session;
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot cpu;
    lib_size index;
    lib_bool was_running;

    if (session == LIB_NULL) return;
    was_running = ibmpc_machine_test_runtime_support_session_running(session);
    if (emulator_machine_state_get(ini_session->emulator_machine) == EMULATOR_MACHINE_RUNNING &&
        ibmpc_machine_test_backend_setup_ini_session_pause(ini_session, 5000u) != LIB_STATUS_OK) return;
    if (emulator_machine_shutdown(ini_session->emulator_machine) != LIB_STATUS_OK) return;
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    (void)x86_core_base_machine_get_cpu_diagnostic(view.core, &diagnostic);
    printf("NXVM:WINDOWS31:SETUP:CHECKPOINT stage=%s running=%d "
        "ata_commands=%u last_command=%02X\n", stage,
        was_running,
        ibmpc_hardware_test_board_base_support_hdc_observe(view.board).command_count,
        ibmpc_hardware_test_board_base_support_hdc_observe(view.board).last_command);
    if (diagnostic.first_fault.valid) {
        const x86_core_base_cpu_fault_snapshot *fault = &diagnostic.first_fault;

        printf("NXVM:WINDOWS31:FAULT mask=%08X code=%08X "
            "cs=%04X ip=%08X linear=%08X opcode=", fault->exception_mask,
            fault->exception_code, fault->point.cs, fault->point.eip,
            fault->point.linear_pc);
        for (index = 0u; index < fault->point.byte_count; ++index) {
            printf("%02X", fault->point.bytes[index]);
        }
        printf(" eax=%08X ebx=%08X ecx=%08X edx=%08X esp=%08X ebp=%08X "
            "esi=%08X edi=%08X flags=%08X\n",
            fault->eax, fault->ebx, fault->ecx, fault->edx, fault->esp,
            fault->ebp, fault->esi, fault->edi, fault->eflags);
        for (index = 0u; index < diagnostic.recent_count; ++index) {
            const x86_core_base_cpu_execution_point *point =
                &diagnostic.recent[index];

            printf("NXVM:WINDOWS31:RECENT cs=%04X ip=%08X "
                "linear=%08X opcode=%02X%02X%02X\n", point->cs, point->eip,
                point->linear_pc, point->bytes[0], point->bytes[1],
                point->bytes[2]);
        }
    }
    if (x86_core_base_machine_debug_capture_cpu_snapshot(view.core,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) ==
            LIB_STATUS_OK) {
        printf("NXVM:WINDOWS31:CPU cr0=%08X cr2=%08X cr3=%08X "
            "gdtr=%08X/%04X idtr=%08X/%04X cs=%04X:%08X/%08X ds=%04X:%08X/%08X "
            "ss=%04X:%08X/%08X\n", cpu.cr0, cpu.cr2, cpu.cr3,
            cpu.gdtr.base, cpu.gdtr.limit, cpu.idtr.base,
            cpu.idtr.limit, cpu.cs.selector, cpu.cs.base,
            cpu.cs.limit, cpu.ds.selector, cpu.ds.base,
            cpu.ds.limit, cpu.ss.selector, cpu.ss.base,
            cpu.ss.limit);
    }
    app_default_test_diagnostic_windows_windows31_setup_print_frame(session);
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    const char *stage = "create";
    lib_i32 observed_setup_inf = 0;
    lib_i32 passed = 0;
    lib_i32 advance_steps = argc == 4 ? argv[3][0] - '0' : 0;
    lib_i32 date_prompt = 0;
    DWORD elapsed;

    if ((argc != 3 && argc != 4) || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    if (session == LIB_NULL) goto fail;
    if (ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK) goto fail;
    stage = "boot";
    for (elapsed = 0u; elapsed < APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_BOOT_TIMEOUT_MILLISECONDS; elapsed += 10u) {
        date_prompt = app_default_test_diagnostic_windows_windows31_setup_has_text(session, "Enter new date");
        if (date_prompt || app_default_test_diagnostic_windows_windows31_setup_has_prompt(session)) break;
        if (elapsed >= 500u && !ibmpc_machine_test_runtime_support_session_running(session)) {
            goto fail;
        }
        Sleep(10u);
    }
    if (elapsed == APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_BOOT_TIMEOUT_MILLISECONDS) goto fail;
    if (date_prompt) {
        stage = "date";
        if (!app_default_test_diagnostic_windows_windows31_setup_submit_return(session)) goto fail;
        stage = "time";
        if (!app_default_test_diagnostic_windows_windows31_setup_wait_for(session, "Enter new time", APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_BOOT_TIMEOUT_MILLISECONDS) ||
            !app_default_test_diagnostic_windows_windows31_setup_submit_return(session)) goto fail;
    }
    stage = "prompt";
    if (!app_default_test_diagnostic_windows_windows31_setup_wait_for(session, LIB_NULL, APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_BOOT_TIMEOUT_MILLISECONDS)) goto fail;
    stage = "setup-command";
    if (!app_default_test_diagnostic_windows_windows31_setup_type_setup(session)) goto fail;
    stage = "setup-result";
    observed_setup_inf = app_default_test_diagnostic_windows_windows31_setup_wait_for(session, "Reading SETUP.INF...",
        APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_SETUP_TIMEOUT_MILLISECONDS);
    if (observed_setup_inf) {
        Sleep(APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_FAULT_OBSERVATION_MILLISECONDS);
        if (!ibmpc_machine_test_runtime_support_session_running(session)) {
            app_default_test_diagnostic_windows_windows31_setup_report_fault(&ini_session, "setup-inf-fault");
            goto done;
        }
        if (app_default_test_diagnostic_windows_windows31_setup_has_text(session, "Welcome to Setup.")) {
            stage = "welcome";
            if (advance_steps != 0) {
                if (!app_default_test_diagnostic_windows_windows31_setup_submit_return(session)) goto fail;
                Sleep(3000u);
                if (advance_steps >= 2) {
                    if (!app_default_test_diagnostic_windows_windows31_setup_submit_return(session)) goto fail;
                    Sleep(3000u);
                }
                if (advance_steps >= 3) {
                    if (!app_default_test_diagnostic_windows_windows31_setup_type_windows(session)) goto fail;
                    if (advance_steps == 3) Sleep(30000u);
                    if (advance_steps >= 4) {
                        stage = "post-copy";
                        for (elapsed = 0u;
                                elapsed < APP_DEFAULT_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_SETUP_POST_COPY_TIMEOUT_MILLISECONDS;
                                elapsed += 100u) {
                            if (!ibmpc_machine_test_runtime_support_session_running(session)) break;
                            Sleep(100u);
                        }
                    }
                }
                app_default_test_diagnostic_windows_windows31_setup_report_fault(&ini_session, "after-welcome-enter");
                goto done;
            }
            passed = 1;
            printf("NXVM:WINDOWS31:SETUP:OK result=welcome\n");
            app_default_test_diagnostic_windows_windows31_setup_print_frame(session);
            goto done;
        }
        app_default_test_diagnostic_windows_windows31_setup_report_fault(&ini_session, "setup-inf-running");
    } else {
        app_default_test_diagnostic_windows_windows31_setup_report_fault(&ini_session, stage);
    }

done:
    if (session != LIB_NULL) ibmpc_machine_test_runtime_support_session_stop(session);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return passed ? 0 : 1;

fail:
    app_default_test_diagnostic_windows_windows31_setup_report_fault(&ini_session, stage);
    goto done;
}
