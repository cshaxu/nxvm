#include "kvm/window/presentation.h"

static lib_bool kvm_window_events_running(void *context)
{
    return kvm_window_running(context);
}

static void kvm_window_events_failure(void *context, lib_status status)
{
    kvm_window_state *state = context;
    kvm_base_component_fail(&state->component->base, status);
}

static void kvm_window_events_retire(void *context, lib_status status)
{
    kvm_window_state *state = context;
    kvm_base_component_retire(&state->component->base, status);
}

static void kvm_window_events_handle_signal(void *context, lib_window_signal signal)
{
    switch (signal) {
    case LIB_WINDOW_SHOWN: kvm_window_shown(context); break;
    case LIB_WINDOW_WAKE: (void)kvm_window_consume_mailboxes(context); break;
    case LIB_WINDOW_TIMER: kvm_window_advance_cursor_blink(context); break;
    case LIB_WINDOW_FLUSH_MOTION: kvm_window_flush_mouse(context); break;
    case LIB_WINDOW_RESIZE: kvm_window_size_changed(context); break;
    case LIB_WINDOW_DPI_CHANGED: kvm_window_report_viewport(context); break;
    case LIB_WINDOW_ORIGIN_CHANGED: kvm_window_reset_motion(context); break;
    case LIB_WINDOW_CAPTURE_LOST: kvm_window_drop_capture(context); break;
    case LIB_WINDOW_FOCUS_LOST: kvm_window_lose_focus(context); break;
    case LIB_WINDOW_CLOSE: kvm_window_request_close(context); break;
    }
}

static void kvm_window_events_motion(void *context, lib_bool absolute, lib_i32 x, lib_i32 y)
{
    kvm_window_state *state = context;
    if (!kvm_window_accepts_content(state)) return;
    lib_window_rect display;
    (void)kvm_window_display_rect(state, &display);
    lib_window_metrics metrics = lib_window_get_metrics(state->window);
    lib_i32 dx, dy;
    if (!kvm_window_motion_move(state, absolute, x, y,
            display.right - display.left, display.bottom - display.top,
            metrics.width, metrics.height, &dx, &dy)) {
        kvm_window_drop_capture(state);
        return;
    }
    if ((dx || dy) && kvm_window_queue_mouse(state, dx, dy) &&
        !lib_window_post_motion(state->window))
        kvm_window_flush_mouse(state);
}

static lib_bool kvm_window_events_initial_bounds(const lib_window_rect *work, lib_window_rect *out_bounds)
{
    *out_bounds = (lib_window_rect){ 0, 0, KVM_WINDOW_DEFAULT_WIDTH, KVM_WINDOW_DEFAULT_HEIGHT };
    return kvm_window_fit_outer_rect(work, out_bounds->right, out_bounds->bottom, out_bounds);
}

static lib_status kvm_window_events_sizing(void *context, lib_window_edge edge, lib_window_rect *outer)
{
    kvm_window_state *state = context;
    if (!kvm_window_constrains_sizing(state)) {
        lib_window_rect display;
        if (kvm_window_display_rect(state, &display))
            lib_window_begin_sizing(state->window, &display);
        return LIB_STATUS_UNSUPPORTED;
    }
    lib_window_metrics metrics = lib_window_get_metrics(state->window);
    if (!metrics.width || !metrics.height) return LIB_STATUS_OK;
    if (edge == LIB_WINDOW_EDGE_UNKNOWN) return LIB_STATUS_UNSUPPORTED;
    lib_i32 width, height;
    if (!outer || !lib_window_bounds(state->window, LIB_NULL, &width, &height))
        return LIB_STATUS_IO_ERROR;
    kvm_window_constrain_sizing(outer, edge, width, height, metrics.width, metrics.height);
    return LIB_STATUS_OK;
}

const lib_window_callbacks kvm_window_events = {
    .running = kvm_window_events_running,
    .prepare = kvm_window_worker_prepare,
    .failure = kvm_window_events_failure,
    .retire = kvm_window_events_retire,
    .signal = kvm_window_events_handle_signal,
    .key = kvm_window_key,
    .button = kvm_window_button,
    .wheel = kvm_window_wheel,
    .pointer_motion = kvm_window_events_motion,
    .paint = kvm_window_prepare_paint,
    .initial_bounds = kvm_window_events_initial_bounds,
    .zoom = kvm_window_zoom,
    .sizing = kvm_window_events_sizing,
    .end_move = kvm_window_end_move
};

lib_status kvm_window_start(kvm_window *window)
{
    window->worker.component = window;
    kvm_window_reset_blink(&window->worker);
    return lib_window_start(&kvm_window_events, &window->worker, &window->worker.window);
}
