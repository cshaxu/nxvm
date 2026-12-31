#include "ibmpc-product/hotkey_policy_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

static lib_bool ibmpc_product_test_submit(void *context, emulator_machine *machine,
    emulator_session_machine_state state, const char *id, emulator_session_command_result *out_result)
{
    (void)machine;
    (void)out_result;
    return context && state == EMULATOR_SESSION_MACHINE_RUNNING && !lib_text_compare(id, "custom");
}

int main(void)
{
    emulator_session_command_result result;
    emulator_product_monitor_provider monitor = {0};
    ibmpc_product_hotkey extra = {{"Ctrl+Alt+W", "custom"},
        {'W', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "custom", LIB_FALSE}};
    ibmpc_product_hotkey_context policy = {.extensions = {&extra, 1u, ibmpc_product_test_submit, &monitor}};
    if (ibmpc_product_hotkey_configure(&policy, &monitor) != LIB_STATUS_OK ||
        policy.registry.count != 7u || monitor.hotkeys.count != 7u ||
        monitor.hotkeys.rows != policy.help) return 2;
    for (lib_size i = 0; i < policy.registry.count; ++i) {
        const kvm_base_hotkey_registration *binding = &policy.registry.entries[i];
        char label[] = "Ctrl+Alt+I";
        label[9] = "IFMPDTW"[i];
        if (binding->key != (lib_key)label[9] ||
            binding->modifiers != (LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT) ||
            binding->on_release != (i < 2u) ||
            lib_text_compare(monitor.hotkeys.rows[i].key, label)) return 3;
    }
    if (lib_text_compare((const char *)policy.registry.entries[1].identifier,
            KVM_TYPES_TOGGLE_FULLSCREEN)) return 26;
    const lib_u8 *pause = policy.registry.entries[3].identifier;
    if (!ibmpc_product_hotkey_dispatch(&policy, &monitor, EMULATOR_SESSION_MACHINE_RUNNING,
            pause, &result) || result.request != EMULATOR_SESSION_REQUEST_PAUSE) return 4;
    if (!ibmpc_product_hotkey_dispatch(&policy, &monitor, EMULATOR_SESSION_MACHINE_PAUSED,
            pause, &result) || result.request != EMULATOR_SESSION_REQUEST_RESUME) return 5;
    if (!ibmpc_product_hotkey_dispatch(&policy, &monitor, EMULATOR_SESSION_MACHINE_RUNNING,
            policy.registry.entries[6].identifier, &result)) return 6;
    extra.registration.key = 'D';
    if (ibmpc_product_hotkey_configure(&policy, &monitor) != LIB_STATUS_INVALID_STATE) return 21;
    extra.registration = (kvm_base_hotkey_registration){
        'W', LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "pause-toggle", LIB_FALSE};
    if (ibmpc_product_hotkey_configure(&policy, &monitor) != LIB_STATUS_INVALID_STATE) return 22;
    lib_memory_set(extra.registration.identifier, 'X', sizeof(extra.registration.identifier));
    if (ibmpc_product_hotkey_configure(&policy, &monitor) != LIB_STATUS_INVALID_ARGUMENT) return 31;
    extra.registration.identifier[0] = 0;
    if (ibmpc_product_hotkey_configure(&policy, &monitor) != LIB_STATUS_INVALID_ARGUMENT) return 32;
    return 0;
}
