#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"
#include "emulator/product/monitor_interface.h"
#include "emulator/ui/ui_interface.h"
#include "x86-ibmpc/product/command_interface.h"

_Static_assert(EMULATOR_SESSION_PROMPT_CAPACITY >= X86_DEBUG_PROMPT_CAPACITY,
               "Session prompt must hold debugger continuation prompts");

static void x86_ibmpc_product_command_set_prompt(const x86_ibmpc_product_command_context *command,
                                   emulator_session_command_result *out)
{
    (void)lib_c_snprintf(out->prompt, sizeof(out->prompt), "%s",
        command->debug_active ? command->debug_prompt :
            EMULATOR_SESSION_MONITOR_PROMPT);
}

static void x86_ibmpc_product_command_message(emulator_session_command_result *out,
    const char *text)
{
    (void)lib_c_snprintf(out->text, sizeof(out->text), "%s\r\n", text);
    out->arm_prompt = LIB_TRUE;
}

static lib_bool x86_ibmpc_product_command_submit_extension(void *opaque,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out)
{
    x86_ibmpc_product_command_context *command = opaque;

    return command->extensions.submit != LIB_NULL &&
        command->extensions.submit(command->extensions.context, command->machine,
            state, name, arguments, out);
}

static lib_bool x86_ibmpc_product_command_submit_fixed(void *opaque,
    emulator_product_monitor_command fixed_command,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out)
{
    x86_ibmpc_product_command_context *command = opaque;

    if (fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_SAVE ||
        fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_LOAD)
        return command->extensions.submit_snapshot != LIB_NULL &&
            command->extensions.submit_snapshot(command->extensions.context,
            command->machine, fixed_command, state, arguments, out);
    if (fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_DEBUG) {
        if (x86_debug_open(command->debug, command->machine) != LIB_STATUS_OK) {
            x86_ibmpc_product_command_message(out, "Cannot open debugger.");
            return LIB_TRUE;
        }
        command->debug_active = LIB_TRUE;
        (void)lib_c_snprintf(command->debug_prompt, sizeof(command->debug_prompt), "-");
        out->arm_prompt = LIB_TRUE;
        x86_ibmpc_product_command_set_prompt(command, out);
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static void x86_ibmpc_product_command_copy_debug(x86_ibmpc_product_command_context *command,
                                   emulator_session_machine_state state, const x86_debug_result *result,
                                   lib_status status, emulator_session_command_result *out)
{
    if (status != LIB_STATUS_OK)
        *out = (emulator_session_command_result){0};
    if (status == LIB_STATUS_INVALID_ARGUMENT) {
        x86_debug_close(command->debug);
        command->debug_active = LIB_FALSE;
        x86_ibmpc_product_command_message(out, "Invalid debug context.");
        x86_ibmpc_product_command_set_prompt(command, out);
        return;
    }
    if (!result->prompt_ready) return;
    out->detail = result->text;
    (void)lib_c_snprintf(command->debug_prompt, sizeof(command->debug_prompt), "%s", result->prompt);
    if (!result->keep_active)
    {
        x86_debug_close(command->debug);
        command->debug_active = LIB_FALSE;
    }
    if (result->lifecycle_request == X86_DEBUG_LIFECYCLE_RESUME &&
        state == EMULATOR_SESSION_MACHINE_PAUSED)
        out->request = EMULATOR_SESSION_REQUEST_RESUME;
    else if (result->lifecycle_request != X86_DEBUG_LIFECYCLE_NONE)
        (void)lib_c_snprintf(out->text, sizeof(out->text), "Debug lifecycle request is not applicable.");
    out->arm_prompt = out->request == EMULATOR_SESSION_REQUEST_NONE;
    x86_ibmpc_product_command_set_prompt(command, out);
}

void x86_ibmpc_product_command_provider_submit_line(void *opaque,
                                      emulator_session_machine_state state, const char *line,
                                      emulator_session_command_result *out)
{
    emulator_product_monitor_provider *monitor = opaque;
    x86_ibmpc_product_command_context *command = monitor != LIB_NULL ? monitor->context : LIB_NULL;
    if (command == LIB_NULL || out == LIB_NULL) return;
    if (command->debug_active)
    {
        x86_debug_result result = {0};
        lib_status status = x86_debug_submit_line(command->debug, line, &result);
        *out = (emulator_session_command_result){0};
        x86_ibmpc_product_command_copy_debug(command, state, &result, status, out);
        return;
    }
    emulator_product_monitor_provider_submit_line(opaque, state, line, out);
}

void x86_ibmpc_product_command_provider_note_runtime(void *opaque,
                                       emulator_session_machine_state prior, emulator_session_machine_state completed,
                                       emulator_session_command_result *out)
{
    emulator_product_monitor_provider *monitor = opaque;
    x86_ibmpc_product_command_context *command = monitor != LIB_NULL ? monitor->context : LIB_NULL;
    if (command == LIB_NULL || out == LIB_NULL) return;
    emulator_product_monitor_provider_note_runtime(monitor, prior, completed, out);
    if (command->debug_active)
    {
        x86_debug_machine_state state =
            completed == EMULATOR_SESSION_MACHINE_PAUSED ? X86_DEBUG_MACHINE_PAUSED :
            completed == EMULATOR_SESSION_MACHINE_RUNNING ? X86_DEBUG_MACHINE_RUNNING :
            X86_DEBUG_MACHINE_STOPPED;
        x86_debug_result result = {0};
        lib_status status = x86_debug_observe_machine(command->debug, state, LIB_STATUS_OK, &result);
        x86_ibmpc_product_command_copy_debug(command, completed, &result, status, out);
    }
}

static const x86_ibmpc_product_hotkey x86_ibmpc_product_keyboard_builtin[] = {
    {{"Ctrl+Alt+I", "switch Console / Window"},
        {'I', BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, EMULATOR_UI_TOGGLE_INTERFACE, LIB_TRUE}},
    {{"Ctrl+Alt+F", "toggle fullscreen (Window only)"},
        {'F', BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, EMULATOR_UI_TOGGLE_FULLSCREEN, LIB_TRUE}},
    {{"Ctrl+Alt+M", "release captured mouse"},
        {'M', BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, "release-window-mouse", LIB_FALSE}},
    {{"Ctrl+Alt+P", "pause or resume"},
        {'P', BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, "pause-toggle", LIB_FALSE}},
    {{"Ctrl+Alt+D", "send Ctrl+Alt+Del to the guest"},
        {'D', BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, "send-ctrl-alt-del", LIB_FALSE}},
    {{"Ctrl+Alt+T", "send Alt+Tab to the guest"},
        {'T', BASE_KEY_MODIFIER_CONTROL | BASE_KEY_MODIFIER_ALT, "send-alt-tab", LIB_FALSE}}
};

static lib_status x86_ibmpc_product_keyboard_register(kvm_hotkey_registry *registry,
    const kvm_hotkey_registration *binding)
{
    const char *identifier = (const char *)binding->identifier;

    if (identifier[0] == '\0') return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_u32 index = 0u; index < registry->count; ++index)
        if (lib_text_compare_n(identifier, (const char *)registry->entries[index].identifier,
                sizeof(binding->identifier)) == 0)
            return LIB_STATUS_INVALID_STATE;
    return kvm_hotkey_registry_register(registry, binding->key, binding->modifiers, identifier);
}

lib_status x86_ibmpc_product_keyboard_configure(x86_ibmpc_product_command_context *command)
{
    const lib_size builtins = sizeof(x86_ibmpc_product_keyboard_builtin) /
        sizeof(x86_ibmpc_product_keyboard_builtin[0]);
    const x86_ibmpc_product_command_extensions *extensions = &command->extensions;

    if (extensions->hotkey_count > KVM_HOTKEY_CAPACITY - builtins)
        return LIB_STATUS_LIMIT_EXCEEDED;
    if (extensions->hotkey_count != 0u && extensions->hotkeys == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;

    kvm_hotkey_registry_initialize(&command->hotkey_registry);
    for (lib_size index = 0u; index < builtins + extensions->hotkey_count; ++index) {
        const x86_ibmpc_product_hotkey *hotkey = index < builtins ?
            &x86_ibmpc_product_keyboard_builtin[index] : &extensions->hotkeys[index - builtins];

        if (hotkey->registration.key != 0u) {
            lib_status status;

            if (index >= builtins && extensions->submit_hotkey == LIB_NULL)
                return LIB_STATUS_INVALID_ARGUMENT;
            kvm_hotkey_registry *registry = &command->hotkey_registry;
            status = x86_ibmpc_product_keyboard_register(registry, &hotkey->registration);
            if (status != LIB_STATUS_OK) return status;
            registry->entries[registry->count - 1u].on_release = hotkey->registration.on_release;
        }
        command->hotkey_help[index] = hotkey->help;
    }
    command->monitor.hotkeys = (emulator_product_help_map){
        command->hotkey_help, builtins + extensions->hotkey_count};
    return LIB_STATUS_OK;
}

lib_status x86_ibmpc_product_command_initialize(x86_ibmpc_product_command_context *command,
                                  emulator_machine *machine,
                                  const x86_ibmpc_product_command_extensions *extensions)
{
    lib_status status;

    if (command == LIB_NULL || machine == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(command, 0, sizeof(*command));
    command->machine = machine;
    if (extensions != LIB_NULL) command->extensions = *extensions;
    command->monitor = (emulator_product_monitor_provider){
        .context = command,
        .extension_commands = command->extensions.help,
        .submit_fixed = x86_ibmpc_product_command_submit_fixed,
        .submit_extension = x86_ibmpc_product_command_submit_extension};
    status = x86_ibmpc_product_keyboard_configure(command);
    if (status != LIB_STATUS_OK) return status;
    return x86_debug_create(&command->debug);
}

void x86_ibmpc_product_command_dispose(x86_ibmpc_product_command_context *command)
{
    if (command != LIB_NULL)
        x86_debug_destroy(command->debug);
}
