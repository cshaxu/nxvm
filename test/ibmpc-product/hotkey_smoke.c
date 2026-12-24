#include "ibmpc-product/hotkey_interface.h"

static kvm_types_input_event ibmpc_product_test_events[6];
static lib_size ibmpc_product_test_attempts, ibmpc_product_test_event_count;
static lib_size ibmpc_product_test_event_limit = 6u;
static lib_status ibmpc_product_test_rejection = LIB_STATUS_LIMIT_EXCEEDED;

lib_status emulator_machine_enqueue_input(emulator_machine *machine,
    const kvm_types_input_event *event)
{
    (void)machine;
    ++ibmpc_product_test_attempts;
    if (ibmpc_product_test_event_count >= ibmpc_product_test_event_limit) return ibmpc_product_test_rejection;
    ibmpc_product_test_events[ibmpc_product_test_event_count++] = *event;
    return LIB_STATUS_OK;
}

typedef struct {
    lib_key key;
    lib_u32 scan;
    lib_bool pressed;
    lib_u32 flags;
} ibmpc_product_test_expected_key;

static lib_bool ibmpc_product_test_chord(const char *identifier, const ibmpc_product_test_expected_key *keys,
    lib_size limit, lib_status status, lib_size expected_attempts)
{
    emulator_session_command_result result = {0};
    ibmpc_product_test_attempts = ibmpc_product_test_event_count = 0u;
    ibmpc_product_test_event_limit = limit;
    ibmpc_product_test_rejection = status;
    lib_bool handled = ibmpc_product_hotkey_handle((emulator_machine *)&ibmpc_product_test_events,
        EMULATOR_SESSION_MACHINE_RUNNING, (const lib_u8 *)identifier, &result);
    if (handled != (status != LIB_STATUS_LIMIT_EXCEEDED) ||
        ibmpc_product_test_attempts != expected_attempts || ibmpc_product_test_event_count != limit) return LIB_FALSE;
    for (lib_size i = 0; i < limit; ++i) {
        const kvm_types_input_event *event = &ibmpc_product_test_events[i];
        if (event->origin.source != KVM_TYPES_INPUT_SYNTHETIC || event->origin.identity ||
            event->type != KVM_TYPES_EVENT_KEY || event->data.key.key != keys[i].key ||
            event->data.key.scan_code != keys[i].scan || event->data.key.flags != keys[i].flags ||
            event->data.key.pressed != keys[i].pressed) return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    static const ibmpc_product_test_expected_key cad[] = {
        { LIB_KEY_CONTROL, 0x1d, 1, 0 }, { LIB_KEY_ALT, 0x38, 1, 0 },
        { LIB_KEY_DELETE, 0x53, 1, LIB_KEY_FLAG_EXTENDED },
        { LIB_KEY_DELETE, 0x53, 0, LIB_KEY_FLAG_EXTENDED },
        { LIB_KEY_ALT, 0x38, 0, 0 }, { LIB_KEY_CONTROL, 0x1d, 0, 0 }
    };
    static const ibmpc_product_test_expected_key tab[] = {
        { LIB_KEY_CONTROL, 0x1d, 0, 0 }, { LIB_KEY_ALT, 0x38, 0, 0 },
        { LIB_KEY_ALT, 0x38, 1, 0 }, { LIB_KEY_TAB, 0x0f, 1, 0 },
        { LIB_KEY_TAB, 0x0f, 0, 0 }, { LIB_KEY_ALT, 0x38, 0, 0 }
    };
    static const struct {
        const char *identifier;
        const ibmpc_product_test_expected_key *sequence;
    } cases[] = {
        { "send-ctrl-alt-del", cad }, { "send-alt-tab", tab }
    };
    emulator_session_command_result result;
    for (lib_size i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const char *id = cases[i].identifier;
        const ibmpc_product_test_expected_key *keys = cases[i].sequence;
        if (!ibmpc_product_test_chord(id, keys, 6u, LIB_STATUS_OK, 6u)) return 1;
        for (lib_size limit = 0; limit < 6u; ++limit) {
            if (!ibmpc_product_test_chord(id, keys, limit, LIB_STATUS_LIMIT_EXCEEDED, limit + 1u)) return 2;
            if (!ibmpc_product_test_chord(id, keys, limit, LIB_STATUS_INVALID_STATE, 6u)) return 6;
        }
    }
    ibmpc_product_test_attempts = 0u;
    if (!ibmpc_product_hotkey_handle(LIB_NULL, EMULATOR_SESSION_MACHINE_RUNNING,
            (const lib_u8 *)"release-window-mouse", &result) ||
        result.request != EMULATOR_SESSION_REQUEST_NONE || ibmpc_product_test_attempts != 0u) return 5;
    if (!ibmpc_product_hotkey_handle(LIB_NULL, EMULATOR_SESSION_MACHINE_PAUSED,
            (const lib_u8 *)"send-alt-tab", &result) || ibmpc_product_test_attempts != 0u) return 7;
    return 0;
}
