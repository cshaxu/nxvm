#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/text_interface.h"
#include <ctype.h>
#include <stdio.h>

#include <windows.h>

#include "x86-core-base/machine/debug_interface.h"
#include "test/ibmpc-machine/runtime/support/nxvm_presentation_capture_interface.h"
#include "x86-core-base/machine/machine_interface.h"

#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_BASE 0x000b8000u
#define APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS (80u * 25u)
#define APP_DEFAULT_TEST_INTEGRATION_DOS_DOS_PROMPT_TIMEOUT_MILLISECONDS 5000u

static lib_i32 app_default_test_integration_dos_has_dos_prompt(const ibmpc_machine_runtime_instance *session);

static void app_default_test_integration_dos_dump_first_fault(x86_core_base_machine_context *machine)
{
    x86_core_base_cpu_diagnostic diagnostic;
    const x86_core_base_cpu_fault_snapshot *fault;
    lib_size index;

    if (x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) !=
        LIB_STATUS_OK || !diagnostic.first_fault.valid) return;
    fault = &diagnostic.first_fault;
    fprintf(stderr,
        "NXVM:BOOT-FAULT CS:IP=%04X:%08X BYTES=",
        fault->point.cs, fault->point.eip);
    for (index = 0u; index < fault->point.byte_count; ++index) {
        fprintf(stderr, "%02X", fault->point.bytes[index]);
    }
    fprintf(stderr, "%s", "\n");
}

lib_i32 main(lib_i32 argc, char **argv)
{
    DWORD elapsed;
    lib_i32 prompt_seen = 0;
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_instance *session;
    lib_i32 turbo = 0;

    if ((argc != 3 && argc != 4) || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    session = ini_session.session;
    turbo = argc == 4;
    if ((turbo && lib_text_compare(argv[3], "turbo")) ||
        (turbo && ibmpc_machine_runtime_set_speed(session, IBMPC_MACHINE_RUNTIME_SPEED_TURBO) != LIB_STATUS_OK)) {
        goto fail;
    }
    if (ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK) goto fail;

    for (elapsed = 0u; elapsed < APP_DEFAULT_TEST_INTEGRATION_DOS_DOS_PROMPT_TIMEOUT_MILLISECONDS; elapsed += 10u) {
        if (app_default_test_integration_dos_has_dos_prompt(session)) {
            prompt_seen = 1;
            break;
        }
        Sleep(10u);
    }
    if (ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 2000u) != LIB_STATUS_OK)
        goto fail;
    if (!prompt_seen) prompt_seen = app_default_test_integration_dos_has_dos_prompt(session);
    if (!prompt_seen) {
        app_default_test_integration_dos_dump_first_fault(ibmpc_machine_test_runtime_support_session_observe(session).core);
        fprintf(stderr, "%s", "NXVM:DOS-PROMPT:TIMEOUT\n");
        goto fail;
    }
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    puts(turbo ? "NXVM:DOS-PROMPT-TURBO:OK" : "NXVM:DOS-PROMPT:OK");
    return 0;

fail:
    if (session != LIB_NULL) app_default_test_integration_dos_dump_first_fault(ibmpc_machine_test_runtime_support_session_observe(session).core);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 1;
}
static lib_i32 app_default_test_integration_dos_has_dos_prompt(const ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_test_runtime_support_dos_text frame;
    lib_size cell;

    if (session == LIB_NULL) return 0;
    if (ibmpc_machine_test_runtime_support_machine_capture_dos_text(session, &frame) != LIB_STATUS_OK) return 0;
    for (cell = 0u; cell + 3u < APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS; ++cell) {
        const lib_u8 drive = frame.characters[cell];
        if (isalpha((lib_u8)drive) && frame.characters[cell + 1u] == ':' &&
            frame.characters[cell + 2u] == '\\' && frame.characters[cell + 3u] == '>') {
            return 1;
        }
    }
    return 0;
}
