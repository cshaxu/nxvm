#include "lib/types/text_interface.h"
#include "ibmpc-product/hotkey_interface.h"

typedef struct {
    lib_u32 scan;
    lib_key key;
    lib_bool pressed;
} ibmpc_product_hotkey_transition;

static lib_bool ibmpc_product_hotkey_send_keys(emulator_machine *machine,
    const ibmpc_product_hotkey_transition *keys, lib_size count)
{
    for (lib_size i = 0; i < count; ++i) {
        lib_status status;
        kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY };
        event.data.key.scan_code = keys[i].scan & 0xffu;
        event.data.key.key = keys[i].key;
        event.data.key.flags = (keys[i].scan & 0x0100u) ? LIB_KEY_FLAG_EXTENDED : 0u;
        event.data.key.pressed = keys[i].pressed;
        status = emulator_machine_enqueue_input(machine, &event);
        if (status != LIB_STATUS_OK && status != LIB_STATUS_INVALID_STATE) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool ibmpc_product_hotkey_submit_ctrl_alt_del(emulator_machine *machine)
{
    static const ibmpc_product_hotkey_transition keys[] = {
        { 0x1d, LIB_KEY_CONTROL, LIB_TRUE }, { 0x38, LIB_KEY_ALT, LIB_TRUE },
        { 0x153, LIB_KEY_DELETE, LIB_TRUE }, { 0x153, LIB_KEY_DELETE, LIB_FALSE },
        { 0x38, LIB_KEY_ALT, LIB_FALSE }, { 0x1d, LIB_KEY_CONTROL, LIB_FALSE }
    };
    return ibmpc_product_hotkey_send_keys(machine, keys, sizeof(keys) / sizeof(keys[0]));
}

static lib_bool ibmpc_product_hotkey_submit_alt_tab(emulator_machine *machine)
{
    static const ibmpc_product_hotkey_transition keys[] = {
        { 0x1d, LIB_KEY_CONTROL, LIB_FALSE }, { 0x38, LIB_KEY_ALT, LIB_FALSE },
        { 0x38, LIB_KEY_ALT, LIB_TRUE }, { 0x0fu, LIB_KEY_TAB, LIB_TRUE },
        { 0x0fu, LIB_KEY_TAB, LIB_FALSE }, { 0x38, LIB_KEY_ALT, LIB_FALSE }
    };
    return ibmpc_product_hotkey_send_keys(machine, keys, sizeof(keys) / sizeof(keys[0]));
}

lib_bool ibmpc_product_hotkey_handle(emulator_machine *machine,
    emulator_session_machine_state state, const lib_u8 *identifier,
    emulator_session_command_result *out_result)
{
    const char *name;
    *out_result = (emulator_session_command_result) { 0 };
    if (identifier == LIB_NULL) return LIB_FALSE;
    name = (const char *)identifier;
    if (state != EMULATOR_SESSION_MACHINE_RUNNING) return LIB_TRUE;
    if (lib_text_compare(name, "send-ctrl-alt-del") == 0)
        return ibmpc_product_hotkey_submit_ctrl_alt_del(machine);
    if (lib_text_compare(name, "send-alt-tab") == 0)
        return ibmpc_product_hotkey_submit_alt_tab(machine);
    return LIB_TRUE;
}
