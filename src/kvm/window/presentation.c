#include "kvm/window/presentation.h"
#include "kvm/window/render.h"

lib_bool kvm_window_display_rect(const kvm_window_state *state, lib_window_rect *out_display)
{
    const lib_window_metrics size = lib_window_get_metrics(state->window);
    *out_display = (lib_window_rect){ 0, 0, size.client_width, size.client_height };
    if (!size.width || !size.height || out_display->right <= 0 || out_display->bottom <= 0)
        return LIB_FALSE;
    if (kvm_window_constrains_sizing(state)) return LIB_TRUE;
    lib_i32 width = (lib_i32)size.width;
    lib_i32 height = (lib_i32)size.height;
    if (size.sizing) {
        if (!lib_window_origin(state->window, out_display)) return LIB_FALSE;
    } else {
        if (out_display->right > width) out_display->left = (out_display->right - width) / 2;
        if (out_display->bottom > height) out_display->top = (out_display->bottom - height) / 2;
    }
    out_display->right = out_display->left + width;
    out_display->bottom = out_display->top + height;
    return LIB_TRUE;
}

lib_bool kvm_window_display_cursor(const kvm_window_state *state, lib_window_rect *out_cursor)
{
    lib_window_rect display;
    return kvm_window_display_rect(state, &display) &&
        kvm_window_cursor_rect(state->frame, &display, out_cursor);
}

void kvm_window_advance_cursor_blink(kvm_window_state *state)
{
    lib_window_rect cursor;
    if (kvm_window_tick_cursor(state, lib_window_ticks()) &&
        kvm_window_display_cursor(state, &cursor))
        (void)lib_window_damage(state->window, &cursor);
}

lib_bool kvm_window_prepare_paint(void *opaque, lib_window_paint *out_paint)
{
    const kvm_window_state *state = opaque;
    if (!state->frame || (!state->frame->text && !state->frame->graphics) ||
        !kvm_window_display_rect(state, &out_paint->display)) return LIB_FALSE;
    out_paint->count = kvm_window_cursor_visible(state) ?
        kvm_window_cursor_rects(state->frame, &out_paint->display, out_paint->invert) : 0u;
    return LIB_TRUE;
}

lib_bool kvm_window_present(kvm_window_state *state, const kvm_types_window_frame *incoming,
    const kvm_types_window_frame *displayed)
{
    lib_u32 width, height;
    lib_bool resized, *valid;
    if (!kvm_window_frame_size(incoming, &width, &height)) {
        kvm_base_component_fail(&state->component->base, LIB_STATUS_UNSUPPORTED);
        return LIB_FALSE;
    }
    if (!lib_window_surface(state->window, width, height, &resized)) {
        kvm_base_component_fail(&state->component->base, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    kvm_window_resize_client(state, LIB_TRUE);
    /* Native resizing may dispatch messages and replace the frame or surface. */
    if (!kvm_window_running(state) || state->frame != incoming) return LIB_FALSE;
    lib_u32 *pixels = lib_window_pixels(state->window, width, height, &valid);
    if (!pixels) return LIB_FALSE;
    if (*valid && incoming->text && displayed &&
        kvm_window_same_text_image(incoming->text, displayed->text)) return LIB_TRUE;
    lib_window_rect changed, display, target;
    lib_bool drawn = kvm_window_render_frame(incoming, pixels, width, height, valid, state->window, &changed);
    if (!*valid) {
        kvm_base_component_fail(&state->component->base, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    if (!drawn || !kvm_window_display_rect(state, &display)) return LIB_TRUE;
    if (!resized) kvm_window_map_dirty_rect(&changed, &display, width, height, &target);
    return lib_window_damage(state->window, resized ? LIB_NULL : &target);
}
