#include "x86-ibmpc/product/keyboard_interface.h"

static kvm_input_event events[6];
static lib_size event_count;
static lib_size event_limit = 6u;
static lib_status rejection = LIB_STATUS_LIMIT_EXCEEDED;

lib_status emulator_machine_enqueue_input(emulator_machine *machine,
    const kvm_input_event *event)
{
    (void)machine;
    if (event_count >= event_limit) return rejection;
    events[event_count++] = *event;
    return LIB_STATUS_OK;
}

typedef struct {
    base_key key;
    lib_u32 scan;
    lib_bool pressed;
    lib_u32 flags;
} expected_key;

static lib_bool chord(const char *identifier, const expected_key *keys, lib_size count)
{
    emulator_session_command_result result;
    event_count = 0u;
    event_limit = sizeof(events) / sizeof(events[0]);
    if (!x86_ibmpc_product_keyboard_handle_hotkey((emulator_machine *)&events,
            EMULATOR_SESSION_MACHINE_RUNNING, (const lib_u8 *)identifier, &result) ||
        event_count != count) return LIB_FALSE;
    for (lib_size i = 0; i < count; ++i) {
        const kvm_input_event *event = &events[i];
        if (event->type != KVM_EVENT_KEY || event->data.key.key != keys[i].key ||
            event->data.key.scan_code != keys[i].scan || event->data.key.flags != keys[i].flags ||
            event->data.key.pressed != keys[i].pressed) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool chord_rejects_each_prefix(const char *identifier,
    lib_size event_total)
{
    emulator_session_command_result result;
    lib_size limit;

    for (limit = 0u; limit < event_total; ++limit) {
        event_count = 0u;
        event_limit = limit;
        result = (emulator_session_command_result){0};
        if (x86_ibmpc_product_keyboard_handle_hotkey((emulator_machine *)&events,
                EMULATOR_SESSION_MACHINE_RUNNING, (const lib_u8 *)identifier,
                &result) || event_count != limit) {
            return LIB_FALSE;
        }
    }
    event_limit = sizeof(events) / sizeof(events[0]);
    return LIB_TRUE;
}

lib_i32 main(void)
{
    static const expected_key cad[] = {
        { BASE_KEY_CONTROL, 0x1d, 1, 0 }, { BASE_KEY_ALT, 0x38, 1, 0 },
        { BASE_KEY_DELETE, 0x53, 1, BASE_KEY_FLAG_EXTENDED },
        { BASE_KEY_DELETE, 0x53, 0, BASE_KEY_FLAG_EXTENDED },
        { BASE_KEY_ALT, 0x38, 0, 0 }, { BASE_KEY_CONTROL, 0x1d, 0, 0 }
    };
    static const expected_key enter[] = {
        { BASE_KEY_CONTROL, 0x1d, 0, 0 }, { BASE_KEY_ALT, 0x38, 0, 0 },
        { BASE_KEY_ALT, 0x38, 1, 0 }, { BASE_KEY_ENTER, 0x1c, 1, 0 },
        { BASE_KEY_ENTER, 0x1c, 0, 0 }, { BASE_KEY_ALT, 0x38, 0, 0 }
    };
    static const expected_key tab[] = {
        { BASE_KEY_CONTROL, 0x1d, 0, 0 }, { BASE_KEY_ALT, 0x38, 0, 0 },
        { BASE_KEY_ALT, 0x38, 1, 0 }, { BASE_KEY_TAB, 0x0f, 1, 0 },
        { BASE_KEY_TAB, 0x0f, 0, 0 }, { BASE_KEY_ALT, 0x38, 0, 0 }
    };
    static const struct {
        const char *identifier;
        const expected_key *sequence;
    } cases[] = {
        { "send-ctrl-alt-del", cad }, { "send-alt-enter", enter }, { "send-alt-tab", tab }
    };
    emulator_session_command_result result;
    for (lib_size i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        if (!chord(cases[i].identifier, cases[i].sequence, 6u)) return 1;
        if (!chord_rejects_each_prefix(cases[i].identifier, 6u)) return 2;
    }
    rejection = LIB_STATUS_INVALID_STATE;
    for (event_limit = 0u; event_limit < 6u; ++event_limit) {
        event_count = 0u;
        if (!x86_ibmpc_product_keyboard_handle_hotkey((emulator_machine *)&events,
                EMULATOR_SESSION_MACHINE_RUNNING, (const lib_u8 *)"send-ctrl-alt-del",
                &result) || event_count != event_limit) return 6;
    }
    if (!x86_ibmpc_product_keyboard_handle_hotkey(LIB_NULL, EMULATOR_SESSION_MACHINE_RUNNING,
            (const lib_u8 *)"release-window-mouse", &result) ||
        !result.release_window_mouse) return 5;
    return 0;
}
