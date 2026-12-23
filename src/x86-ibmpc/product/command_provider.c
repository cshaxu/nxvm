#include "x86-ibmpc/product/command_provider_interface.h"
#include "lib/types/text_interface.h"
#include "x86-ibmpc/product/keyboard_interface.h"

static emulator_session_request x86_ibmpc_product_command_provider_close(void *context)
{
    (void)context;
    return EMULATOR_SESSION_REQUEST_PAUSE;
}

static lib_bool x86_ibmpc_product_command_provider_hotkey(void *opaque,
    emulator_session_machine_state state, const lib_u8 *identifier,
    emulator_session_command_result *out)
{
    emulator_product_monitor_provider *monitor = opaque;
    x86_ibmpc_product_command_context *command = monitor != LIB_NULL ? monitor->context : LIB_NULL;
    if (command == LIB_NULL || identifier == LIB_NULL) return LIB_FALSE;
    if (lib_text_compare((const char *)identifier, "pause-toggle") == 0) {
        emulator_session_request request;

        if (!emulator_session_request_pause_toggle(state, &request))
            request = EMULATOR_SESSION_REQUEST_PAUSE;
        return emulator_product_monitor_request_lifecycle(monitor,
            request == EMULATOR_SESSION_REQUEST_RESUME ?
                EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME :
                EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE, state, out);
    }
    for (lib_size index = 0u; index < command->extensions.hotkey_count; ++index) {
        const kvm_hotkey_registration *binding = &command->extensions.hotkeys[index].registration;

        if (binding->key != 0u &&
            lib_text_compare((const char *)identifier, (const char *)binding->identifier) == 0) {
            *out = (emulator_session_command_result){0};
            return command->extensions.submit_hotkey(command->extensions.context,
                command->machine, state, (const char *)identifier, out);
        }
    }
    return x86_ibmpc_product_keyboard_handle_hotkey(command->machine, state,
        identifier, out);
}

lib_status x86_ibmpc_product_command_provider_initialize(x86_ibmpc_product_command_context *command,
    emulator_machine *machine,
    const x86_ibmpc_product_command_extensions *extensions,
    emulator_session_command_provider *out_provider)
{
    if (command == LIB_NULL || machine == LIB_NULL || out_provider == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_provider = (emulator_session_command_provider){
        .context = &command->monitor,
        .open = emulator_product_monitor_provider_open,
        .reject_line = emulator_product_monitor_provider_reject_line,
        .submit_line = x86_ibmpc_product_command_provider_submit_line,
        .note_runtime = x86_ibmpc_product_command_provider_note_runtime,
        .handle_hotkey = x86_ibmpc_product_command_provider_hotkey,
        .handle_window_close = x86_ibmpc_product_command_provider_close
    };
    return x86_ibmpc_product_command_initialize(command, machine, extensions);
}
