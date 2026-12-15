#include "lib/types/types_interface.h"
#include <stdio.h>

#include "lib/base/sync_interface.h"
#include "app-nxvm/product_binding_interface.h"
#include "x86-nxvm/machine/debug_adapter.h"
#include "test/x86-nxvm/setup/session_ini.h"
#include "test/x86-nxvm/machine/support/nxvm_presentation_capture.h"

static lib_bool wait_for_prompt(integration_ini_session *session, lib_bool echo)
{
    x86_nxvm_test_guest_display_frame frame;
    for (lib_u32 elapsed = 0u; elapsed < 10000u; elapsed += 10u) {
        if (test_nxvm_machine_capture_presentation(session->session, &frame) == LIB_STATUS_OK) {
            for (lib_size index = 0u; index + 4u < 80u * 25u; ++index) {
                if (frame.characters[index] == 'A' && frame.characters[index + 1u] == ':' &&
                    frame.characters[index + 2u] == '\\' && frame.characters[index + 3u] == '>' &&
                    (!echo || frame.characters[index + 4u] == 'x' ||
                     frame.characters[index + 4u] == 'X'))
                    return LIB_TRUE;
            }
        }
        base_sync_sleep_milliseconds(10u);
    }
    return LIB_FALSE;
}

static lib_bool rejects(const x86_nxvm_product_request *request,
    const x86_nxvm_product_execution *execution)
{
    x86_nxvm_product_machine_binding binding = vm_app_machine;
    x86_nxvm_product_machine candidate;
    binding.execution = execution;
    lib_status status = x86_nxvm_product_compose_machine(&binding, request, &candidate);
    if (status == LIB_STATUS_OK)
        candidate.composition.destroy(candidate.composition.machine);
    return status == LIB_STATUS_UNSUPPORTED && candidate.composition.machine == LIB_NULL;
}

static lib_bool verify_execution(integration_ini_session *session)
{
    x86_nxvm_product_execution service = {
        .machine_name = "default-pc-at", .cpu = X86_CORE_CPU_PROFILE_80386,
        .fpu = X86_FPU_PROFILE_NONE, .service_rate = 8000000u,
        .required_capabilities = X86_CORE_MACHINE_CAP_HOST_SERVICE
    };
    x86_nxvm_machine_information info;
    if (x86_nxvm_machine_get_information(session->session, &info) != LIB_STATUS_OK ||
        info.cpu_profile != service.cpu || info.configured_fpu != service.fpu ||
        info.host_service != (vm_app_machine.execution->service_rate != 0u) ||
        !rejects(&session->request, info.host_service ? LIB_NULL : &service))
        return LIB_FALSE;
    service.required_capabilities |= X86_CORE_MACHINE_CAP_INSTRUCTION_BUDGET;
    if (!rejects(&session->request, &service)) return LIB_FALSE;
    service.required_capabilities = X86_CORE_MACHINE_CAP_HOST_SERVICE;
    service.machine_name = "other";
    if (!rejects(&session->request, &service)) return LIB_FALSE;
    if (info.host_service) {
        const x86_debug_request trace = {
            .operation = X86_DEBUG_SET_EXECUTION_PLAN,
            .execution_kind = X86_DEBUG_EXECUTION_TRACE, .instruction_count = 1u
        };
        x86_debug_response response;
        lib_size bytes = 1u;
        if (x86_nxvm_machine_debug_execute(session->session, &trace, sizeof(trace),
                &response, sizeof(response), &bytes) != LIB_STATUS_UNSUPPORTED || bytes != 0u)
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

int main(lib_i32 argc, char **argv)
{
    integration_ini_session ini_session;

    if (argc != 3 || integration_ini_session_open(argv[1], argv[2],
            &ini_session) != LIB_STATUS_OK) return 77;
    if (!verify_execution(&ini_session) ||
        integration_ini_session_start(&ini_session) != LIB_STATUS_OK ||
        integration_ini_session_wait_for_state(&ini_session,
            EMULATOR_MACHINE_RUNNING, 2000u) == 0 || !wait_for_prompt(&ini_session, LIB_FALSE)) {
        integration_ini_session_close(&ini_session);
        return 1;
    }
    kvm_input_event key = {.type = KVM_EVENT_KEY};
    key.data.key.scan_code = 0x2du;
    key.data.key.key = 'X';
    key.data.key.pressed = LIB_TRUE;
    if (emulator_machine_enqueue_input(ini_session.emulator_machine, &key) != LIB_STATUS_OK ||
        !wait_for_prompt(&ini_session, LIB_TRUE)) {
        integration_ini_session_close(&ini_session);
        return 1;
    }
    key.data.key.pressed = LIB_FALSE;
    if (emulator_machine_enqueue_input(ini_session.emulator_machine, &key) != LIB_STATUS_OK) {
        integration_ini_session_close(&ini_session);
        return 1;
    }
    puts("NXVM:DOS:A-PROMPT:ECHO:OK");
    base_sync_sleep_milliseconds(5000u);
    if (integration_ini_session_pause(&ini_session, 2000u) != LIB_STATUS_OK ||
        integration_ini_session_reset(&ini_session, 2000u) != LIB_STATUS_OK) {
        integration_ini_session_close(&ini_session);
        return 1;
    }
    {
        x86_nxvm_test_guest_display_frame frame;
        lib_status s = test_nxvm_machine_capture_presentation(ini_session.session, &frame);
        if (s == LIB_STATUS_OK && frame.kind == X86_NXVM_TEST_GUEST_DISPLAY_KIND_TEXT &&
            frame.columns == 1u && frame.rows == 1u && frame.text_cell_height == 1u) {
            integration_ini_session_close(&ini_session);
            return 1;
        }
    }
    if (integration_ini_session_resume(&ini_session, 2000u) != LIB_STATUS_OK ||
        integration_ini_session_wait_for_state(&ini_session,
            EMULATOR_MACHINE_RUNNING, 2000u) == 0 || !wait_for_prompt(&ini_session, LIB_FALSE)) {
        integration_ini_session_close(&ini_session);
        return 1;
    }
    base_sync_sleep_milliseconds(5000u);
    if (!emulator_machine_stop(ini_session.emulator_machine) ||
        integration_ini_session_wait_for_state(&ini_session,
            EMULATOR_MACHINE_STOPPED, 2000u) == 0 ||
        integration_ini_session_start(&ini_session) != LIB_STATUS_OK ||
        !wait_for_prompt(&ini_session, LIB_FALSE)) {
        integration_ini_session_close(&ini_session);
        return 1;
    }
    integration_ini_session_close(&ini_session);
    puts("NXVM:CONTEXT-LIFECYCLE:OK");
    return 0;
}
