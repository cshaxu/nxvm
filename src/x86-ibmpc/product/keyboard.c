#include "lib/types/types_interface.h"
#include "x86-ibmpc/product/keyboard_interface.h"

lib_bool x86_ibmpc_product_keyboard_deliver_input(void *context, const kvm_input_event *event)
{
    lib_status status = emulator_machine_enqueue_input((emulator_machine *)context, event);
    return status == LIB_STATUS_OK || status == LIB_STATUS_INVALID_STATE;
}

typedef struct {
    lib_u32 scan;
    base_key key;
    lib_bool pressed;
} key_transition;

static lib_bool send_keys(void *context, kvm_input_sink sink,
    const key_transition *keys, lib_size count)
{
    if (sink == LIB_NULL) return LIB_FALSE;
    for (lib_size i = 0; i < count; ++i) {
        kvm_input_event event = { .type = KVM_EVENT_KEY };
        event.data.key.scan_code = keys[i].scan & 0xffu;
        event.data.key.key = keys[i].key;
        event.data.key.flags = (keys[i].scan & 0x0100u) ? BASE_KEY_FLAG_EXTENDED : 0u;
        event.data.key.pressed = keys[i].pressed;
        if (!sink(context, &event)) return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_bool x86_ibmpc_product_keyboard_release_ctrl_alt(void *context, kvm_input_sink sink)
{
    static const key_transition keys[] = {
        { 0x1d, BASE_KEY_CONTROL, LIB_FALSE }, { 0x38, BASE_KEY_ALT, LIB_FALSE }
    };
    return send_keys(context, sink, keys, sizeof(keys) / sizeof(keys[0]));
}

lib_bool x86_ibmpc_product_keyboard_submit_ctrl_alt_del(void *context, kvm_input_sink sink)
{
    static const key_transition keys[] = {
        { 0x1d, BASE_KEY_CONTROL, LIB_TRUE }, { 0x38, BASE_KEY_ALT, LIB_TRUE },
        { 0x153, BASE_KEY_DELETE, LIB_TRUE }, { 0x153, BASE_KEY_DELETE, LIB_FALSE },
        { 0x38, BASE_KEY_ALT, LIB_FALSE }, { 0x1d, BASE_KEY_CONTROL, LIB_FALSE }
    };
    return send_keys(context, sink, keys, sizeof(keys) / sizeof(keys[0]));
}

static lib_bool x86_ibmpc_product_keyboard_submit_alt_key(void *context, kvm_input_sink sink,
    lib_u32 scan, base_key key)
{
    const key_transition keys[] = {
        { 0x38, BASE_KEY_ALT, LIB_TRUE }, { scan, key, LIB_TRUE },
        { scan, key, LIB_FALSE }, { 0x38, BASE_KEY_ALT, LIB_FALSE }
    };
    return x86_ibmpc_product_keyboard_release_ctrl_alt(context, sink) &&
        send_keys(context, sink, keys, sizeof(keys) / sizeof(keys[0]));
}

lib_bool x86_ibmpc_product_keyboard_handle_hotkey(emulator_machine *machine,
    emulator_session_machine_state state, const lib_u8 *identifier,
    emulator_session_command_result *out)
{
    const char *name;
    *out = (emulator_session_command_result) { 0 };
    if (identifier == LIB_NULL) return LIB_FALSE;
    name = (const char *)identifier;
    if (lib_text_compare(name, "pause-toggle") == 0) return LIB_FALSE;
    if (lib_text_compare(name, "release-window-mouse") == 0) {
        out->release_window_mouse = LIB_TRUE;
        return LIB_TRUE;
    }
    if (state != EMULATOR_SESSION_MACHINE_RUNNING) return LIB_TRUE;
    if (lib_text_compare(name, "send-ctrl-alt-del") == 0)
        return x86_ibmpc_product_keyboard_submit_ctrl_alt_del(machine,
            x86_ibmpc_product_keyboard_deliver_input);
    if (lib_text_compare(name, "send-alt-enter") == 0)
        return x86_ibmpc_product_keyboard_submit_alt_key(machine,
            x86_ibmpc_product_keyboard_deliver_input, 0x1cu, BASE_KEY_ENTER);
    if (lib_text_compare(name, "send-alt-tab") == 0)
        return x86_ibmpc_product_keyboard_submit_alt_key(machine,
            x86_ibmpc_product_keyboard_deliver_input, 0x0fu, BASE_KEY_TAB);
    return LIB_TRUE;
}
