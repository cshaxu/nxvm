#include "../../lib/window/keyboard_interface.h"
#include "kvm/window/worker.h"
#include "../fixtures/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

static kvm_frame_exchange *frames;

static kvm_window window;
static kvm_window_state context;
static kvm_window_frame_storage frame;
static kvm_input_event delivered[32];
static lib_u32 count, resets, retirements, attempts, reject_at, failures;
static lib_bool reject_reset;
static lib_bool sink(void *opaque, const kvm_input_event *event)
{
    (void)opaque;
    lib_test_assert(event->origin.source == KVM_INPUT_WINDOW);
    if (event->type == KVM_EVENT_INPUT_RESET) {
        lib_test_assert(event->origin.identity == window.base.origin.identity);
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
    kvm_component_options options = {0};
    kvm_component_delivery callbacks = { 0 };
    callbacks.input_sink = sink; callbacks.failure_sink = failure;
    lib_test_assert(kvm_hotkey_registry_register(&options.hotkeys,
        &(kvm_hotkey_registration){ 'P',
            LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "toggle", LIB_FALSE }) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_initialize(&window.base, &options, &callbacks,
        KVM_INPUT_WINDOW, join, dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_memory_set(&context, 0, sizeof(context));
    context.component = &window;
    context.window = lib_test_keyboard_attach(&kvm_window_events, &context);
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
    return kvm_window_emit_normalized(&context, &event);
}
static void set_frozen(lib_bool frozen)
{
    kvm_component_control control = { .kind = KVM_WINDOW_CONTROL_SET_FROZEN };
    control.payload[0] = frozen;
    lib_test_assert(kvm_component_enqueue_control(&window.base, &control) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&context));
    lib_test_assert(context.mode.frozen == frozen);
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
        lib_test_assert(window.base.hotkey_matcher.held_count == 1u && count == 0);
        if (cause == 0) lib_test_assert(key('A', 0x1e, 1, 1));
        else if (cause == 1) lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 0, 0));
        else lib_test_assert(kvm_window_emit_normalized(&context, &text));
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
    lib_test_assert(!context.keyboard_normalizer.pending_high_surrogate &&
        !context.keyboard_normalizer.pending_repeat_count);
    set_frozen(LIB_FALSE);
    lib_test_assert(key('A', 0x1e, 1, 0));
    lib_test_assert(count == 1u && delivered[0].data.key.key == 'A');
    lib_test_assert(kvm_window_reset_input(&context));
    lib_test_assert(resets == 2u && window.base.hotkey_matcher.held_count == 0u);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}

static void rejected_reset(void)
{
    initialize();
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(window.base.hotkey_matcher.held_count == 1u && count == 0u);
    reject_reset = LIB_TRUE;
    lib_test_keyboard_unfocus(LIB_FALSE);
    lib_test_assert(resets == 1u && failures == 1u && window.base.stopping &&
        window.base.hotkey_matcher.held_count == 0u);
    lib_test_assert(!key('A', 0x1e, 1, 0) && attempts == 0u);
    kvm_component_retire(&window.base, LIB_STATUS_OK);
    lib_test_assert(retirements == 1u && failures == 1u);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}
static void focus_reset(void)
{
    initialize();
    for (lib_u32 i = 0u; i < 2u; ++i) {
        lib_test_assert(key('A', 0x1e, LIB_TRUE, 0));
        lib_test_assert(key('A', 0x1e, LIB_FALSE, 0));
        lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, LIB_TRUE, 1));
        lib_test_assert(count == (i + 1u) * 2u && window.base.hotkey_matcher.held_count == 1u);
        for (lib_u32 repeat = 0u; repeat < 2u; ++repeat) {
            lib_test_keyboard_unfocus(i != 0u);
            lib_test_assert(resets == i * 2u + repeat + 1u && failures == 0u);
            lib_test_assert(count == (i + 1u) * 2u && window.base.hotkey_matcher.held_count == 0u);
        }
    }
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
}
static base_sync_event *start_race, *finished;
static lib_status publish_status;
static void publish(void *unused, const base_sync_task *task)
{
    (void)unused; (void)task;
    lib_test_assert(base_sync_event_wait(start_race, 5000) == BASE_SYNC_WAIT_SIGNALED);
    publish_status = test_window_frame(&window, frames, &frame.frame);
    lib_test_assert(base_sync_event_signal(finished) == LIB_STATUS_OK);
}
static void enqueue_title(void *unused, const base_sync_task *task)
{
    (void)unused; (void)task;
    lib_test_assert(kvm_window_set_title(&window, "independent") == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_signal(finished) == LIB_STATUS_OK);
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
    context.mode.frozen = LIB_TRUE;
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(kvm_window_emit_normalized(&context, &event));
    lib_test_assert(count == 1 && delivered[0].type == KVM_EVENT_WINDOW_CLOSE);
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 0, 0));
    lib_test_assert(count == 1); /* mismatch replay also uses the frozen filter */
    kvm_window_emit_mouse(&context, 1, 1, 0, 0, LIB_FALSE);
    lib_test_assert(count == 1);
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(key(LIB_KEY_ALT, 0x38, 1, 3));
    lib_test_assert(key('P', 0x19, 1, 3));
    lib_test_assert(count == 2 && delivered[1].type == KVM_EVENT_HOTKEY);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);

    initialize();
    lib_test_assert(key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    kvm_window_emit_mouse(&context, 1, 1, 0, 0, LIB_FALSE);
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
    base_sync_task *thread;
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &finished) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_create(enqueue_title, LIB_NULL, &thread) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(finished, 5000) == BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(kvm_component_mailboxes_take_control(&window.base.mailboxes, &taken) == KVM_CONTROL_READY);
    lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_TITLE);
    base_sync_mutex_unlock(window.base.mailboxes.frame_lock);
    lib_test_assert(base_sync_task_destroy(thread) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
    /* Either producer may win the admission lock, but no publish may commit
     * after closure. Repeat the public concurrent paths without sleeps. */
    for (lib_u32 i = 0; i != 32; ++i) {
        initialize();
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &start_race) == LIB_STATUS_OK);
        lib_test_assert(base_sync_task_create(publish, LIB_NULL, &thread) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_signal(start_race) == LIB_STATUS_OK);
        lib_test_assert(kvm_component_request_stop(&window.base) == LIB_STATUS_OK);
        kvm_frame_exchange *stopped_frames = window.base.mailboxes.frames;
        lib_test_assert(base_sync_event_wait(finished, 5000) == BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(publish_status == LIB_STATUS_OK || publish_status == LIB_STATUS_INVALID_STATE);
        lib_test_assert(window.base.mailboxes.frames == stopped_frames);
        lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(kvm_component_destroy(&window.base) == LIB_STATUS_OK);
        lib_test_assert(base_sync_task_destroy(thread) == LIB_STATUS_OK);
        base_sync_event_destroy(start_race);
    }
    base_sync_event_destroy(finished);
    kvm_frame_exchange_destroy(frames);
    kvm_window_frame_release(&frame);
    return 0;
}
