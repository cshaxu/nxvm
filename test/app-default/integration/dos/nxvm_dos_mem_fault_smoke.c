#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "../../../ibmpc-machine/runtime/support/guest_input_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <ctype.h>
#include <stdio.h>

#include <windows.h>
#undef exception_code

#include "x86-core-base/processor_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "test/ibmpc-machine/runtime/support/nxvm_presentation_capture_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_BASE 0x000b8000u
#define APP_DEFAULT_TEST_INTEGRATION_DOS_TEXT_VIDEO_CELLS (80u * 25u)
#define APP_DEFAULT_TEST_INTEGRATION_DOS_DOS_PROMPT_TIMEOUT_MILLISECONDS 20000u
#define APP_DEFAULT_TEST_INTEGRATION_DOS_MEM_FAULT_TIMEOUT_MILLISECONDS 2000u

static lib_i32 app_default_test_integration_dos_dos_mem_fault_submit_key(ibmpc_machine_runtime_instance *session,
    lib_u16 scan_code, lib_u16 virtual_key)
{
    ibmpc_machine_test_runtime_support_guest_input_event event = { 0 };

    if (session == LIB_NULL) return 0;
    event.kind = IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_GUEST_INPUT_KEY;
    event.data.key.scan_code = scan_code;
    event.data.key.virtual_key = virtual_key;
    event.data.key.pressed = LIB_TRUE;
    return ibmpc_machine_test_runtime_support_submit_host_input(session, &event) == LIB_STATUS_OK;
}

static lib_i32 app_default_test_integration_dos_dos_mem_fault_has_prompt(const ibmpc_machine_runtime_instance *session)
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

static void app_default_test_integration_dos_dos_mem_fault_print(const x86_core_base_cpu_diagnostic *diagnostic)
{
    const x86_core_base_cpu_fault_snapshot *fault = &diagnostic->first_fault;
    lib_size index;

    printf("NXVM:FAULT CS:IP=%04X:%08X L%08X EX=%08X CODE=%08X BYTES=",
        fault->point.cs, fault->point.eip, fault->point.linear_pc,
        fault->exception_mask, fault->exception_code);
    for (index = 0u; index < fault->point.byte_count; ++index) {
        printf("%02X", fault->point.bytes[index]);
    }
    printf(" EAX=%08X EBX=%08X ECX=%08X EDX=%08X ESP=%08X EBP=%08X ESI=%08X EDI=%08X FLAGS=%08X WINDOW=%u\n",
        fault->eax, fault->ebx, fault->ecx, fault->edx, fault->esp, fault->ebp,
        fault->esi, fault->edi, fault->eflags, (lib_u32)diagnostic->recent_count);
}

lib_i32 main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    DWORD elapsed;
    DWORD result;
    const lib_u8 scan_codes[] = { 0x32u, 0x12u, 0x32u, 0x1cu };
    const lib_u8 virtual_keys[] = { 'M', 'E', 'M', VK_RETURN };
    x86_core_base_cpu_diagnostic diagnostic;
    const char *stage = "argument validation";
    lib_size index;

    if (argc != 3) goto fail;
    stage = "session creation";
    if (ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2], &ini_session) != LIB_STATUS_OK) {
        return 77;
    }
    session = ini_session.session;
    stage = "machine start";
    if (ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK) goto fail;
    stage = "DOS prompt";
    for (elapsed = 0u; elapsed < APP_DEFAULT_TEST_INTEGRATION_DOS_DOS_PROMPT_TIMEOUT_MILLISECONDS; elapsed += 10u) {
        if (app_default_test_integration_dos_dos_mem_fault_has_prompt(session)) break;
        Sleep(10u);
    }
    if (elapsed == APP_DEFAULT_TEST_INTEGRATION_DOS_DOS_PROMPT_TIMEOUT_MILLISECONDS) goto fail;
    stage = "MEM command completion";
    for (index = 0u; index < sizeof(scan_codes); ++index) {
        if (!app_default_test_integration_dos_dos_mem_fault_submit_key(session, scan_codes[index],
                virtual_keys[index])) goto fail;
    }
    Sleep(APP_DEFAULT_TEST_INTEGRATION_DOS_MEM_FAULT_TIMEOUT_MILLISECONDS);
    result = ibmpc_machine_test_runtime_support_session_running(session) ? WAIT_TIMEOUT :
        WAIT_OBJECT_0;
    stage = "FNINIT fault classification";
    if (result == WAIT_OBJECT_0) {
        if (x86_core_base_machine_get_cpu_diagnostic(ibmpc_machine_test_runtime_support_session_observe(session).core, &diagnostic) !=
            LIB_STATUS_OK) goto fail;
        if (diagnostic.first_fault.valid) {
            app_default_test_integration_dos_dos_mem_fault_print(&diagnostic);
            if ((((diagnostic.first_fault.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_UD)) != 0u) &&
                diagnostic.first_fault.point.byte_count >= 2u &&
                diagnostic.first_fault.point.bytes[0] == 0xdbu &&
                diagnostic.first_fault.point.bytes[1] == 0xe3u) goto fail;
        } else {
            printf("NXVM:DOS-MEM-NEXT:STOPPED\n");
        }
    } else {
        printf("NXVM:DOS-MEM-NEXT:RUNNING\n");
    }
    ibmpc_machine_test_runtime_support_session_stop(session);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    printf("NXVM:DOS-MEM-FNINIT-PASSED:OK\n");
    return 0;

fail:
    fprintf(stderr, "NXVM:DOS-MEM:FAIL stage=%s\n", stage);
    if (session != LIB_NULL && !ibmpc_machine_test_runtime_support_session_running(session) &&
        x86_core_base_machine_get_cpu_diagnostic(ibmpc_machine_test_runtime_support_session_observe(session).core, &diagnostic) ==
            LIB_STATUS_OK && diagnostic.first_fault.valid) {
        app_default_test_integration_dos_dos_mem_fault_print(&diagnostic);
    }
    if (session != LIB_NULL) ibmpc_machine_test_runtime_support_session_stop(session);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return 1;
}
