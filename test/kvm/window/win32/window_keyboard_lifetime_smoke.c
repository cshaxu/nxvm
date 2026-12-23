#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_input_interface.h"
#include "kvm/window/window.h"
#include "lib/types/os_window_interface.h"
#include "kvm/window/win32/input.h"
/* Execute this message adapter without owning desktop focus. */
/* Modifiers are controlled, not read from the user's live keyboard. */
static lib_u8 fixture_modifiers(void) { return 0u; }
#define kvm_window_modifiers_from_key_state fixture_modifiers
static void *window_context;
static lib_u32 translations;
static lib_win32_bool LIB_WIN32_WINAPI translate_unmapped(const lib_win32_msg *message)
{ lib_test_assert(message->wParam == LIB_WIN32_KEY_PACKET); ++translations; return LIB_WIN32_TRUE; }
#undef lib_win32_translate_message
#define lib_win32_translate_message translate_unmapped
static lib_win32_long_ptr LIB_WIN32_WINAPI context_pointer(lib_win32_hwnd window, lib_i32 index)
{ (void)window; (void)index; return (lib_win32_long_ptr)window_context; }
#undef lib_win32_get_window_long_ptr_a
#define lib_win32_get_window_long_ptr_a context_pointer
#include "kvm/window/win32/component.c"

#include "kvm/base/input_interface.h"

#include "../../fixtures/keyboard_capture_interface.h"

static void adapter_lifetime(lib_u32 scan)
{
    static kvm_window window;
    static kvm_win32_window_context context;
    lib_memory_set(&window, 0, sizeof(window));
    lib_memory_set(&context, 0, sizeof(context));
    capture w = {0};
    kvm_component_options options = { .input_sink = capture_event, .failure_sink = no_failure };
    options.input_context = &w;
    lib_test_assert(kvm_component_initialize(&window.base, &options, no_join, no_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    context.logic.component = &window; window_context = &context;
    lib_win32_hwnd handle = (lib_win32_hwnd)1;
    lib_win32_lparam lp = (lib_win32_lparam)scan << 16;
    /* A physical release reaches the consumer even if another owner saw the make. */
    win32_window_proc(handle, LIB_WIN32_WM_KEYUP, 'A', lp);
    lib_test_assert(w.attempts == 1 && !w.events[0].data.key.pressed);
    w.count = w.attempts = 0;
    /* Reset clears the ledger, but the next real break is still a record. */
    win32_window_proc(handle, LIB_WIN32_WM_KEYDOWN, 'A', lp);
    lib_test_assert(kvm_component_reset_input(&window.base));
    lib_test_assert(w.count == 2);
    lib_test_assert(w.events[1].type == KVM_EVENT_INPUT_RESET);
    win32_window_proc(handle, LIB_WIN32_WM_KEYUP, 'A', lp);
    lib_test_assert(w.attempts == 3 && !w.events[2].data.key.pressed);
    w.count = w.attempts = 0;
    win32_window_proc(handle, LIB_WIN32_WM_KEYDOWN, 'A', lp);
    win32_window_proc(handle, LIB_WIN32_WM_KEYUP, 'A', lp);
    lib_test_assert(w.count == 2);
    key_sequence(&w, "AA", 1u);
    lib_test_assert(translations == 0);
    /* Physical keys with supplied PC scans emit no extra characters.
     * Scan-less RDP resolution is verified by Base.
     * Interleave releases to verify that no correlation credits can be lost. */
    win32_window_proc(handle, LIB_WIN32_WM_KEYDOWN, 'A', 0x1e0001);
    win32_window_proc(handle, LIB_WIN32_WM_KEYDOWN, 'B', 0x300001);
    win32_window_proc(handle, LIB_WIN32_WM_KEYUP, 'B', 0x300000);
    win32_window_proc(handle, LIB_WIN32_WM_KEYUP, 'A', 0x1e0000);
    key_sequence(&w, "AAABBA", 13u);
    lib_test_assert(w.count == 6 && translations == 0);
    win32_window_proc(handle, LIB_WIN32_WM_KEYDOWN, LIB_WIN32_KEY_PACKET, 0);
    lib_test_assert(translations == 1 && w.count == 6);
    translations = 0;
    w.count = w.attempts = 0;
    for (lib_u32 i = 0; i < 2; ++i) {
        lib_u32 unit = i ? 0xde00 : 0xd83d;
        win32_window_proc(handle, LIB_WIN32_WM_CHAR, unit, 0);
    }
    lib_test_assert(w.count == 1);
    lib_test_assert(w.events[0].type == KVM_EVENT_KEY && w.events[0].data.key.scalar == 0x1f600);
    /* Preserve batch sizes through the Window. */
    w.count = w.attempts = 0;
    win32_window_proc(handle, LIB_WIN32_WM_KEYDOWN, 'A', 0x1e0004);
    win32_window_proc(handle, LIB_WIN32_WM_KEYUP, 'A', 0x1e0001);
    key_sequence(&w, "AA", 1u);
    lib_test_assert(w.events[0].data.key.repeat_count == 4 && w.events[1].data.key.repeat_count == 1);
    w.count = w.attempts = 0;
    win32_window_proc(handle, LIB_WIN32_WM_CHAR, 0x4e00, 3);
    lib_test_assert(w.count == 1 && w.events[0].data.key.repeat_count == 3);
    w.count = w.attempts = 0;
    win32_window_proc(handle, LIB_WIN32_WM_CHAR, 0x4e00, 1);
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
                win32_window_proc(handle, LIB_WIN32_WM_CHAR, cases[n].units[i], cases[n].repeats[i]);
            }
            lib_u32 total = 0;
            for (lib_u32 i = 0; i < w.count; ++i) {
                const lib_key_event *key = &w.events[i].data.key;
                lib_test_assert(w.events[i].type == KVM_EVENT_KEY && !key->key &&
                    key->scalar == cases[n].scalar);
                total += key->repeat_count ? key->repeat_count : 1u;
            }
            lib_test_assert(total == cases[n].expected);
            lib_test_assert(context.logic.keyboard_normalizer.pending_high_surrogate == 0);
        }
    }
    /* A physical record cancels an unfinished text prefix on this input. */
    w.count = w.attempts = 0;
    win32_window_proc(handle, LIB_WIN32_WM_CHAR, 0xd83d, 2);
    win32_window_proc(handle, LIB_WIN32_WM_KEYDOWN, 'A', 0x1e0001);
    win32_window_proc(handle, LIB_WIN32_WM_KEYUP, 'A', 0x1e0005);
    win32_window_proc(handle, LIB_WIN32_WM_CHAR, 0xde00, 2);
    lib_test_assert(w.count == 2);
    key_sequence(&w, "AA", 1u);
    w.count = w.attempts = 0;
    win32_window_proc(handle, LIB_WIN32_WM_CHAR, 0x4e00, 1);
    /* Malformed text does not poison the next complete pair. */
    win32_window_proc(handle, LIB_WIN32_WM_CHAR, 0xdc00, 0);
    lib_test_assert(w.count == 1);
    w.reject_at = 2;
    for (lib_u32 i = 0; i < 2; ++i) {
        lib_u32 unit = i ? 0xde00 : 0xd83d;
        win32_window_proc(handle, LIB_WIN32_WM_CHAR, unit, 4);
    }
    lib_test_assert(window.base.stopping);
    win32_window_proc(handle, LIB_WIN32_WM_KEYDOWN, 'B', 0x300001);
    lib_test_assert(w.attempts == 2 && w.count == 1);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}
static void repeat_delivery_failure(void)
{
    static kvm_window window;
    static kvm_win32_window_context context;
    lib_memory_set(&window, 0, sizeof(window));
    lib_memory_set(&context, 0, sizeof(context));
    capture c = { .reject_at = 3 };
    kvm_component_options options = { .input_sink = capture_event,
        .input_context = &c, .failure_sink = no_failure };
    lib_test_assert(kvm_component_initialize(&window.base, &options, no_join, no_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    context.logic.component = &window; window_context = &context;
    for (lib_u32 i = 0; i < 3; ++i)
        win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_KEYDOWN, 'A', 0x1e0005);
    lib_test_assert(c.count == 2 && c.attempts == 3 && window.base.stopping);
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_KEYDOWN, 'B', 0x300001);
    lib_test_assert(c.attempts == 3);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}

int main(void)
{
    adapter_lifetime(0x1e);
    repeat_delivery_failure();
    return 0;
}
