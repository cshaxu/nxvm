#include "../../lib/window/keyboard_interface.h"
#include "kvm/window/worker.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/input_interface.h"

#include "../fixtures/keyboard_capture_interface.h"

static void adapter_lifetime(lib_u32 scan)
{
    static kvm_window window;
    static kvm_window_state context;
    lib_memory_set(&window, 0, sizeof(window));
    lib_memory_set(&context, 0, sizeof(context));
    capture w = {0};
    kvm_component_options options = {0};
    kvm_component_delivery callbacks = { .input_sink = capture_event, .failure_sink = no_failure };
    callbacks.input_context = &w;
    lib_test_assert(kvm_component_initialize(&window.base, &options, &callbacks,
        KVM_INPUT_WINDOW, no_join, no_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    context.component = &window;
    context.window = lib_test_keyboard_attach(&kvm_window_events, &context);

    /* A physical release reaches the consumer even if another owner saw the make. */
    lib_test_keyboard_key(LIB_FALSE, 'A', scan, 0);
    lib_test_assert(w.attempts == 1 && !w.events[0].data.key.pressed);
    w.count = w.attempts = 0;
    /* Reset clears the ledger, but the next real break is still a record. */
    lib_test_keyboard_key(LIB_TRUE, 'A', scan, 0);
    lib_test_assert(kvm_component_reset_input(&window.base));
    lib_test_assert(w.count == 2);
    lib_test_assert(w.events[1].type == KVM_EVENT_INPUT_RESET);
    lib_test_keyboard_key(LIB_FALSE, 'A', scan, 0);
    lib_test_assert(w.attempts == 3 && !w.events[2].data.key.pressed);
    w.count = w.attempts = 0;
    lib_test_keyboard_key(LIB_TRUE, 'A', scan, 0);
    lib_test_keyboard_key(LIB_FALSE, 'A', scan, 0);
    lib_test_assert(w.count == 2);
    key_sequence(&w, "AA", 1u);
    lib_test_assert(lib_test_keyboard_translations() == 0);
    /* Physical keys with supplied PC scans emit no extra characters.
     * Scan-less RDP resolution is verified by Base.
     * Interleave releases to verify that no correlation credits can be lost. */
    lib_test_keyboard_key(LIB_TRUE, 'A', 0x1e, 1);
    lib_test_keyboard_key(LIB_TRUE, 'B', 0x30, 1);
    lib_test_keyboard_key(LIB_FALSE, 'B', 0x30, 0);
    lib_test_keyboard_key(LIB_FALSE, 'A', 0x1e, 0);
    key_sequence(&w, "AAABBA", 13u);
    lib_test_assert(w.count == 6 && lib_test_keyboard_translations() == 0);
    lib_test_keyboard_packet();
    lib_test_assert(lib_test_keyboard_translations() == 1 && w.count == 6);
    w.count = w.attempts = 0;
    for (lib_u32 i = 0; i < 2; ++i) {
        lib_u32 unit = i ? 0xde00 : 0xd83d;
        lib_test_keyboard_text(unit, 0);
    }
    lib_test_assert(w.count == 1);
    lib_test_assert(w.events[0].type == KVM_EVENT_KEY && w.events[0].data.key.scalar == 0x1f600);
    /* Preserve batch sizes through the Window. */
    w.count = w.attempts = 0;
    lib_test_keyboard_key(LIB_TRUE, 'A', 0x1e, 4);
    lib_test_keyboard_key(LIB_FALSE, 'A', 0x1e, 1);
    key_sequence(&w, "AA", 1u);
    lib_test_assert(w.events[0].data.key.repeat_count == 4 && w.events[1].data.key.repeat_count == 1);
    w.count = w.attempts = 0;
    lib_test_keyboard_text(0x4e00, 3);
    lib_test_assert(w.count == 1 && w.events[0].data.key.repeat_count == 3);
    w.count = w.attempts = 0;
    lib_test_keyboard_text(0x4e00, 1);
    /* Repetition and malformed-prefix recovery through the actual adapter.
     * Expected scalars use supplementary characters, independent of keyboard layout. */
    {
        static const struct {
            lib_u32 units[4], repeats[4], length, expected, scalar;
        } cases[] = {
            {{0xd83d,0xde00}, {2,2}, 2,2,0x1f600},
            {{0xd83d,0xde00,0xd83d,0xde00}, {1,1,1,1}, 4,2,0x1f600},
            {{0xd800,0xd83d,0xde00}, {1,3,3}, 3,3,0x1f600},
            {{0xdc00,0xd83d,0xde00}, {1,2,2}, 3,2,0x1f600},
            {{0xd83d,0xde00,0xd83d,0xde00}, {2,1,1,1}, 4,1,0x1f600},
            {{0xd83d,0xde00}, {0,0}, 2,1,0x1f600},
            {{0xd800,'a'}, {2,2}, 2,2,'a'}
        };
        for (lib_u32 n = 0; n < sizeof(cases)/sizeof(cases[0]); ++n) {
            w.count = w.attempts = 0;
            for (lib_u32 i = 0; i < cases[n].length; ++i) {
                lib_test_keyboard_text(cases[n].units[i], cases[n].repeats[i]);
            }
            lib_u32 total = 0;
            for (lib_u32 i = 0; i < w.count; ++i) {
                const lib_key_event *key = &w.events[i].data.key;
                lib_test_assert(w.events[i].type == KVM_EVENT_KEY && !key->key &&
                    key->scalar == cases[n].scalar);
                total += key->repeat_count ? key->repeat_count : 1u;
            }
            lib_test_assert(total == cases[n].expected);
            lib_test_assert(context.keyboard_normalizer.pending_high_surrogate == 0);
        }
    }
    /* A physical record cancels an unfinished text prefix on this input. */
    w.count = w.attempts = 0;
    lib_test_keyboard_text(0xd83d, 2);
    lib_test_keyboard_key(LIB_TRUE, 'A', 0x1e, 1);
    lib_test_keyboard_key(LIB_FALSE, 'A', 0x1e, 5);
    lib_test_keyboard_text(0xde00, 2);
    lib_test_assert(w.count == 2);
    key_sequence(&w, "AA", 1u);
    w.count = w.attempts = 0;
    lib_test_keyboard_text(0x4e00, 1);
    /* Malformed text does not poison the next complete pair. */
    lib_test_keyboard_text(0xdc00, 0);
    lib_test_assert(w.count == 1);
    w.reject_at = 2;
    for (lib_u32 i = 0; i < 2; ++i) {
        lib_u32 unit = i ? 0xde00 : 0xd83d;
        lib_test_keyboard_text(unit, 4);
    }
    lib_test_assert(window.base.stopping);
    lib_test_keyboard_key(LIB_TRUE, 'B', 0x30, 1);
    lib_test_assert(w.attempts == 2 && w.count == 1);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}
static void repeat_delivery_failure(void)
{
    static kvm_window window;
    static kvm_window_state context;
    lib_memory_set(&window, 0, sizeof(window));
    lib_memory_set(&context, 0, sizeof(context));
    capture c = { .reject_at = 3 };
    kvm_component_options options = {0};
    kvm_component_delivery callbacks = { .input_sink = capture_event,
        .input_context = &c, .failure_sink = no_failure };
    lib_test_assert(kvm_component_initialize(&window.base, &options, &callbacks,
        KVM_INPUT_WINDOW, no_join, no_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    context.component = &window;
    context.window = lib_test_keyboard_attach(&kvm_window_events, &context);
    for (lib_u32 i = 0; i < 3; ++i)
        lib_test_keyboard_key(LIB_TRUE, 'A', 0x1e, 5);
    lib_test_assert(c.count == 2 && c.attempts == 3 && window.base.stopping);
    lib_test_keyboard_key(LIB_TRUE, 'B', 0x30, 1);
    lib_test_assert(c.attempts == 3);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}

int main(void)
{
    adapter_lifetime(0x1e);
    repeat_delivery_failure();
    return 0;
}
