#include "../../fixtures/window_frame_interface.h"
static kvm_frame_exchange *frames;
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "kvm/window/window.h"
#include "lib/types/os_window_interface.h"
/* This matcher fixture has no native Window; timer lifecycle is verified by
 * the capture/retirement/modal fixtures, not by creating thread timers here. */
static lib_win32_uint_ptr LIB_WIN32_WINAPI test_set_timer(lib_win32_hwnd window, lib_win32_uint_ptr id, lib_win32_uint interval,
    lib_win32_timer_proc callback)
{ (void)window; (void)interval; (void)callback; return id; }
static lib_win32_bool LIB_WIN32_WINAPI test_kill_timer(lib_win32_hwnd window, lib_win32_uint_ptr id)
{ (void)window; (void)id; return LIB_WIN32_TRUE; }
static void *test_window_context;
static lib_win32_long_ptr LIB_WIN32_WINAPI test_get_window_context(
    lib_win32_hwnd window, lib_i32 index)
{
    (void)window;
    return index == LIB_WIN32_GWLP_USERDATA ?
        (lib_win32_long_ptr)test_window_context : 0;
}
#undef lib_win32_set_timer
#undef lib_win32_kill_timer
#undef lib_win32_get_window_long_ptr_a
#define lib_win32_set_timer test_set_timer
#define lib_win32_kill_timer test_kill_timer
#define lib_win32_get_window_long_ptr_a test_get_window_context
#include "kvm/window/win32/component.c"

static kvm_window window;
static kvm_win32_window_context context;
static kvm_window_frame_storage frame;
static kvm_input_event delivered[32];
static lib_u32 count, resets, retirements, attempts, reject_at, failures;
static lib_bool reject_reset;
static lib_bool sink(void *opaque, const kvm_input_event *event)
{
    (void)opaque;
    if (event->type == KVM_EVENT_INPUT_RESET) {
        lib_test_assert(event->source_identity == window.base.source_identity);
        ++resets;
        return !reject_reset;
    }
    if (event->type == KVM_EVENT_SOURCE_RETIRED) { ++retirements; return LIB_TRUE; }
    if (++attempts == reject_at) return LIB_FALSE;
    lib_test_assert(count < 32);
    delivered[count++] = *event;
    return LIB_TRUE;
}
static void failure(void *opaque, lib_u64 identity, lib_status status)
{ (void)opaque; lib_test_assert(identity && status == LIB_STATUS_IO_ERROR); ++failures; }
static lib_status join(kvm_component *component)
{ (void)component; return LIB_STATUS_OK; }
static void dispose(kvm_component *component)
{ kvm_component_mailboxes_destroy(&component->mailboxes); }
static void initialize(void)
{
    kvm_component_options options = { 0 };
    options.input_sink = sink; options.failure_sink = failure;
    lib_test_assert(kvm_hotkey_registry_register(&options.hotkeys,
        &(kvm_hotkey_registration){ 'P',
            LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "toggle", LIB_FALSE }) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_initialize(&window.base, &options, join, dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_memory_set(&context, 0, sizeof(context));
    context.logic.component = &window;
    test_window_context = &context;
    count = resets = retirements = attempts = reject_at = failures = 0;
    reject_reset = LIB_FALSE;
    lib_test_assert(kvm_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK); frame.data.text->text_columns = 80; frame.data.text->text_rows = 25;
}
static lib_bool key(lib_key key, lib_u16 scan, lib_bool down, lib_u8 modifiers)
{
    kvm_input_event event = { 0 };
    event.type = KVM_EVENT_KEY;
    event.data.key.key = key; event.data.key.scan_code = scan;
    event.data.key.pressed = down; event.data.key.modifiers = modifiers;
    return kvm_window_emit_normalized(&context.logic, &event);
}
static void set_frozen(lib_bool frozen)
{
    kvm_component_control control = { .kind = KVM_WINDOW_CONTROL_SET_FROZEN };
    control.payload[0] = frozen;
    lib_test_assert(kvm_component_enqueue_control(&window.base, &control) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&context.logic));
    lib_test_assert(context.logic.mode.frozen == frozen);
}
static void frozen_prefix_replay(void)
{
    /* All ordinary flush causes share the same permission captured at make.
     * Repeats after unfreeze must not upgrade a frozen-origin prefix. */
    for (lib_u32 frozen = 0u; frozen < 2; ++frozen)
    for (lib_u32 cause = 0; cause < 3; ++cause) {
        kvm_input_event text = { .type = KVM_EVENT_KEY };
        text.data.key.scalar = 0x1f600;
        text.data.key.pressed = LIB_TRUE;
        initialize();
        set_frozen(frozen);
        lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
        set_frozen(!frozen);
        set_frozen(LIB_FALSE);
        lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
        lib_test_assert(window.base.hotkey_matcher.held_count == (frozen ? 2u : 1u) && count == 0);
        if (cause == 0) lib_test_assert(key('A', 0x1e, 1, 1));
        else if (cause == 1) lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 0, 0));
        else lib_test_assert(kvm_window_emit_normalized(&context.logic, &text));
        lib_test_assert(count == (frozen ? 1u : 2u));
        if (!frozen)
            lib_test_assert(delivered[0].type == KVM_EVENT_KEY &&
                delivered[0].data.key.key == LIB_KEY_CONTROL &&
                delivered[0].data.key.pressed);
        if (cause == 0) lib_test_assert(delivered[count - 1].data.key.key == 'A');
        if (cause == 1) lib_test_assert(!delivered[count - 1].data.key.pressed);
        if (cause == 2) lib_test_assert(delivered[count - 1].type == KVM_EVENT_KEY &&
            delivered[count - 1].data.key.scalar == 0x1f600);
        lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
    }
    /* Neither freezing direction may disable an otherwise matched hotkey. */
    for (lib_u32 frozen = 0u; frozen < 2; ++frozen) {
        initialize();
        set_frozen(frozen);
        lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
        set_frozen(!frozen);
        lib_test_assert(key(LIB_KEY_ALT, 0x38, 1, 3));
        lib_test_assert(key('P', 0x19, 1, 3));
        lib_test_assert(count == 1 && delivered[0].type == KVM_EVENT_HOTKEY);
        lib_test_assert(key('P', 0x19, 0, 3));
        lib_test_assert(key(LIB_KEY_ALT, 0x38, 0, 1));
        lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 0, 0));
        lib_test_assert(count == 1);
        lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
    }
    /* Owner explicitly retains per-event filtering, not make/break balancing. */
    for (lib_u32 frozen = 0u; frozen < 2; ++frozen) {
        initialize();
        set_frozen(frozen);
        lib_test_assert(key('A', 0x1e, 1, 0));
        set_frozen(!frozen);
        lib_test_assert(key('A', 0x1e, 0, 0));
        lib_test_assert(count == 1 && delivered[0].data.key.key == 'A' &&
            delivered[0].data.key.pressed == !frozen);
        lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
    }
    initialize();
    set_frozen(LIB_TRUE);
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    set_frozen(LIB_FALSE);
    reject_at = 1;
    lib_test_assert(!key('A', 0x1e, 1, 1));
    lib_test_assert(count == 0 && attempts == 1 && window.base.stopping);
    lib_test_assert(!key('B', 0x30, 1, 0) && attempts == 1);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}

static void frozen_reset(void)
{
    initialize();
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(window.base.hotkey_matcher.held_count == 1 && count == 0u);
    set_frozen(LIB_TRUE);
    lib_test_assert(resets == 1u && count == 0u &&
        window.base.hotkey_matcher.held_count == 0u);
    lib_test_assert(!context.logic.keyboard_normalizer.pending_high_surrogate &&
        !context.logic.keyboard_normalizer.pending_repeat_count);
    set_frozen(LIB_FALSE);
    lib_test_assert(key('A', 0x1e, 1, 0));
    lib_test_assert(count == 1u && delivered[0].data.key.key == 'A');
    lib_test_assert(kvm_window_reset_input(&context.logic));
    lib_test_assert(resets == 2u && window.base.hotkey_matcher.held_count == 0u);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}

static void rejected_reset(void)
{
    initialize();
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(window.base.hotkey_matcher.held_count == 1u && count == 0u);
    reject_reset = LIB_TRUE;
    win32_window_proc((lib_win32_hwnd)1, LIB_WIN32_WM_KILLFOCUS, 0u, 0u);
    lib_test_assert(resets == 1u && failures == 1u && window.base.stopping &&
        window.base.hotkey_matcher.held_count == 0u);
    lib_test_assert(!key('A', 0x1e, 1, 0) && attempts == 0u);
    kvm_component_retire(&window.base, LIB_STATUS_OK);
    lib_test_assert(retirements == 1u && failures == 1u);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}
static void focus_reset(void)
{
    const lib_win32_uint messages[] = {
        LIB_WIN32_WM_KILLFOCUS, LIB_WIN32_WM_ACTIVATEAPP
    };
    initialize();
    for (lib_u32 i = 0u; i < 2u; ++i) {
        lib_test_assert(key('A', 0x1e, LIB_TRUE, 0));
        lib_test_assert(key('A', 0x1e, LIB_FALSE, 0));
        lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, LIB_TRUE, 1));
        lib_test_assert(count == (i + 1u) * 2u && window.base.hotkey_matcher.held_count == 1u);
        for (lib_u32 repeat = 0u; repeat < 2u; ++repeat) {
            win32_window_proc((lib_win32_hwnd)1, messages[i], 0u, 0u);
            lib_test_assert(resets == i * 2u + repeat + 1u && failures == 0u);
            lib_test_assert(count == (i + 1u) * 2u && window.base.hotkey_matcher.held_count == 0u);
        }
    }
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}
static lib_win32_handle start_race;
static lib_status publish_status;
static lib_win32_dword LIB_WIN32_WINAPI publish(void *unused)
{
    (void)unused;
    lib_test_assert(lib_win32_wait_for_single_object(start_race, 5000) == LIB_WIN32_WAIT_OBJECT_0);
    publish_status = test_window_frame(&window, frames, &frame.frame);
    return 0;
}
static lib_win32_dword LIB_WIN32_WINAPI enqueue_title(void *unused)
{
    (void)unused;
    lib_test_assert(kvm_window_set_title(&window, "independent") == LIB_STATUS_OK);
    return 0;
}
int main(void)
{
    lib_test_assert(kvm_frame_exchange_create(sizeof(kvm_window_frame_storage),
        kvm_window_frame_retire, &frames) == LIB_STATUS_OK);
    kvm_input_event event = { .type = KVM_EVENT_WINDOW_CLOSE };
    kvm_component_control taken;
    frozen_prefix_replay();
    frozen_reset();
    rejected_reset();
    focus_reset();
    initialize();
    context.logic.mode.frozen = LIB_TRUE;
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(kvm_window_emit_normalized(&context.logic, &event));
    lib_test_assert(count == 1 && delivered[0].type == KVM_EVENT_WINDOW_CLOSE);
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 0, 0));
    lib_test_assert(count == 1); /* mismatch replay also uses the frozen filter */
    kvm_window_emit_mouse(&context.logic, 1, 1, 0, 0, LIB_FALSE);
    lib_test_assert(count == 1);
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(key(LIB_KEY_ALT, 0x38, 1, 3));
    lib_test_assert(key('P', 0x19, 1, 3));
    lib_test_assert(count == 2 && delivered[1].type == KVM_EVENT_HOTKEY);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);

    initialize();
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    kvm_window_emit_mouse(&context.logic, 1, 1, 0, 0, LIB_FALSE);
    lib_test_assert(count == 1 && delivered[0].type == KVM_EVENT_MOUSE);
    lib_test_assert(key(LIB_KEY_ALT, 0x38, 1, 3));
    lib_test_assert(key('P', 0x19, 1, 3));
    lib_test_assert(key('P', 0x19, 0, 3));
    lib_test_assert(key(LIB_KEY_ALT, 0x38, 0, 1));
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 0, 0));
    lib_test_assert(count == 2 && delivered[1].type == KVM_EVENT_HOTKEY);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);

    initialize();
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(key(LIB_KEY_ALT, 0x38, 1, 3));
    reject_at = 2;
    lib_test_assert(!key('A', 0x1e, 1, 3));
    lib_test_assert(count == 1 && delivered[0].data.key.key == LIB_KEY_CONTROL);
    lib_test_assert(window.base.hotkey_matcher.held_count == 0);
    lib_test_assert(!key('B', 0x30, 1, 0));
    lib_test_assert(attempts == 2 && count == 1);
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_INVALID_STATE);
    kvm_component_retire(&window.base, LIB_STATUS_OK);
    lib_test_assert(failures == 1 && count == 1 && retirements == 1u);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);

    initialize();
    lib_test_assert(kvm_window_set_title(&window, "first") == LIB_STATUS_OK);
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_request_stop(&window.base) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_request_stop(&window.base) == LIB_STATUS_OK);
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_INVALID_STATE);
    /* Call mailbox API so ordinary rejected control does not add a failure report. */
    kvm_component_control title = { .kind = KVM_WINDOW_CONTROL_SET_TITLE };
    lib_test_assert(kvm_component_mailboxes_enqueue_control(&window.base.mailboxes, &title) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_component_mailboxes_take_control(&window.base.mailboxes, &taken) == KVM_CONTROL_READY);
    lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_TITLE);
    lib_test_assert(kvm_component_mailboxes_take_control(&window.base.mailboxes, &taken) ==
        KVM_CONTROL_CLOSED);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
    /* A held frame-copy lock must not block control producer/consumer. */
    initialize();
    base_sync_mutex_lock(window.base.mailboxes.frame_lock);
    lib_win32_handle control_thread = lib_win32_create_thread(LIB_NULL, 0, enqueue_title, LIB_NULL, 0, LIB_NULL);
    lib_test_assert(control_thread);
    lib_test_assert(lib_win32_wait_for_single_object(control_thread, 5000) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(kvm_component_mailboxes_take_control(&window.base.mailboxes, &taken) == KVM_CONTROL_READY);
    lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_TITLE);
    base_sync_mutex_unlock(window.base.mailboxes.frame_lock);
    lib_win32_close_handle(control_thread);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
    /* Either producer may win the admission lock, but no publish may commit
     * after closure. Repeat the public concurrent paths without lib_win32_sleep. */
    for (lib_u32 i = 0; i != 32; ++i) {
        initialize();
        start_race = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
        lib_win32_handle thread = lib_win32_create_thread(LIB_NULL, 0, publish, LIB_NULL, 0, LIB_NULL);
        lib_test_assert(thread && start_race);
        lib_win32_set_event(start_race);
        lib_test_assert(kvm_component_request_stop(&window.base) == LIB_STATUS_OK);
        kvm_frame_exchange *stopped_frames = window.base.mailboxes.frames;
        lib_test_assert(lib_win32_wait_for_single_object(thread, 5000) == LIB_WIN32_WAIT_OBJECT_0);
        lib_test_assert(publish_status == LIB_STATUS_OK || publish_status == LIB_STATUS_INVALID_STATE);
        lib_test_assert(window.base.mailboxes.frames == stopped_frames);
        lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
        lib_win32_close_handle(thread); lib_win32_close_handle(start_race);
    }
    kvm_frame_exchange_destroy(frames);
    kvm_window_frame_release(&frame);
    return 0;
}
