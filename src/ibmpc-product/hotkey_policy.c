#include "lib/types/text_interface.h"
#include "ibmpc-product/hotkey_policy_interface.h"
#include "ibmpc-product/hotkey_interface.h"

static const ibmpc_product_hotkey ibmpc_product_hotkey_builtin[] = {
    {{"Ctrl+Alt+I", "switch Console / Window"},
        {'I', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, KVM_TYPES_TOGGLE_INTERFACE, LIB_TRUE}},
    {{"Ctrl+Alt+F", "toggle fullscreen (Window only)"},
        {'F', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, KVM_TYPES_TOGGLE_FULLSCREEN, LIB_TRUE}},
    {{"Ctrl+Alt+M", "release captured mouse"},
        {'M', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, KVM_TYPES_RELEASE_MOUSE, LIB_FALSE}},
    {{"Ctrl+Alt+P", "pause or resume"},
        {'P', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "pause-toggle", LIB_FALSE}},
    {{"Ctrl+Alt+D", "send Ctrl+Alt+Del to the guest"},
        {'D', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "send-ctrl-alt-del", LIB_FALSE}},
    {{"Ctrl+Alt+T", "send Alt+Tab to the guest"},
        {'T', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "send-alt-tab", LIB_FALSE}}
};

static lib_status ibmpc_product_hotkey_register(kvm_base_hotkey_registry *registry,
    const kvm_base_hotkey_registration *binding)
{
    const char *identifier = (const char *)binding->identifier;

    if (identifier[0] == '\0') return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_u32 index = 0u; index < registry->count; ++index)
        if (lib_text_compare_n(identifier, (const char *)registry->entries[index].identifier,
                sizeof(binding->identifier)) == 0)
            return LIB_STATUS_INVALID_STATE;
    return kvm_base_hotkey_registry_register(registry, binding);
}

lib_status ibmpc_product_hotkey_configure(ibmpc_product_hotkey_context *context,
    emulator_product_monitor_provider *monitor)
{
    const lib_size builtins = sizeof(ibmpc_product_hotkey_builtin) /
        sizeof(ibmpc_product_hotkey_builtin[0]);
    const ibmpc_product_hotkey_extensions *extensions = &context->extensions;

    if (extensions->hotkey_count > KVM_BASE_HOTKEY_CAPACITY - builtins)
        return LIB_STATUS_LIMIT_EXCEEDED;
    if (extensions->hotkey_count != 0u && extensions->hotkeys == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;

    kvm_base_hotkey_registry_initialize(&context->registry);
    for (lib_size index = 0u; index < builtins + extensions->hotkey_count; ++index) {
        const ibmpc_product_hotkey *hotkey = index < builtins ?
            &ibmpc_product_hotkey_builtin[index] : &extensions->hotkeys[index - builtins];

        if (hotkey->registration.key != 0u) {
            lib_status status;

            if (index >= builtins && extensions->submit_hotkey == LIB_NULL)
                return LIB_STATUS_INVALID_ARGUMENT;
            status = ibmpc_product_hotkey_register(&context->registry,
                &hotkey->registration);
            if (status != LIB_STATUS_OK) return status;
        }
        context->help[index] = hotkey->help;
    }
    monitor->hotkeys = (emulator_product_help_map){
        context->help, builtins + extensions->hotkey_count};
    return LIB_STATUS_OK;
}

lib_bool ibmpc_product_hotkey_dispatch(ibmpc_product_hotkey_context *context,
    emulator_product_monitor_provider *monitor, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out)
{
    if (identifier == LIB_NULL) return LIB_FALSE;
    if (lib_text_compare((const char *)identifier, "pause-toggle") == 0)
        return emulator_product_monitor_request_lifecycle(monitor,
            state == EMULATOR_SESSION_MACHINE_PAUSED ? EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME :
                EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE, state, out);
    for (lib_size index = 0u; index < context->extensions.hotkey_count; ++index) {
        const kvm_base_hotkey_registration *binding = &context->extensions.hotkeys[index].registration;

        if (binding->key != 0u &&
            lib_text_compare((const char *)identifier, (const char *)binding->identifier) == 0) {
            *out = (emulator_session_command_result){0};
            return context->extensions.submit_hotkey(context->extensions.context,
                context->machine, state, (const char *)identifier, out);
        }
    }
    return ibmpc_product_hotkey_handle(context->machine, state,
        identifier, out);
}
