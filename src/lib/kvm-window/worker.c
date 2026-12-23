#include "lib/kvm-window/worker.h"
#include "lib/types/atomic_interface.h"
#include "lib/kvm-base/mailbox_interface.h"
#include "lib/types/memory_interface.h"

/* kvm-base has already attributed and matched this event.  Frozen Window
 * consumes ordinary matcher output, including mismatch replay, but continues
 * to forward the copied registered-hotkey event to the application sink. */
static lib_bool kvm_window_deliver_normalized(void *opaque,
    const kvm_input_event *event)
{
    kvm_window_state *context = (kvm_window_state *)opaque;

    if (!kvm_window_running(context) || event == LIB_NULL) return LIB_FALSE;
    if (context->mode.frozen != LIB_FALSE &&
        (event->type == KVM_EVENT_KEY || event->type == KVM_EVENT_TEXT ||
         event->type == KVM_EVENT_MOUSE)) return LIB_TRUE;
    return context->component->base.input_sink(
        context->component->base.input_context, event);
}

lib_bool kvm_window_emit_normalized(void *opaque, const kvm_input_event *event)
{
    kvm_window_state *context = (kvm_window_state *)opaque;

    if (!kvm_window_running(context)) return LIB_FALSE;
    return kvm_component_emit_to(&context->component->base, event,
        kvm_window_deliver_normalized, context, context->mode.frozen == LIB_FALSE);
}

void kvm_window_request_close(kvm_window_state *state)
{
    const kvm_input_event event = { .type = KVM_EVENT_WINDOW_CLOSE };
    kvm_window_drop_capture(state);
    (void)kvm_window_emit_normalized(state, &event);
}

lib_bool kvm_window_reset_input(kvm_window_state *state)
{
    if (!kvm_window_running(state)) return LIB_FALSE;
    if (!kvm_component_reset_input(&state->component->base)) return LIB_FALSE;
    lib_memory_set(&state->keyboard_normalizer, 0,
        sizeof(state->keyboard_normalizer));
    return LIB_TRUE;
}

lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source_identity,
    kvm_window_viewport *out_viewport)
{
    if (!window || !out_viewport || window->base.source_identity != source_identity)
        return LIB_FALSE;
    kvm_window_state *state = window->worker_state;
    kvm_window_platform_lock_viewport(state);
    lib_bool pending = state->viewport_pending;
    if (pending) {
        *out_viewport = state->viewport;
        state->viewport_pending = LIB_FALSE;
    }
    kvm_window_platform_unlock_viewport(state);
    return pending;
}

static void kvm_window_withdraw_viewport(kvm_window_state *context)
{
    kvm_window_platform_lock_viewport(context);
    context->viewport_pending = LIB_FALSE;
    context->viewport.width = 0u;
    kvm_window_platform_unlock_viewport(context);
}

void kvm_window_report_viewport(kvm_window_state *context)
{
    kvm_window_viewport current;
    if (context->mode.frozen || !kvm_window_platform_viewport(context, &current)) return;
    kvm_window_viewport *last = &context->viewport;
    /* Only this thread writes the snapshot. The reader clears pending. */
    if (last->width == current.width && last->height == current.height && last->dpi == current.dpi) return;
    kvm_window_platform_lock_viewport(context);
    current.revision = last->revision + 1u;
    *last = current;
    lib_bool notify = !context->viewport_pending;
    context->viewport_pending = LIB_TRUE;
    kvm_window_platform_unlock_viewport(context);
    if (notify) {
        const kvm_input_event event = { .type = KVM_EVENT_WINDOW_VIEWPORT_CHANGED };
        (void)kvm_window_emit_normalized(context, &event);
    }
}

static lib_bool kvm_window_set_frozen_state(kvm_window_state *context, lib_bool frozen)
{
    if (context->mode.frozen == frozen) return LIB_TRUE;
    if (frozen) {
        kvm_window_drop_capture(context);
        if (!kvm_window_running(context)) return LIB_FALSE;
        if (!kvm_window_reset_input(context)) return LIB_FALSE;
    } else {
        if (!kvm_window_platform_focus(context)) return LIB_FALSE;
        kvm_window_reset_blink(context);
    }
    context->mode.frozen = frozen;
    if (kvm_window_adaptive(context->component, context->mode)) {
        if (frozen) kvm_window_withdraw_viewport(context);
        else kvm_window_report_viewport(context);
    }
    return kvm_window_platform_refresh(context);
}

lib_bool kvm_window_consume_mailboxes(kvm_window_state *context)
{
    kvm_component_control control;

    while (kvm_window_running(context) &&
        kvm_component_mailboxes_take_control(&context->component->base.mailboxes,
            &control)) {
        lib_status status = LIB_STATUS_OK;
        const kvm_window_mode before = context->mode;
        switch (control.kind) {
        case KVM_COMPONENT_CONTROL_STOP:
            lib_atomic_i32_store_explicit(&context->component->base.stopping, 1,
                LIB_MEMORY_ORDER_RELEASE);
            return LIB_FALSE;
        case KVM_WINDOW_CONTROL_SET_TITLE:
            if (!lib_memory_find(control.payload, '\0', KVM_WINDOW_TITLE_CAPACITY))
                status = LIB_STATUS_INVALID_ARGUMENT;
            else if (!kvm_window_platform_title(context, (char *)control.payload))
                status = LIB_STATUS_IO_ERROR;
            break;
        case KVM_WINDOW_CONTROL_SET_FROZEN:
            if (control.payload[0] > 1u) status = LIB_STATUS_INVALID_ARGUMENT;
            else if (!kvm_window_set_frozen_state(context, control.payload[0])) return LIB_FALSE;
            break;
        case KVM_WINDOW_CONTROL_RELEASE_MOUSE:
            kvm_window_drop_capture(context);
            break;
        case KVM_WINDOW_CONTROL_SET_FULLSCREEN:
            if (context->mode.fullscreen == control.payload[0]) break;
            if (!kvm_window_platform_fullscreen(context)) status = LIB_STATUS_IO_ERROR;
            else {
                if (kvm_window_adaptive(context->component, context->mode)) kvm_window_report_viewport(context);
                else kvm_window_withdraw_viewport(context);
            }
            break;
        case KVM_WINDOW_CONTROL_REQUEST_ACK: {
            const kvm_input_event ack = { .type = KVM_EVENT_WINDOW_ACK };
            kvm_window_consume_frame(context);
            (void)kvm_window_emit_normalized(context, &ack);
            break;
        }
        default:
            status = LIB_STATUS_INVALID_ARGUMENT;
        }
        if (status != LIB_STATUS_OK) {
            kvm_component_fail(&context->component->base, status);
            return LIB_FALSE;
        }
        if (kvm_window_should_capture(before, context->mode))
            kvm_window_platform_capture(context);
    }
    return kvm_window_running(context);
}

lib_bool kvm_window_scaled_size(lib_u32 *width, lib_u32 *height, lib_u32 pixels, lib_u32 source)
{
    lib_u64 w = ((lib_u64)*width * pixels + source / 2u) / source;
    lib_u64 h = ((lib_u64)*height * pixels + source / 2u) / source;
    if (w > LIB_INT32_MAX || h > LIB_INT32_MAX) return LIB_FALSE;
    *width = w ? (lib_u32)w : 1u;
    *height = h ? (lib_u32)h : 1u;
    return LIB_TRUE;
}

void kvm_window_remember_scale(kvm_window_state *state, lib_i32 pixels,
    lib_u32 source, lib_bool initial)
{
    /* A native minimum is not an initial user-selected enlargement. */
    state->scale_pixels = initial && (lib_u32)pixels > source ? source : (lib_u32)pixels;
    state->scale_source = source;
}

void kvm_window_center_display(kvm_window_rect *display, lib_i32 width, lib_i32 height)
{
    if (display->right > width) display->left = (display->right - width) / 2;
    if (display->bottom > height) display->top = (display->bottom - height) / 2;
}

static lib_i32 kvm_window_mouse_clamp(lib_i64 value)
{
    return value > LIB_INT32_MAX ? LIB_INT32_MAX :
        value < LIB_INT32_MIN ? LIB_INT32_MIN : (lib_i32)value;
}

void kvm_window_emit_mouse(kvm_window_state *context,
    lib_i32 dx, lib_i32 dy, lib_u32 buttons)
{
    kvm_input_event event = { 0 };

    event.type = KVM_EVENT_MOUSE;
    event.data.mouse.delta_x = dx;
    event.data.mouse.delta_y = dy;
    event.data.mouse.relative = LIB_TRUE;
    event.data.mouse.buttons = buttons;
    (void)kvm_window_emit_normalized(context, &event);
}

void kvm_window_flush_mouse(kvm_window_state *context)
{
    if (!context->mouse_delivery_posted) return;
    context->mouse_delivery_posted = LIB_FALSE;
    kvm_window_emit_mouse(context,
        kvm_window_mouse_clamp(context->pending_mouse_dx),
        kvm_window_mouse_clamp(context->pending_mouse_dy),
        context->pending_mouse_buttons);
    context->pending_mouse_dx = 0;
    context->pending_mouse_dy = 0;
}

lib_bool kvm_window_queue_mouse(kvm_window_state *context, lib_i32 dx, lib_i32 dy)
{
    context->pending_mouse_dx += dx;
    context->pending_mouse_dy += dy;
    context->pending_mouse_buttons =
        (context->left_button ? BASE_MOUSE_BUTTON_LEFT : 0u) |
        (context->right_button ? BASE_MOUSE_BUTTON_RIGHT : 0u);
    if (context->mouse_delivery_posted) return LIB_FALSE;
    context->mouse_delivery_posted = LIB_TRUE;
    return LIB_TRUE;
}

static void kvm_window_release_buttons(kvm_window_state *context)
{
    kvm_window_flush_mouse(context);
    /* left/right_button is content state only. A real content press must never
     * survive a host capture release, whereas the host-only capture gesture
     * leaves both bits clear and therefore emits nothing here. */
    lib_bool notify_release = (context->left_button || context->right_button) &&
        kvm_window_running(context);
    context->left_button = LIB_FALSE;
    context->right_button = LIB_FALSE;
    if (notify_release) kvm_window_emit_mouse(context, 0, 0, 0u);
}

void kvm_window_drop_capture(kvm_window_state *state)
{
    kvm_window_release_buttons(state);
    kvm_window_platform_release(state);
}

void kvm_window_lose_focus(kvm_window_state *state)
{
    kvm_window_release_buttons(state);
    if (!kvm_window_keep_capture_on_unfocus(state->component, state->mode))
        kvm_window_platform_release(state);
    (void)kvm_window_reset_input(state);
}

void kvm_window_button(kvm_window_state *context, lib_bool captured,
    lib_bool *button, lib_bool pressed)
{
    if (!kvm_window_accepts_content(context)) return;
    /* The first click captures the host mouse. Only release a guest-visible press. */
    if (!captured) {
        if (pressed) kvm_window_platform_capture(context);
        return;
    }
    if (!pressed && !*button) return;
    kvm_window_flush_mouse(context);
    *button = pressed;
    kvm_window_emit_mouse(context, 0, 0,
        (context->left_button ? BASE_MOUSE_BUTTON_LEFT : 0u) |
        (context->right_button ? BASE_MOUSE_BUTTON_RIGHT : 0u));
}

lib_bool kvm_window_cursor_visible(const kvm_window_state *context)
{
    if (context->frame == LIB_NULL) return LIB_FALSE;
    if (context->frame->text == LIB_NULL) return LIB_FALSE;
    const kvm_text_frame *text = &context->frame->text->base;
    return (text->cursor_mode == KVM_CURSOR_SOURCE ? text->cursor_phase :
            text->cursor_mode == KVM_CURSOR_HOST && context->cursor_blink_visible);
}

void kvm_window_reset_blink(kvm_window_state *state)
{
    state->cursor_blink_visible = LIB_TRUE;
    state->cursor_blink_due = kvm_window_platform_ticks() + KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS;
}

lib_bool kvm_window_tick_cursor(kvm_window_state *context, lib_u32 now)
{
    lib_u32 periods;

    /* Stopping the timer does not remove an already queued tick. The frozen/due guards
     * also prevent an old tick from advancing a newly unfrozen phase early. */
    if (!kvm_window_running(context) || context->mode.frozen ||
        context->frame == LIB_NULL || context->frame->text == LIB_NULL ||
        context->frame->graphics != LIB_NULL ||
        context->frame->text->base.cursor_mode != KVM_CURSOR_HOST ||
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
    kvm_window_rect old_cursor = {0}, new_cursor = {0};
    const kvm_cursor_mode old_mode = context->frame == LIB_NULL || context->frame->graphics ?
        KVM_CURSOR_DISABLED : context->frame->text->base.cursor_mode;
    lib_bool old_visible = kvm_window_cursor_visible(context) &&
        kvm_window_platform_cursor(context, &old_cursor);
    lib_bool new_visible;

    const kvm_window_frame *previous = context->frame;
    const kvm_window_frame *incoming;
    if (!kvm_window_running(context)) return;
    incoming = kvm_component_mailboxes_take_frame(&context->component->base.mailboxes, LIB_NULL);
    if (incoming == LIB_NULL) return;
    context->frame = incoming;
    if (!context->frame->graphics && context->frame->text->base.cursor_mode == KVM_CURSOR_HOST &&
        old_mode != KVM_CURSOR_HOST) {
        kvm_window_reset_blink(context);
        if (!context->mode.frozen && !kvm_window_platform_timer(context)) {
            kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
            goto failed;
        }
    }
    if (!kvm_window_platform_present(context, incoming)) goto failed;
    new_visible = kvm_window_cursor_visible(context) &&
        kvm_window_platform_cursor(context, &new_cursor);
    /* Equal outer bounds can still contain different split spans. */
    if (old_visible != new_visible || (old_visible &&
        (lib_memory_compare(&old_cursor, &new_cursor, sizeof(old_cursor)) != 0 ||
         previous->text->base.font_height != incoming->text->base.font_height ||
         lib_memory_compare(previous->text->base.cursor, incoming->text->base.cursor,
             sizeof(previous->text->base.cursor)) != 0))) {
        if (old_visible && !kvm_window_platform_damage(context, &old_cursor)) goto failed;
        if (new_visible && !kvm_window_platform_damage(context, &new_cursor)) goto failed;
    }
    kvm_component_mailboxes_finish_frame(&context->component->base.mailboxes, LIB_TRUE);
    return;
failed:
    context->frame = previous;
    kvm_component_mailboxes_finish_frame(&context->component->base.mailboxes, LIB_FALSE);
}
