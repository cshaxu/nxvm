#include "../../lib/window/keyboard_interface.h"
#include "kvm/window/worker.h"
#include "../fixtures/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

static kvm_base_frame_exchange *kvm_window_test_frames;

static kvm_window kvm_window_test_window;
static kvm_window_state kvm_window_test_context;
static kvm_types_window_frame_storage kvm_window_test_frame;
static kvm_types_input_event kvm_window_test_delivered[32];
static lib_u32 kvm_window_test_count, kvm_window_test_resets, kvm_window_test_retirements, kvm_window_test_attempts, kvm_window_test_reject_at, kvm_window_test_failures;
static lib_bool kvm_window_test_reject_reset;
static lib_bool kvm_window_test_sink(void *opaque, const kvm_types_input_event *event)
{
    (void)opaque;
    lib_test_assert(event->origin.source == KVM_TYPES_INPUT_WINDOW);
    if (event->type == KVM_TYPES_EVENT_INPUT_RESET) {
        lib_test_assert(event->origin.identity == kvm_window_test_window.base.origin.identity);
        ++kvm_window_test_resets;
        return !kvm_window_test_reject_reset;
    }
    if (event->type == KVM_TYPES_EVENT_SOURCE_RETIRED) { ++kvm_window_test_retirements; return LIB_TRUE; }
    if (++kvm_window_test_attempts == kvm_window_test_reject_at) return LIB_FALSE;
    lib_test_assert(kvm_window_test_count < 32);
    kvm_window_test_delivered[kvm_window_test_count++] = *event;
    return LIB_TRUE;
}
static void kvm_window_test_failure(void *opaque, lib_u64 identity, lib_status status)
{ (void)opaque; lib_test_assert(identity && status == LIB_STATUS_IO_ERROR); ++kvm_window_test_failures; }
static lib_status kvm_window_test_join(kvm_base_component *component)
{ (void)component; return LIB_STATUS_OK; }
static void kvm_window_test_dispose(kvm_base_component *component)
{ kvm_base_component_mailboxes_destroy(&component->mailboxes); }
static void kvm_window_test_initialize(void)
{
    kvm_base_component_options options = {0};
    kvm_base_component_delivery callbacks = { 0 };
    callbacks.input_sink = kvm_window_test_sink; callbacks.failure_sink = kvm_window_test_failure;
    lib_test_assert(kvm_base_hotkey_registry_register(&options.hotkeys,
        &(kvm_base_hotkey_registration){ 'P',
            LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "toggle", LIB_FALSE }) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_initialize(&kvm_window_test_window.base, &options, &callbacks,
        KVM_TYPES_INPUT_WINDOW, kvm_window_test_join, kvm_window_test_dispose) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_mailboxes_select_notify(&kvm_window_test_window.base.mailboxes,
        LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_memory_set(&kvm_window_test_context, 0, sizeof(kvm_window_test_context));
    kvm_window_test_context.component = &kvm_window_test_window;
    kvm_window_test_context.window = lib_window_test_keyboard_attach(&kvm_window_events, &kvm_window_test_context);
    kvm_window_test_count = kvm_window_test_resets = kvm_window_test_retirements = kvm_window_test_attempts = kvm_window_test_reject_at = kvm_window_test_failures = 0;
    kvm_window_test_reject_reset = LIB_FALSE;
    lib_test_assert(kvm_base_window_frame_prepare_text(&kvm_window_test_frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK); kvm_window_test_frame.data.text->text_columns = 80; kvm_window_test_frame.data.text->text_rows = 25;
}
static lib_bool kvm_window_test_key(lib_key key, lib_u16 scan, lib_bool down, lib_u8 modifiers)
{
    kvm_types_input_event event = { 0 };
    event.type = KVM_TYPES_EVENT_KEY;
    event.data.key.key = key; event.data.key.scan_code = scan;
    event.data.key.pressed = down; event.data.key.modifiers = modifiers;
    return kvm_window_emit_normalized(&kvm_window_test_context, &event);
}
static void kvm_window_test_set_frozen(lib_bool frozen)
{
    kvm_base_component_control control = { .kind = KVM_WINDOW_CONTROL_SET_FROZEN };
    control.payload[0] = frozen;
    lib_test_assert(kvm_base_component_enqueue_control(&kvm_window_test_window.base, &control) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_consume_mailboxes(&kvm_window_test_context));
    lib_test_assert(kvm_window_test_context.mode.frozen == frozen);
}
static void kvm_window_test_frozen_prefix_replay(void)
{
    /* All ordinary flush causes share the same permission captured at make.
     * Repeats after unfreeze must not upgrade a frozen-origin prefix. */
    for (lib_u32 frozen = 0u; frozen < 2; ++frozen)
    for (lib_u32 cause = 0; cause < 3; ++cause) {
        kvm_types_input_event text = { .type = KVM_TYPES_EVENT_KEY };
        text.data.key.scalar = 0x1f600;
        text.data.key.pressed = LIB_TRUE;
        kvm_window_test_initialize();
        kvm_window_test_set_frozen(frozen);
        lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
        kvm_window_test_set_frozen(!frozen);
        kvm_window_test_set_frozen(LIB_FALSE);
        lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
        lib_test_assert(kvm_window_test_window.base.hotkey_matcher.held_count == 1u && kvm_window_test_count == 0);
        if (cause == 0) lib_test_assert(kvm_window_test_key('A', 0x1e, 1, 1));
        else if (cause == 1) lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 0, 0));
        else lib_test_assert(kvm_window_emit_normalized(&kvm_window_test_context, &text));
        lib_test_assert(kvm_window_test_count == (frozen ? 1u : 2u));
        if (!frozen)
            lib_test_assert(kvm_window_test_delivered[0].type == KVM_TYPES_EVENT_KEY &&
                kvm_window_test_delivered[0].data.key.key == LIB_KEY_CONTROL &&
                kvm_window_test_delivered[0].data.key.pressed);
        if (cause == 0) lib_test_assert(kvm_window_test_delivered[kvm_window_test_count - 1].data.key.key == 'A');
        if (cause == 1) lib_test_assert(!kvm_window_test_delivered[kvm_window_test_count - 1].data.key.pressed);
        if (cause == 2) lib_test_assert(kvm_window_test_delivered[kvm_window_test_count - 1].type == KVM_TYPES_EVENT_KEY &&
            kvm_window_test_delivered[kvm_window_test_count - 1].data.key.scalar == 0x1f600);
        lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
    }
    /* Neither freezing direction may disable an otherwise matched hotkey. */
    for (lib_u32 frozen = 0u; frozen < 2; ++frozen) {
        kvm_window_test_initialize();
        kvm_window_test_set_frozen(frozen);
        lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
        kvm_window_test_set_frozen(!frozen);
        lib_test_assert(kvm_window_test_key(LIB_KEY_ALT, 0x38, 1, 3));
        lib_test_assert(kvm_window_test_key('P', 0x19, 1, 3));
        lib_test_assert(kvm_window_test_count == 1 && kvm_window_test_delivered[0].type == KVM_TYPES_EVENT_HOTKEY);
        lib_test_assert(kvm_window_test_key('P', 0x19, 0, 3));
        lib_test_assert(kvm_window_test_key(LIB_KEY_ALT, 0x38, 0, 1));
        lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 0, 0));
        lib_test_assert(kvm_window_test_count == 1);
        lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
    }
    /* Owner explicitly retains per-event filtering, not make/break balancing. */
    for (lib_u32 frozen = 0u; frozen < 2; ++frozen) {
        kvm_window_test_initialize();
        kvm_window_test_set_frozen(frozen);
        lib_test_assert(kvm_window_test_key('A', 0x1e, 1, 0));
        kvm_window_test_set_frozen(!frozen);
        lib_test_assert(kvm_window_test_key('A', 0x1e, 0, 0));
        lib_test_assert(kvm_window_test_count == 1 && kvm_window_test_delivered[0].data.key.key == 'A' &&
            kvm_window_test_delivered[0].data.key.pressed == !frozen);
        lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
    }
    kvm_window_test_initialize();
    kvm_window_test_set_frozen(LIB_TRUE);
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    kvm_window_test_set_frozen(LIB_FALSE);
    kvm_window_test_reject_at = 1;
    lib_test_assert(!kvm_window_test_key('A', 0x1e, 1, 1));
    lib_test_assert(kvm_window_test_count == 0 && kvm_window_test_attempts == 1 && kvm_window_test_window.base.stopping);
    lib_test_assert(!kvm_window_test_key('B', 0x30, 1, 0) && kvm_window_test_attempts == 1);
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
}

static void kvm_window_test_frozen_reset(void)
{
    kvm_window_test_initialize();
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(kvm_window_test_window.base.hotkey_matcher.held_count == 1 && kvm_window_test_count == 0u);
    lib_window_test_keyboard_text(0xd83d, 2);
    kvm_window_test_set_frozen(LIB_TRUE);
    lib_test_assert(kvm_window_test_resets == 1u && kvm_window_test_count == 0u &&
        kvm_window_test_window.base.hotkey_matcher.held_count == 0u);
    kvm_window_test_set_frozen(LIB_FALSE);
    lib_window_test_keyboard_text(0xde00, 2);
    lib_test_assert(kvm_window_test_count == 0u);
    lib_test_assert(kvm_window_test_key('A', 0x1e, 1, 0));
    lib_test_assert(kvm_window_test_count == 1u && kvm_window_test_delivered[0].data.key.key == 'A');
    lib_test_assert(kvm_window_reset_input(&kvm_window_test_context));
    lib_test_assert(kvm_window_test_resets == 2u && kvm_window_test_window.base.hotkey_matcher.held_count == 0u);

    kvm_window_test_set_frozen(LIB_TRUE);
    lib_window_test_keyboard_text(0xd83d, 2);
    lib_window_test_keyboard_text(0xde00, 2);
    lib_window_test_keyboard_text(0xd83d, 2);
    kvm_window_test_set_frozen(LIB_FALSE);
    lib_window_test_keyboard_text(0xde00, 2);
    lib_test_assert(kvm_window_test_count == 1u && kvm_window_test_resets == 3u);

    lib_window_test_keyboard_text(0xd83d, 2);
    kvm_window_test_set_frozen(LIB_FALSE);
    lib_window_test_keyboard_text(0xde00, 2);
    lib_test_assert(kvm_window_test_count == 2u && kvm_window_test_delivered[1].type == KVM_TYPES_EVENT_KEY &&
        kvm_window_test_delivered[1].data.key.scalar == 0x1f600u &&
        kvm_window_test_delivered[1].data.key.repeat_count == 2u);
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
}

static void kvm_window_test_rejected_reset(void)
{
    kvm_window_test_initialize();
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(kvm_window_test_window.base.hotkey_matcher.held_count == 1u && kvm_window_test_count == 0u);
    kvm_window_test_reject_reset = LIB_TRUE;
    lib_window_test_keyboard_unfocus(LIB_FALSE);
    lib_test_assert(kvm_window_test_resets == 1u && kvm_window_test_failures == 1u && kvm_window_test_window.base.stopping &&
        kvm_window_test_window.base.hotkey_matcher.held_count == 0u);
    lib_test_assert(!kvm_window_test_key('A', 0x1e, 1, 0) && kvm_window_test_attempts == 0u);
    kvm_base_component_retire(&kvm_window_test_window.base, LIB_STATUS_OK);
    lib_test_assert(kvm_window_test_retirements == 1u && kvm_window_test_failures == 1u);
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
}
static void kvm_window_test_focus_reset(void)
{
    kvm_window_test_initialize();
    for (lib_u32 i = 0u; i < 2u; ++i) {
        lib_test_assert(kvm_window_test_key('A', 0x1e, LIB_TRUE, 0));
        lib_test_assert(kvm_window_test_key('A', 0x1e, LIB_FALSE, 0));
        lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, LIB_TRUE, 1));
        lib_test_assert(kvm_window_test_count == (i + 1u) * 2u && kvm_window_test_window.base.hotkey_matcher.held_count == 1u);
        for (lib_u32 repeat = 0u; repeat < 2u; ++repeat) {
            lib_window_test_keyboard_unfocus(i != 0u);
            lib_test_assert(kvm_window_test_resets == i * 2u + repeat + 1u && kvm_window_test_failures == 0u);
            lib_test_assert(kvm_window_test_count == (i + 1u) * 2u && kvm_window_test_window.base.hotkey_matcher.held_count == 0u);
        }
    }
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
}
static lib_base_sync_event *kvm_window_test_start_race, *kvm_window_test_finished;
static lib_status kvm_window_test_publish_status;
static void kvm_window_test_publish(void *unused, const lib_base_sync_task *task)
{
    (void)unused; (void)task;
    lib_test_assert(lib_base_sync_event_wait(kvm_window_test_start_race, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    kvm_window_test_publish_status = kvm_fixtures_test_window_frame(&kvm_window_test_window, kvm_window_test_frames, &kvm_window_test_frame.frame);
    lib_test_assert(lib_base_sync_event_signal(kvm_window_test_finished) == LIB_STATUS_OK);
}
static void kvm_window_test_enqueue_title(void *unused, const lib_base_sync_task *task)
{
    (void)unused; (void)task;
    lib_test_assert(kvm_window_set_title(&kvm_window_test_window, "independent") == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(kvm_window_test_finished) == LIB_STATUS_OK);
}
int main(void)
{
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_window_frame_storage),
        kvm_base_window_frame_retire, &kvm_window_test_frames) == LIB_STATUS_OK);
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_WINDOW_CLOSE };
    kvm_base_component_control taken;
    kvm_window_test_frozen_prefix_replay();
    kvm_window_test_frozen_reset();
    kvm_window_test_rejected_reset();
    kvm_window_test_focus_reset();
    kvm_window_test_initialize();
    kvm_window_test_context.mode.frozen = LIB_TRUE;
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(kvm_window_emit_normalized(&kvm_window_test_context, &event));
    lib_test_assert(kvm_window_test_count == 1 && kvm_window_test_delivered[0].type == KVM_TYPES_EVENT_WINDOW_CLOSE);
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 0, 0));
    lib_test_assert(kvm_window_test_count == 1); /* mismatch replay also uses the frozen filter */
    kvm_window_emit_mouse(&kvm_window_test_context, 1, 1, 0, 0, LIB_FALSE);
    lib_test_assert(kvm_window_test_count == 1);
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(kvm_window_test_key(LIB_KEY_ALT, 0x38, 1, 3));
    lib_test_assert(kvm_window_test_key('P', 0x19, 1, 3));
    lib_test_assert(kvm_window_test_count == 2 && kvm_window_test_delivered[1].type == KVM_TYPES_EVENT_HOTKEY);
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);

    kvm_window_test_initialize();
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    kvm_window_emit_mouse(&kvm_window_test_context, 1, 1, 0, 0, LIB_FALSE);
    lib_test_assert(kvm_window_test_count == 1 && kvm_window_test_delivered[0].type == KVM_TYPES_EVENT_MOUSE);
    lib_test_assert(kvm_window_test_key(LIB_KEY_ALT, 0x38, 1, 3));
    lib_test_assert(kvm_window_test_key('P', 0x19, 1, 3));
    lib_test_assert(kvm_window_test_key('P', 0x19, 0, 3));
    lib_test_assert(kvm_window_test_key(LIB_KEY_ALT, 0x38, 0, 1));
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 0, 0));
    lib_test_assert(kvm_window_test_count == 2 && kvm_window_test_delivered[1].type == KVM_TYPES_EVENT_HOTKEY);
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);

    kvm_window_test_initialize();
    lib_test_assert(kvm_window_test_key(LIB_KEY_CONTROL, 0x1d, 1, 1));
    lib_test_assert(kvm_window_test_key(LIB_KEY_ALT, 0x38, 1, 3));
    kvm_window_test_reject_at = 2;
    lib_test_assert(!kvm_window_test_key('A', 0x1e, 1, 3));
    lib_test_assert(kvm_window_test_count == 1 && kvm_window_test_delivered[0].data.key.key == LIB_KEY_CONTROL);
    lib_test_assert(kvm_window_test_window.base.hotkey_matcher.held_count == 0);
    lib_test_assert(!kvm_window_test_key('B', 0x30, 1, 0));
    lib_test_assert(kvm_window_test_attempts == 2 && kvm_window_test_count == 1);
    lib_test_assert(kvm_fixtures_test_window_frame(&kvm_window_test_window, kvm_window_test_frames, &kvm_window_test_frame.frame) == LIB_STATUS_INVALID_STATE);
    kvm_base_component_retire(&kvm_window_test_window.base, LIB_STATUS_OK);
    lib_test_assert(kvm_window_test_failures == 1 && kvm_window_test_count == 1 && kvm_window_test_retirements == 1u);
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);

    kvm_window_test_initialize();
    lib_test_assert(kvm_window_set_title(&kvm_window_test_window, "first") == LIB_STATUS_OK);
    lib_test_assert(kvm_fixtures_test_window_frame(&kvm_window_test_window, kvm_window_test_frames, &kvm_window_test_frame.frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_request_stop(&kvm_window_test_window.base) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_request_stop(&kvm_window_test_window.base) == LIB_STATUS_OK);
    lib_test_assert(kvm_fixtures_test_window_frame(&kvm_window_test_window, kvm_window_test_frames, &kvm_window_test_frame.frame) == LIB_STATUS_INVALID_STATE);
    /* Call mailbox API so ordinary rejected control does not add a failure report. */
    kvm_base_component_control title = { .kind = KVM_WINDOW_CONTROL_SET_TITLE };
    lib_test_assert(kvm_base_component_mailboxes_enqueue_control(&kvm_window_test_window.base.mailboxes, &title) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_base_component_mailboxes_take_control(&kvm_window_test_window.base.mailboxes, &taken) == KVM_BASE_CONTROL_READY);
    lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_TITLE);
    lib_test_assert(kvm_base_component_mailboxes_take_control(&kvm_window_test_window.base.mailboxes, &taken) ==
        KVM_BASE_CONTROL_CLOSED);
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
    /* A held frame-copy lock must not block control producer/consumer. */
    kvm_window_test_initialize();
    lib_base_sync_mutex_lock(kvm_window_test_window.base.mailboxes.frame_lock);
    lib_base_sync_task *thread;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &kvm_window_test_finished) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(kvm_window_test_enqueue_title, LIB_NULL, &thread) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(kvm_window_test_finished, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(kvm_base_component_mailboxes_take_control(&kvm_window_test_window.base.mailboxes, &taken) == KVM_BASE_CONTROL_READY);
    lib_test_assert(taken.kind == KVM_WINDOW_CONTROL_SET_TITLE);
    lib_base_sync_mutex_unlock(kvm_window_test_window.base.mailboxes.frame_lock);
    lib_test_assert(lib_base_sync_task_destroy(thread) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
    /* Either producer may win the admission lock, but no publish may commit
     * after closure. Repeat the public concurrent paths without sleeps. */
    for (lib_u32 i = 0; i != 32; ++i) {
        kvm_window_test_initialize();
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &kvm_window_test_start_race) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_create(kvm_window_test_publish, LIB_NULL, &thread) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_signal(kvm_window_test_start_race) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_component_request_stop(&kvm_window_test_window.base) == LIB_STATUS_OK);
        kvm_base_frame_exchange *stopped_frames = kvm_window_test_window.base.mailboxes.frames;
        lib_test_assert(lib_base_sync_event_wait(kvm_window_test_finished, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(kvm_window_test_publish_status == LIB_STATUS_OK || kvm_window_test_publish_status == LIB_STATUS_INVALID_STATE);
        lib_test_assert(kvm_window_test_window.base.mailboxes.frames == stopped_frames);
        lib_test_assert(kvm_fixtures_test_window_frame(&kvm_window_test_window, kvm_window_test_frames, &kvm_window_test_frame.frame) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(kvm_base_component_destroy(&kvm_window_test_window.base) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_destroy(thread) == LIB_STATUS_OK);
        lib_base_sync_event_destroy(kvm_window_test_start_race);
    }
    lib_base_sync_event_destroy(kvm_window_test_finished);
    kvm_base_frame_exchange_destroy(kvm_window_test_frames);
    kvm_base_window_frame_release(&kvm_window_test_frame);
    return 0;
}
