#include "retirement_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/window/window.h"
#include "kvm/window/render.h"
#include "../../lib/window/retirement_interface.h"

static kvm_base_frame_exchange *kvm_window_test_frames;
static lib_i32 kvm_window_test_scenario, kvm_window_test_retired, kvm_window_test_failures, kvm_window_test_ordinary, kvm_window_test_closes;
static lib_u32 kvm_window_test_input_resets;
static lib_status kvm_window_test_select_notify(kvm_base_component_mailboxes *mailboxes,
    kvm_base_mailbox_notify_fn notify_fn, void *context)
{
    return kvm_window_test_scenario==23 ? LIB_STATUS_INVALID_STATE :
        kvm_base_component_mailboxes_select_notify(mailboxes,notify_fn,context);
}
#define kvm_base_component_mailboxes_select_notify kvm_window_test_select_notify
static void kvm_window_test_checked_fail(kvm_base_component *component, lib_status status)
{
    kvm_base_component_fail(component, status);
    lib_test_assert(kvm_base_component_mailboxes_publish_frame(&component->mailboxes, kvm_window_test_frames) ==
        LIB_STATUS_INVALID_STATE);
    kvm_base_component_control title = { .kind = KVM_WINDOW_CONTROL_SET_TITLE };
    lib_test_assert(kvm_base_component_mailboxes_enqueue_control(&component->mailboxes, &title) ==
        LIB_STATUS_INVALID_STATE);
}
#define kvm_base_component_fail kvm_window_test_checked_fail
#include "kvm/window/worker.c"
#include "kvm/window/events.c"
#undef kvm_base_component_fail

void kvm_window_test_text_raster(void)
{
    lib_window *context = lib_window_test_retirement_raster(LIB_FALSE);
    kvm_types_window_frame_storage storage = {0};
    lib_bool valid = LIB_FALSE;
    lib_window_rect damage;
    lib_u32 pixels[68u * 8u * 16u];
    lib_test_assert(kvm_base_window_frame_prepare_text(&storage, 68u, 1u, 68u, LIB_TRUE) == LIB_STATUS_OK);
    kvm_types_text_frame *text = storage.data.text;
    text->text_palette[1] = 0xff0000u;
    text->text_palette[2] = 0x0000ffu;
    text->underline_row = 14u;
    text->cells[0] = kvm_base_text_character('A', 1u, KVM_TYPES_TEXT_NARROW);
    /* The first strip must stop before, never inside, a two-cell scalar. */
    text->cells[63] = kvm_base_text_character(0x4e2du, 0x121u, KVM_TYPES_TEXT_WIDE);
    text->cells[64] = kvm_base_text_character(0u, 0u, KVM_TYPES_TEXT_TAIL);
    text->cells[65] = kvm_base_text_character(0x1f642u, 1u, KVM_TYPES_TEXT_WIDE);
    text->cells[66] = kvm_base_text_character(0u, 0u, KVM_TYPES_TEXT_TAIL);
    text->cells[67] = kvm_base_text_glyph(256u, 2u);
    text->font->secondary[0] = 0x80u;
    lib_test_assert(kvm_base_window_frame_validate(&storage.frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_render_frame(&storage.frame, pixels, 544, 16, &valid, &damage, context));
    lib_u32 ink = 0u, paper = 0u;
    for (lib_size y = 0; y < 16; ++y) {
        lib_u32 *line = pixels + y * 544u;
        for (lib_size x = 0; x < 8; ++x) ink += line[x] == 0xff0000u;
        for (lib_size x = 8; x < 63u * 8u; ++x) lib_test_assert(!line[x]);
        for (lib_size x = 63u * 8u; x < 65u * 8u; ++x) {
            if (y == 14u) lib_test_assert(line[x] == 0xff0000u);
            paper += line[x] == 0x0000ffu;
        }
        for (lib_size x = 67u * 8u; x < 544u; ++x)
            lib_test_assert(line[x] == (!y && x == 67u * 8u ? 0x0000ffu : 0u));
    }
    lib_test_assert(ink && ink < 128u && paper);
    lib_test_assert(!kvm_window_render_frame(&storage.frame, pixels, 544, 16, &valid, &damage, context) && valid);
    lib_window_test_retirement_raster(LIB_TRUE);
    lib_test_assert(!kvm_window_render_frame(&storage.frame, pixels, 544, 16, &valid, &damage, context) && !valid);
    lib_window_test_retirement_raster(LIB_FALSE);
    lib_test_assert(kvm_window_render_frame(&storage.frame, pixels, 544, 16, &valid, &damage, context));
    lib_test_assert(damage.left == 0 && damage.right == 544 && damage.top == 0 && damage.bottom == 16);
    kvm_base_window_frame_release(&storage);
    lib_window_test_retirement_dispose_raster(context);
}

static lib_bool kvm_window_test_input(void *context, const kvm_types_input_event *event)
{
    (void)context;
    lib_test_assert(event->origin.source == KVM_TYPES_INPUT_WINDOW && event->origin.identity != 0u);
    if (event->type == KVM_TYPES_EVENT_INPUT_RESET) {
        ++kvm_window_test_input_resets;
        return LIB_TRUE;
    }
    if (kvm_window_test_scenario == 7 && event->type == KVM_TYPES_EVENT_KEY) { ++kvm_window_test_ordinary; return LIB_FALSE; }
    if (kvm_window_test_scenario == 8 && event->type == KVM_TYPES_EVENT_WINDOW_CLOSE) { ++kvm_window_test_closes; return LIB_TRUE; }
    lib_test_assert(event->type == KVM_TYPES_EVENT_SOURCE_RETIRED);
    ++kvm_window_test_retired;
    return kvm_window_test_scenario < 5 || kvm_window_test_scenario >= 7;
}
static void kvm_window_test_failed(void *context, lib_u64 identity, lib_status status)
{
    (void)context;
    lib_test_assert(identity != 0u && status == LIB_STATUS_IO_ERROR);
    ++kvm_window_test_failures;
}
static void kvm_window_test_input_scenario(void *state)
{
    kvm_window_state *ctx = state;
    kvm_types_input_event key = { .type = KVM_TYPES_EVENT_KEY };
    key.data.key.pressed = LIB_TRUE; key.data.key.scan_code = 0x1d;
    key.data.key.key = kvm_window_test_scenario == 7 ? 'A' : LIB_KEY_CONTROL;
    key.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL;
    if (kvm_window_test_scenario == 7) {
        lib_test_assert(!kvm_window_emit_normalized(ctx, &key));
        lib_test_assert(!kvm_window_emit_normalized(ctx, &key));
    } else {
        lib_test_assert(kvm_window_emit_normalized(ctx, &key));
        lib_window_test_retirement_close();
        key.data.key.pressed = LIB_FALSE;
        lib_test_assert(kvm_window_emit_normalized(ctx, &key));
        lib_test_assert(kvm_base_component_request_stop(&ctx->component->base) == LIB_STATUS_OK);
    }
}
typedef struct kvm_window_test_delayed_destroy_context {
    kvm_window *window;
    lib_base_sync_event *entered;
    lib_base_sync_event *done;
    lib_status status;
} kvm_window_test_delayed_destroy_context;

static void kvm_window_test_delayed_destroy_task(void *opaque, const lib_base_sync_task *task)
{
    kvm_window_test_delayed_destroy_context *context = opaque;
    (void)task;
    lib_test_assert(lib_base_sync_event_signal(context->entered) == LIB_STATUS_OK);
    context->status = kvm_window_destroy(context->window);
    lib_test_assert(lib_base_sync_event_signal(context->done) == LIB_STATUS_OK);
}

void kvm_window_test_delayed_destroy(void)
{
    kvm_window_test_delayed_destroy_context context = { 0 };
    kvm_window_options options = { 0 };
    kvm_base_component_delivery callbacks = {0};
    lib_base_sync_task *thread;
    kvm_window_test_scenario = 24;
    lib_window_test_retirement_setup(kvm_window_test_scenario, kvm_window_test_input_scenario);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &context.entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &context.done) == LIB_STATUS_OK);
    kvm_window_test_retired = kvm_window_test_failures = kvm_window_test_ordinary = kvm_window_test_closes = 0;
    kvm_window_test_input_resets = 0u;
    callbacks.input_sink = kvm_window_test_input;
    callbacks.failure_sink = kvm_window_test_failed;
    lib_test_assert(kvm_window_create(&options, &callbacks, "delayed retirement proof", LIB_FALSE, &context.window) == LIB_STATUS_OK);
    lib_test_assert(lib_window_test_retirement_ready() == 1u);
    lib_test_assert(lib_base_sync_task_create(kvm_window_test_delayed_destroy_task, &context, &thread) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(context.entered, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_SIGNALED);
    /* Destroy must wait beyond the former five-second deadline. */
    lib_test_assert(lib_base_sync_event_wait(context.done, 5100u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_window_test_retirement_proceed();
    lib_test_assert(lib_base_sync_event_wait(context.done, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(context.status == LIB_STATUS_OK && kvm_window_test_retired == 1 && kvm_window_test_failures == 0);
    lib_test_assert(lib_base_sync_task_destroy(thread) == LIB_STATUS_OK);
    lib_base_sync_event_destroy(context.entered);
    lib_base_sync_event_destroy(context.done);
    lib_window_test_retirement_dispose();
}

kvm_window *kvm_window_test_start(lib_i32 fault, kvm_base_frame_exchange *exchange)
{
    kvm_window_test_scenario = fault;
    kvm_window_test_frames = exchange;
    kvm_window_options options = { 0 };
    kvm_base_component_delivery callbacks = {0};
    kvm_window *window = LIB_NULL;
    lib_window_test_retirement_setup(fault, kvm_window_test_input_scenario);
    kvm_window_test_retired = kvm_window_test_failures = kvm_window_test_ordinary = kvm_window_test_closes = 0;
    kvm_window_test_input_resets = 0u;
    callbacks.input_sink = kvm_window_test_input;
    callbacks.failure_sink = kvm_window_test_failed;
    const lib_bool frozen = kvm_window_test_scenario == 8 || kvm_window_test_scenario == 16;
    options.full_screen = kvm_window_test_scenario == 8;
    options.keep_mouse_capture_on_unfocus = kvm_window_test_scenario == 0;
    lib_test_assert(kvm_base_hotkey_registry_register(&options.component.hotkeys,
        &(kvm_base_hotkey_registration){ 'P',
            LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "toggle", LIB_FALSE }) == LIB_STATUS_OK);
    if (kvm_window_test_scenario==13 || kvm_window_test_scenario==15 || kvm_window_test_scenario==19 || kvm_window_test_scenario>=22) {
        lib_test_assert(kvm_window_create(&options, &callbacks, "retirement proof", frozen, &window)==
            (kvm_window_test_scenario==23 ? LIB_STATUS_INVALID_STATE : LIB_STATUS_IO_ERROR) && !window);
        lib_test_assert(kvm_window_test_retired==(kvm_window_test_scenario==19));
        lib_window_test_retirement_dispose();
        return LIB_NULL;
    }
    lib_test_assert(kvm_window_create(&options, &callbacks, "retirement proof", frozen, &window) == LIB_STATUS_OK);
    lib_test_assert(lib_window_test_retirement_ready() == (frozen ? 0u : 1u));
    lib_test_assert(lib_window_test_retirement_initial_popup() == options.full_screen);
    lib_test_assert(window->keep_mouse_capture_on_unfocus == options.keep_mouse_capture_on_unfocus);
    return window;
}

void kvm_window_test_retire(kvm_window *window)
{
    if (kvm_window_test_scenario == 0 || kvm_window_test_scenario == 5 || kvm_window_test_scenario==21)
        lib_test_assert(kvm_base_component_request_stop(&window->base) == LIB_STATUS_OK);
    if (kvm_window_test_scenario==16) lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==LIB_STATUS_OK);
    if (kvm_window_test_scenario==17) lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE)==LIB_STATUS_OK);
    lib_window_test_retirement_proceed();
    lib_window_test_retirement_wait(window->worker.window);
    lib_test_assert(kvm_window_test_retired == 1);
    lib_test_assert(kvm_window_test_failures == (kvm_window_test_scenario != 0 && kvm_window_test_scenario != 8));
    if (kvm_window_test_scenario == 17) lib_test_assert(kvm_window_test_input_resets != 0u);
    lib_test_assert(kvm_window_test_ordinary == (kvm_window_test_scenario == 7) && kvm_window_test_closes == (kvm_window_test_scenario == 8));
}

void kvm_window_test_closed(void)
{
    lib_test_assert(kvm_window_test_retired == 1);
    lib_window_test_retirement_dispose();
}
