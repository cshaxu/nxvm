#include "kvm/window/presentation.h"
#include "kvm/window/render.h"

lib_bool kvm_window_display_rect(const kvm_window_state *state, kvm_window_rect *display)
{
    const kvm_window_metrics size = kvm_window_platform_metrics(state);
    *display = (kvm_window_rect){ 0, 0, size.client_width, size.client_height };
    if (!size.width || !size.height || display->right <= 0 || display->bottom <= 0)
        return LIB_FALSE;
    if (kvm_window_constrains_sizing(state)) return LIB_TRUE;
    lib_i32 width = (lib_i32)size.width;
    lib_i32 height = (lib_i32)size.height;
    if (size.sizing) {
        if (!kvm_window_platform_origin(state, display)) return LIB_FALSE;
    } else {
        if (display->right > width) display->left = (display->right - width) / 2;
        if (display->bottom > height) display->top = (display->bottom - height) / 2;
    }
    display->right = display->left + width;
    display->bottom = display->top + height;
    return LIB_TRUE;
}

lib_bool kvm_window_display_cursor(const kvm_window_state *state, kvm_window_rect *cursor)
{
    kvm_window_rect display;
    return kvm_window_display_rect(state, &display) &&
        kvm_window_cursor_rect(state->frame, &display, cursor);
}

void kvm_window_advance_cursor_blink(kvm_window_state *state)
{
    kvm_window_rect cursor;
    if (kvm_window_tick_cursor(state, kvm_window_platform_ticks()) &&
        kvm_window_display_cursor(state, &cursor))
        (void)kvm_window_platform_damage(state, &cursor);
}

lib_bool kvm_window_prepare_paint(const kvm_window_state *state, kvm_window_paint *paint)
{
    if (!state->frame || (!state->frame->text && !state->frame->graphics) ||
        !kvm_window_display_rect(state, &paint->display)) return LIB_FALSE;
    paint->count = kvm_window_cursor_visible(state) ?
        kvm_window_cursor_rects(state->frame, &paint->display, paint->cursor) : 0u;
    return LIB_TRUE;
}

lib_bool kvm_window_present(kvm_window_state *state, const kvm_window_frame *incoming,
    const kvm_window_frame *displayed)
{
    lib_u32 width, height;
    lib_bool resized, *valid;
    if (!kvm_window_frame_size(incoming, &width, &height)) {
        kvm_component_fail(&state->component->base, LIB_STATUS_UNSUPPORTED);
        return LIB_FALSE;
    }
    if (!kvm_window_platform_surface(state, width, height, &resized)) {
        kvm_component_fail(&state->component->base, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    kvm_window_resize_client(state, LIB_TRUE);
    /* Native resizing may dispatch messages and replace the frame or surface. */
    if (!kvm_window_running(state) || state->frame != incoming) return LIB_FALSE;
    lib_u32 *pixels = kvm_window_platform_pixels(state, width, height, &valid);
    if (!pixels) return LIB_FALSE;
    if (*valid && incoming->text && displayed &&
        kvm_window_same_text_image(incoming->text, displayed->text)) return LIB_TRUE;
    kvm_window_rect changed, display, target;
    lib_bool drawn = kvm_window_render_frame(incoming, pixels, width, height, valid, &changed, state);
    if (!*valid) {
        kvm_component_fail(&state->component->base, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    if (!drawn || !kvm_window_display_rect(state, &display)) return LIB_TRUE;
    if (!resized) kvm_window_map_dirty_rect(&changed, &display, width, height, &target);
    return kvm_window_platform_damage(state, resized ? LIB_NULL : &target);
}
