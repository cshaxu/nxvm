#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/console/console.h"
#include "lib/types/input_interface.h"
#include "lib/types/os_input_interface.h"

#include "../../fixtures/keyboard_capture_interface.h"

static void send_record(kvm_console *console, lib_key_record record)
{
    lib_console_event event = { .kind = LIB_CONSOLE_EVENT_RAW_KEY, .value.raw_key = record };
    kvm_console_receive_event(console, &event);
}

static void console_record(kvm_console *console, lib_u16 key, lib_u16 scan,
    lib_u16 unit, lib_bool down, lib_u16 repeat)
{
    send_record(console, (lib_key_record){ .virtual_key = key, .scan_code = scan,
        .utf16 = unit, .pressed = down, .repeat_count = repeat });
}

static void initialize(kvm_console *console, const kvm_component_options *options)
{
    lib_test_assert(kvm_component_initialize(&console->base, options, no_join, no_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&console->base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
}

static void adapter_lifetime(void)
{
    const lib_u16 scan = 0x1e;
    kvm_console console = {0};
    capture c = {0};
    kvm_component_options options = { .input_sink = capture_event, .input_context = &c,
        .failure_sink = no_failure };
    initialize(&console, &options);
    /* KVM retains orphan edges. Guest delivery owns balancing across resets. */
    console_record(&console, 'A', scan, 'a', LIB_FALSE, 0);
    console_record(&console, 'A', scan, 'a', LIB_TRUE, 0);
    key_sequence(&c, "AA", 2u);
    lib_test_assert(kvm_component_reset_input(&console.base));
    console_record(&console, 'A', scan, 'a', LIB_FALSE, 0);
    lib_test_assert(c.attempts == 4 && c.events[2].type == KVM_EVENT_INPUT_RESET &&
        c.events[3].type == KVM_EVENT_KEY && !c.events[3].data.key.pressed);
    c.count = c.attempts = 0;
    console_record(&console, 'A', scan, 'a', 1, 0);
    console_record(&console, 'A', scan, 'a', 0, 0);
    lib_test_assert(c.count == 2);
    key_sequence(&c, "AA", 1u);
    /* Physical keys interleaved with releases emit no extra text. */
    console_record(&console, 'A', 0x1e, 'a', 1, 0);
    console_record(&console, 'B', 0x30, 'b', 1, 0);
    console_record(&console, 'B', 0x30, 'b', 0, 0);
    console_record(&console, 'A', 0x1e, 'a', 0, 0);
    key_sequence(&c, "AAABBA", 13u);
    lib_test_assert(c.count == 6);
    for (lib_u16 repeat = 1; repeat <= 2; ++repeat) {
        c.count = 0;
        console_record(&console, 0, 0, 0xd83d, 1, repeat);
        console_record(&console, 0, 0, 0xde00, 1, repeat);
        lib_test_assert(c.count == 2 && !c.events[0].data.key.scalar &&
            c.events[1].data.key.scalar == 0x1f600 && c.events[1].data.key.repeat_count == repeat);
    }
    c.count = 0;
    console_record(&console, 0, 0, 0xd83d, 1, 2);
    kvm_console_receive_event(&console, &(lib_console_event){ .kind = LIB_CONSOLE_EVENT_INPUT_RESET });
    console_record(&console, 0, 0, 0xde00, 1, 2);
    lib_test_assert(c.count == 3 && c.events[1].type == KVM_EVENT_INPUT_RESET &&
        !c.events[2].data.key.scalar && c.events[2].data.key.utf16 == 0xde00);
    c.count = 0;
    console_record(&console, 'A', scan, 0, 1, 4);
    console_record(&console, 'A', scan, 0, 0, 5);
    key_sequence(&c, "AA", 1u);
    lib_test_assert(c.events[0].data.key.repeat_count == 4 && c.events[1].data.key.repeat_count == 5);
    for (lib_u16 repeat = 1; repeat <= 3; ++repeat) {
        c.count = 0;
        console_record(&console, 0, 0, 0x4e00, 1, repeat);
        lib_test_assert(c.count == 1 && c.events[0].data.key.scalar == 0x4e00 &&
            c.events[0].data.key.repeat_count == repeat);
    }
    c.count = c.attempts = 0;
    c.reject_at = 3;
    console_record(&console, 0, 0, 'a', 1, 2);
    lib_test_assert(c.count == 1 && !c.events[0].data.key.key &&
        c.events[0].data.key.scalar == 'a' && c.events[0].data.key.repeat_count == 2);
    console_record(&console, 0, 0, 0xd83d, 1, 4);
    console_record(&console, 0, 0, 0xde00, 1, 4);
    lib_test_assert(console.base.stopping && c.attempts==3 && c.count==2);
    console_record(&console,'B',0x30,0,1,1);
    lib_test_assert(c.attempts==3);
    lib_test_assert(kvm_component_destroy(&console.base)==LIB_STATUS_OK);
}

static lib_bool collect(void *context, const kvm_input_event *event)
{
    capture *c = context;
    lib_test_assert(c->count < 256);
    c->events[c->count++] = *event;
    return LIB_TRUE;
}

static void record_fidelity(void)
{
    const lib_key_record ctrl = { .virtual_key = LIB_WIN32_KEY_CONTROL, .scan_code = 0x1d,
        .control_state = LIB_KEY_STATE_EXTENDED | LIB_KEY_STATE_RIGHT_CONTROL, .pressed = LIB_TRUE };
    kvm_console console = {0};
    capture c = {0};
    kvm_component_options options = { .input_sink = collect, .input_context = &c,
        .failure_sink = no_failure };
    initialize(&console, &options);
    send_record(&console, ctrl);
    send_record(&console, (lib_key_record){ .virtual_key = LIB_WIN32_KEY_SHIFT, .scan_code = 0x2a,
        .control_state = LIB_KEY_STATE_SHIFT | LIB_KEY_STATE_RIGHT_CONTROL, .pressed = LIB_TRUE });
    lib_test_assert(c.count == 2 && c.events[0].type == KVM_EVENT_KEY &&
        c.events[0].data.key.key == LIB_KEY_CONTROL && c.events[0].data.key.scan_code == 0x1d &&
        c.events[0].data.key.flags == LIB_KEY_FLAG_EXTENDED &&
        c.events[0].data.key.modifiers == LIB_KEY_MODIFIER_CONTROL);
    lib_test_assert(c.events[1].type == KVM_EVENT_KEY && c.events[1].data.key.key == LIB_KEY_SHIFT &&
        c.events[1].data.key.modifiers == (LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_SHIFT));
    kvm_component_control control;
    lib_test_assert(kvm_component_request_stop(&console.base) == LIB_STATUS_OK);
    lib_test_assert(!kvm_component_take_control(&console.base, &control));
    console_record(&console, 0, 0, 0xd83d, 1, 1);
    lib_test_assert(c.count == 2 && !console.keyboard.pending_high_surrogate);
    lib_test_assert(kvm_component_destroy(&console.base) == LIB_STATUS_OK);

    console = (kvm_console){0};
    options.hotkeys = (kvm_hotkey_registry){ .count = 1,
        .entries = {{'X', LIB_KEY_MODIFIER_CONTROL, "test", LIB_TRUE}} };
    initialize(&console, &options);
    c.count = 0;
    const lib_key_record records[] = {
        {0, 'A', 0x1e, 'a', 5, LIB_FALSE}, /* Orphan break */
        {0, LIB_WIN32_KEY_SPACE, 0x39, 0x20, 1, LIB_TRUE},
        {0, LIB_WIN32_KEY_SPACE, 0x39, 0x3000, 1, LIB_TRUE},
        {0, LIB_WIN32_KEY_SPACE, 0x39, 0, 1, LIB_FALSE},
        ctrl,
        {LIB_KEY_STATE_CAPS_LOCK | LIB_KEY_STATE_LEFT_CONTROL, LIB_WIN32_KEY_SPACE, 0x39, 0x20, 1, LIB_TRUE},
        {LIB_KEY_STATE_NUM_LOCK | LIB_KEY_STATE_RIGHT_CONTROL, LIB_WIN32_KEY_SPACE, 0x39, 0x3000, 4, LIB_TRUE},
        {0, LIB_WIN32_KEY_SPACE, 0x39, 0, 5, LIB_FALSE},
        {LIB_KEY_STATE_EXTENDED, LIB_WIN32_KEY_CONTROL, 0x1d, 0, 0, LIB_FALSE},
        {0, 0, 0, 0xd83d, 2, LIB_TRUE}, {0, 0, 0, 0xde00, 2, LIB_TRUE},
        {0, 0xe7, 0xe039, 0, 0, LIB_FALSE}
    };
    const lib_size n = sizeof(records) / sizeof(records[0]);
    for (lib_size i = 0; i < n; ++i) send_record(&console, records[i]);
    lib_test_assert(c.count == n);
    for (lib_size i = 0; i < n; ++i) {
        const lib_key_event *actual = &c.events[i].data.key;
        lib_test_assert(c.events[i].type == KVM_EVENT_KEY &&
            actual->control_state == records[i].control_state && actual->virtual_key == records[i].virtual_key &&
            actual->source_scan_code == records[i].scan_code && actual->utf16 == records[i].utf16 &&
            actual->repeat_count == records[i].repeat_count && actual->pressed == records[i].pressed);
    }
    send_record(&console, ctrl);
    send_record(&console, (lib_key_record){ LIB_KEY_STATE_RIGHT_CONTROL, 'X', 0x2d, 'x', 3, LIB_TRUE });
    lib_test_assert(c.count == n);
    console_record(&console, 'X', 0x2d, 'x', LIB_FALSE, 1);
    send_record(&console, (lib_key_record){ LIB_KEY_STATE_EXTENDED, LIB_WIN32_KEY_CONTROL,
        0x1d, 0, 1, LIB_FALSE });
    lib_test_assert(c.count == n + 1 && c.events[n].type == KVM_EVENT_HOTKEY &&
        lib_text_compare((const char *)c.events[n].data.hotkey.identifier, "test") == 0);
    lib_test_assert(kvm_component_destroy(&console.base) == LIB_STATUS_OK);
}

int main(void)
{
    adapter_lifetime();
    record_fidelity();
    return 0;
}
