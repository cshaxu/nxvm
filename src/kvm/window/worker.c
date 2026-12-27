#include "kvm/window/presentation.h"
#include "lib/types/atomic_interface.h"
#include "kvm/base/mailbox_interface.h"
#include "lib/types/memory_interface.h"

/* kvm-base has already attributed and matched this event.  Frozen Window
 * consumes ordinary matcher output, including mismatch replay, but continues
 * to forward the copied registered-hotkey event to the application sink. */
static lib_bool kvm_window_deliver_normalized(void *opaque,
    const kvm_types_input_event *event)
{
    kvm_window_state *context = (kvm_window_state *)opaque;

    if (!kvm_window_running(context)) return LIB_FALSE;
    if (context->mode.frozen != LIB_FALSE &&
        (event->type == KVM_TYPES_EVENT_KEY ||
         event->type == KVM_TYPES_EVENT_MOUSE)) return LIB_TRUE;
    return context->component->base.delivery.input_sink(
        context->component->base.delivery.input_context, event);
}

lib_bool kvm_window_emit_normalized(void *opaque, const kvm_types_input_event *event)
{
    kvm_window_state *context = (kvm_window_state *)opaque;

    return kvm_base_component_emit_to(&context->component->base, event,
        kvm_window_deliver_normalized, context, context->mode.frozen == LIB_FALSE);
}

lib_base_keyboard_result kvm_window_key(void *opaque, const lib_base_keyboard_record *record)
{
    kvm_window_state *state = opaque;
    return kvm_base_keyboard_submit_record(&state->keyboard_normalizer,
        record, kvm_window_emit_normalized, state);
}

static lib_bool kvm_window_start_cursor(kvm_window_state *state)
{
    return state->mode.frozen || lib_window_timer(state->window, KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS);
}

lib_status kvm_window_worker_prepare(void *opaque, lib_bool *out_activate)
{
    kvm_window_state *state = opaque;
    *out_activate = !state->mode.frozen;
    if (!lib_window_title(state->window, state->component->initial_title) ||
        (state->mode.fullscreen && !lib_window_set_fullscreen(state->window, LIB_TRUE)) ||
        !kvm_window_start_cursor(state)) return LIB_STATUS_IO_ERROR;
    return kvm_base_component_mailboxes_select_notify(&state->component->base.mailboxes,
        lib_window_notify, state->window);
}

static void kvm_window_capture(kvm_window_state *state)
{
    lib_status status = lib_window_capture(state->window);
    /* The desktop may decline focus or capture. */
    if (status != LIB_STATUS_OK && status != LIB_STATUS_INVALID_STATE)
        kvm_base_component_fail(&state->component->base, status);
}

static void kvm_window_auto_capture(kvm_window_state *state, kvm_window_mode before)
{
    if (kvm_window_should_capture(before, state->mode) && kvm_window_running(state))
        kvm_window_capture(state);
}

void kvm_window_shown(kvm_window_state *state)
{
    kvm_window_report_viewport(state);
    kvm_window_auto_capture(state, (kvm_window_mode){0});
}

void kvm_window_request_close(kvm_window_state *state)
{
    const kvm_types_input_event event = { .type = KVM_TYPES_EVENT_WINDOW_CLOSE };
    kvm_window_drop_capture(state);
    (void)kvm_window_emit_normalized(state, &event);
}

lib_bool kvm_window_reset_input(kvm_window_state *state)
{
    if (!kvm_base_component_reset_input(&state->component->base)) return LIB_FALSE;
    state->keyboard_normalizer = (lib_base_keyboard_decoder){0};
    return LIB_TRUE;
}

static void kvm_window_withdraw_viewport(kvm_window *window)
{
    lib_base_sync_mutex_lock(window->base.mailboxes.control_lock);
    window->viewport_pending = LIB_FALSE;
    window->viewport.width = 0u;
    lib_base_sync_mutex_unlock(window->base.mailboxes.control_lock);
}

void kvm_window_report_viewport(kvm_window_state *context)
{
    kvm_window *window = context->component;
    kvm_types_window_viewport current;
    if (context->mode.frozen || kvm_window_constrains_sizing(context) ||
        !lib_window_viewport(context->window, &current.width, &current.height, &current.dpi)) return;
    kvm_types_window_viewport *last = &window->viewport;
    /* Only this thread writes the snapshot. The reader clears pending. */
    if (last->width == current.width && last->height == current.height && last->dpi == current.dpi) return;
    lib_base_sync_mutex_lock(window->base.mailboxes.control_lock);
    current.revision = last->revision + 1u;
    *last = current;
    lib_bool notify = !window->viewport_pending;
    window->viewport_pending = LIB_TRUE;
    lib_base_sync_mutex_unlock(window->base.mailboxes.control_lock);
    if (notify) {
        const kvm_types_input_event event = { .type = KVM_TYPES_EVENT_WINDOW_VIEWPORT_CHANGED };
        (void)kvm_window_emit_normalized(context, &event);
    }
}

static lib_bool kvm_window_set_frozen_state(kvm_window_state *context, lib_bool frozen)
{
    if (context->mode.frozen == frozen) return LIB_TRUE;
    if (frozen) {
        kvm_window_drop_capture(context);
        if (!kvm_window_reset_input(context)) return LIB_FALSE;
    } else {
        if (!lib_window_focus(context->window)) return LIB_FALSE;
        context->keyboard_normalizer = (lib_base_keyboard_decoder){0};
        kvm_window_reset_blink(context);
    }
    context->mode.frozen = frozen;
    if (frozen) kvm_window_withdraw_viewport(context->component);
    else kvm_window_report_viewport(context);
    if (!lib_window_timer(context->window, frozen ? 0u : KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS)) {
        kvm_base_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    return lib_window_damage(context->window, LIB_NULL);
}

static lib_status kvm_window_set_fullscreen_state(kvm_window_state *state, lib_bool fullscreen)
{
    if (state->mode.fullscreen == fullscreen) return LIB_STATUS_OK;
    /* Native placement sends synchronous size messages. Both transitions
     * need adaptive layout until the windowed placement has settled. */
    state->mode.fullscreen = LIB_TRUE;
    if (!lib_window_set_fullscreen(state->window, fullscreen)) {
        state->mode.fullscreen = !fullscreen;
        return LIB_STATUS_IO_ERROR;
    }
    state->mode.fullscreen = fullscreen;
    if (!fullscreen) kvm_window_resize_client(state, LIB_TRUE);
    if (kvm_window_adaptive(state->component, state->mode)) kvm_window_report_viewport(state);
    else kvm_window_withdraw_viewport(state->component);
    return LIB_STATUS_OK;
}

lib_bool kvm_window_consume_mailboxes(kvm_window_state *context)
{
    kvm_base_component_control control;

    while (kvm_base_component_take_control(&context->component->base, &control)) {
        lib_status status = LIB_STATUS_OK;
        const kvm_window_mode before = context->mode;
        switch (control.kind) {
        case KVM_WINDOW_CONTROL_SET_TITLE:
            if (!lib_window_title(context->window, (char *)control.payload))
                status = LIB_STATUS_IO_ERROR;
            break;
        case KVM_WINDOW_CONTROL_SET_FROZEN:
            if (!kvm_window_set_frozen_state(context, control.payload[0])) return LIB_FALSE;
            break;
        case KVM_WINDOW_CONTROL_RELEASE_MOUSE:
            kvm_window_drop_capture(context);
            break;
        case KVM_WINDOW_CONTROL_SET_FULLSCREEN:
            status = kvm_window_set_fullscreen_state(context, control.payload[0]);
            break;
        case KVM_BASE_COMPONENT_CONTROL_REQUEST_ACK:
            kvm_window_consume_frame(context);
            kvm_base_component_acknowledge(&context->component->base, LIB_STATUS_OK);
            break;
        default:
            status = LIB_STATUS_INVALID_ARGUMENT;
        }
        if (status != LIB_STATUS_OK) {
            kvm_base_component_fail(&context->component->base, status);
            return LIB_FALSE;
        }
        kvm_window_auto_capture(context, before);
    }
    kvm_window_consume_frame(context);
    return kvm_window_running(context);
}

static lib_i32 kvm_window_mouse_clamp(lib_i64 value)
{
    return value > LIB_INT32_MAX ? LIB_INT32_MAX :
        value < LIB_INT32_MIN ? LIB_INT32_MIN : (lib_i32)value;
}

void kvm_window_emit_mouse(kvm_window_state *context,
    lib_i32 dx, lib_i32 dy, lib_i32 wheel_x, lib_i32 wheel_y, lib_bool double_click)
{
    kvm_types_input_event event = { 0 };

    event.type = KVM_TYPES_EVENT_MOUSE;
    event.data.mouse.delta_x = dx;
    event.data.mouse.delta_y = dy;
    event.data.mouse.relative = LIB_TRUE;
    event.data.mouse.buttons = context->mouse_buttons;
    event.data.mouse.double_click = double_click;
    event.data.mouse.wheel_x = wheel_x;
    event.data.mouse.wheel_y = wheel_y;
    (void)kvm_window_emit_normalized(context, &event);
}

void kvm_window_flush_mouse(kvm_window_state *context)
{
    if (!context->mouse_delivery_posted) return;
    context->mouse_delivery_posted = LIB_FALSE;
    kvm_window_emit_mouse(context,
        kvm_window_mouse_clamp(context->pending_mouse_dx),
        kvm_window_mouse_clamp(context->pending_mouse_dy), 0, 0, LIB_FALSE);
    context->pending_mouse_dx = 0;
    context->pending_mouse_dy = 0;
}

lib_bool kvm_window_queue_mouse(kvm_window_state *context, lib_i32 dx, lib_i32 dy)
{
    context->pending_mouse_dx += dx;
    context->pending_mouse_dy += dy;
    if (context->mouse_delivery_posted) return LIB_FALSE;
    context->mouse_delivery_posted = LIB_TRUE;
    return LIB_TRUE;
}

static void kvm_window_reset_mouse(kvm_window_state *context)
{
    kvm_window_flush_mouse(context);
    kvm_window_reset_motion(context);
    if (!context->mouse_buttons) return;
    context->mouse_buttons = 0;
    if (kvm_window_running(context)) kvm_window_emit_mouse(context, 0, 0, 0, 0, LIB_FALSE);
}

static void kvm_window_release_capture(kvm_window_state *state)
{
    if (lib_window_release(state->window) != LIB_STATUS_OK)
        kvm_base_component_fail(&state->component->base, LIB_STATUS_IO_ERROR);
}

void kvm_window_drop_capture(kvm_window_state *state)
{
    kvm_window_reset_mouse(state);
    kvm_window_release_capture(state);
}

void kvm_window_lose_focus(kvm_window_state *state)
{
    kvm_window_reset_mouse(state);
    if (!kvm_window_keep_capture_on_unfocus(state->component, state->mode))
        kvm_window_release_capture(state);
    (void)kvm_window_reset_input(state);
}

void kvm_window_button(void *opaque, lib_bool captured,
    lib_u32 button, lib_bool pressed, lib_bool double_click)
{
    kvm_window_state *context = opaque;
    if (!kvm_window_accepts_content(context)) return;
    /* The first click captures the host mouse. Only release a guest-visible press. */
    if (!captured) {
        if (pressed) kvm_window_capture(context);
        return;
    }
    if (!pressed && !(context->mouse_buttons & button)) return;
    kvm_window_flush_mouse(context);
    if (pressed) context->mouse_buttons |= button;
    else context->mouse_buttons &= ~button;
    kvm_window_emit_mouse(context, 0, 0, 0, 0, double_click);
}

void kvm_window_wheel(void *opaque, lib_bool captured, lib_i32 x, lib_i32 y)
{
    kvm_window_state *state = opaque;
    if (!captured || !kvm_window_accepts_content(state)) return;
    kvm_window_flush_mouse(state);
    kvm_window_emit_mouse(state, 0, 0, x, y, LIB_FALSE);
}

lib_bool kvm_window_cursor_visible(const kvm_window_state *context)
{
    if (context->frame == LIB_NULL) return LIB_FALSE;
    if (context->frame->text == LIB_NULL) return LIB_FALSE;
    const kvm_types_text_frame *text = context->frame->text;
    return (text->cursor_mode == KVM_TYPES_CURSOR_SOURCE ? text->cursor_phase :
            text->cursor_mode == KVM_TYPES_CURSOR_HOST && context->cursor_blink_visible);
}

void kvm_window_reset_blink(kvm_window_state *state)
{
    state->cursor_blink_visible = LIB_TRUE;
    state->cursor_blink_due = lib_window_ticks() + KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS;
}

lib_bool kvm_window_tick_cursor(kvm_window_state *context, lib_u32 now)
{
    lib_u32 periods;

    /* Stopping the timer does not remove an already queued tick. The frozen/due guards
     * also prevent an old tick from advancing a newly unfrozen phase early. */
    if (!kvm_window_running(context) || context->mode.frozen ||
        context->frame == LIB_NULL || context->frame->text == LIB_NULL ||
        context->frame->graphics != LIB_NULL ||
        context->frame->text->cursor_mode != KVM_TYPES_CURSOR_HOST ||
        (lib_i32)(now - context->cursor_blink_due) < 0)
        return LIB_FALSE;
    periods = (now - context->cursor_blink_due) / KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS + 1u;
    if ((periods & 1u) != 0u)
        context->cursor_blink_visible = context->cursor_blink_visible == LIB_FALSE;
    context->cursor_blink_due += periods * KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS;
    return LIB_TRUE;
}

void kvm_window_consume_frame(kvm_window_state *context)
{
    lib_window_rect old_cursor = {0}, new_cursor = {0};
    const kvm_types_cursor_mode old_mode = context->frame == LIB_NULL || context->frame->graphics ?
        KVM_TYPES_CURSOR_DISABLED : context->frame->text->cursor_mode;
    lib_bool old_visible = kvm_window_cursor_visible(context) &&
        kvm_window_display_cursor(context, &old_cursor);
    lib_bool new_visible;

    const kvm_types_window_frame *previous = context->frame;
    const kvm_types_window_frame *incoming;
    if (!kvm_window_running(context)) return;
    const void *displayed;
    incoming = kvm_base_component_mailboxes_take_frame(&context->component->base.mailboxes, &displayed);
    if (incoming == LIB_NULL) return;
    context->frame = incoming;
    if (!context->frame->graphics && context->frame->text->cursor_mode == KVM_TYPES_CURSOR_HOST &&
        old_mode != KVM_TYPES_CURSOR_HOST) {
        kvm_window_reset_blink(context);
        if (!kvm_window_start_cursor(context)) {
            kvm_base_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
            goto failed;
        }
    }
    if (!kvm_window_present(context, incoming, displayed)) goto failed;
    new_visible = kvm_window_cursor_visible(context) &&
        kvm_window_display_cursor(context, &new_cursor);
    /* Equal outer bounds can still contain different split spans. */
    if (old_visible != new_visible || (old_visible &&
        (lib_memory_compare(&old_cursor, &new_cursor, sizeof(old_cursor)) != 0 ||
         previous->text->font_height != incoming->text->font_height ||
         lib_memory_compare(previous->text->cursor, incoming->text->cursor,
             sizeof(previous->text->cursor)) != 0))) {
        if (old_visible && !lib_window_damage(context->window, &old_cursor)) goto failed;
        if (new_visible && !lib_window_damage(context->window, &new_cursor)) goto failed;
    }
    kvm_base_component_mailboxes_finish_frame(&context->component->base.mailboxes, LIB_TRUE);
    return;
failed:
    context->frame = previous;
    kvm_base_component_mailboxes_finish_frame(&context->component->base.mailboxes, LIB_FALSE);
}
