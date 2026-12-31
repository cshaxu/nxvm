#include "x86-debug/product/protocol_interface.h"
#include "emulator/machine/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "lib/base/sync_interface.h"
#include "app-default/product_binding_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"
#include "test/ibmpc-machine/runtime/support/nxvm_presentation_capture_interface.h"

static lib_bool app_default_test_integration_dos_wait_for_prompt(ibmpc_machine_test_backend_setup_ini_session *session, lib_bool echo)
{
    ibmpc_machine_test_runtime_support_dos_text frame;
    for (lib_u32 elapsed = 0u; elapsed < 10000u; elapsed += 10u) {
        if (ibmpc_machine_test_runtime_support_machine_capture_dos_text(session->session, &frame) == LIB_STATUS_OK) {
            for (lib_size index = 0u; index + 4u < 80u * 25u; ++index) {
                if (frame.characters[index] == 'A' && frame.characters[index + 1u] == ':' &&
                    frame.characters[index + 2u] == '\\' && frame.characters[index + 3u] == '>' &&
                    (echo ? (frame.characters[index + 4u] == 'x' || frame.characters[index + 4u] == 'X') :
                        (frame.characters[index + 4u] == 0u || frame.characters[index + 4u] == ' ')))
                    return LIB_TRUE;
            }
        }
        lib_base_sync_sleep_milliseconds(10u);
    }
    return LIB_FALSE;
}

static lib_bool app_default_test_integration_dos_rejects(const ibmpc_machine_backend_request *request,
    const ibmpc_machine_backend_execution *execution)
{
    ibmpc_machine_backend_machine_binding binding = vm_app_machine;
    ibmpc_machine_backend_machine candidate;
    binding.execution = execution;
    lib_status status = ibmpc_machine_backend_compose_machine(&binding, request, &candidate);
    if (status == LIB_STATUS_OK)
        candidate.composition.destroy(candidate.composition.machine);
    return status == LIB_STATUS_UNSUPPORTED && candidate.composition.machine == LIB_NULL;
}

static lib_bool app_default_test_integration_dos_verify_execution(ibmpc_machine_test_backend_setup_ini_session *session)
{
    const ibmpc_machine_backend_execution service = {
        .machine_name = "default-pc-at", .cpu = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu = X86_CORE_BASE_FPU_PROFILE_NONE, .service_rate = 8000000u,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE
    };
    ibmpc_machine_runtime_information info;
    if (ibmpc_machine_runtime_get_information(session->session, &info) != LIB_STATUS_OK ||
        info.cpu_profile != service.cpu || info.configured_fpu != service.fpu ||
        info.host_service != (vm_app_machine.execution->service_rate != 0u) ||
        !app_default_test_integration_dos_rejects(&session->request, info.host_service ? LIB_NULL : &service))
        return LIB_FALSE;
    if (info.host_service) {
        const x86_debug_request trace = {
            .operation = X86_DEBUG_SET_EXECUTION_PLAN,
            .execution_kind = X86_DEBUG_EXECUTION_TRACE, .instruction_count = 1u
        };
        x86_debug_response response;
        lib_size bytes = 1u;
        emulator_machine_driver driver;

        if (ibmpc_machine_runtime_describe_emulator_driver(session->session, &driver) != LIB_STATUS_OK ||
            driver.execute_debug(driver.context, &trace, sizeof(trace),
                &response, sizeof(response), &bytes) != LIB_STATUS_UNSUPPORTED || bytes != 0u)
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

int main(lib_i32 argc, char **argv)
{
    ibmpc_machine_test_backend_setup_ini_session ini_session;

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    if (!app_default_test_integration_dos_verify_execution(&ini_session) ||
        ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_setup_ini_session_wait_for_state(&ini_session,
            EMULATOR_MACHINE_RUNNING, 2000u) == 0 || !app_default_test_integration_dos_wait_for_prompt(&ini_session, LIB_FALSE)) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    kvm_types_input_event key = {.type = KVM_TYPES_EVENT_KEY};
    key.data.key.scan_code = 0x2du;
    key.data.key.key = 'X';
    key.data.key.pressed = LIB_TRUE;
    if (emulator_machine_enqueue_input(ini_session.emulator_machine, &key) != LIB_STATUS_OK ||
        !app_default_test_integration_dos_wait_for_prompt(&ini_session, LIB_TRUE)) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    key.data.key.pressed = LIB_FALSE;
    if (emulator_machine_enqueue_input(ini_session.emulator_machine, &key) != LIB_STATUS_OK) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    puts("NXVM:DOS:A-PROMPT:ECHO:OK");
    if (ibmpc_machine_test_backend_setup_ini_session_pause(&ini_session, 2000u) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_setup_ini_session_reset(&ini_session, 2000u) != LIB_STATUS_OK) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    {
        ibmpc_hardware_test_adapter_guest_display_frame frame;
        lib_status s = ibmpc_machine_test_runtime_support_machine_capture_presentation(ini_session.session, &frame);
        if (s == LIB_STATUS_OK && frame.kind == IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_TEXT &&
            frame.columns == 1u && frame.rows == 1u && frame.text_cell_height == 1u) {
            ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
            return 1;
        }
    }
    if (ibmpc_machine_test_backend_setup_ini_session_resume(&ini_session) != LIB_STATUS_OK ||
        ibmpc_machine_test_backend_setup_ini_session_wait_for_state(&ini_session,
            EMULATOR_MACHINE_RUNNING, 2000u) == 0 || !app_default_test_integration_dos_wait_for_prompt(&ini_session, LIB_FALSE)) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    if (!emulator_machine_stop(ini_session.emulator_machine) ||
        ibmpc_machine_test_backend_setup_ini_session_wait_for_state(&ini_session,
            EMULATOR_MACHINE_STOPPED, 2000u) == 0 ||
        ibmpc_machine_test_backend_setup_ini_session_start(&ini_session) != LIB_STATUS_OK ||
        !app_default_test_integration_dos_wait_for_prompt(&ini_session, LIB_FALSE)) {
        ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
        return 1;
    }
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    puts("NXVM:CONTEXT-LIFECYCLE:OK");
    return 0;
}
