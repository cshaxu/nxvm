#include "lib/types/memory_interface.h"
#include "lib/kvm-base/mailbox_interface.h"
#include "lib/kvm-window/win32/presentation.h"

lib_status win32_window_destroy_surface(kvm_win32_surface *surface)
{
    lib_status status = LIB_STATUS_OK;
    /* Deleting the owned DC releases its selection, not the owned bitmap.
       If that fails, never delete a bitmap still selected into the live DC. */
    if (surface->dc != LIB_NULL) {
        if (lib_win32_delete_dc(surface->dc)) {
            surface->dc = LIB_NULL;
            surface->previous_bitmap = LIB_NULL;
        } else status = LIB_STATUS_IO_ERROR;
    }
    if (surface->bitmap != LIB_NULL && surface->previous_bitmap == LIB_NULL) {
        if (lib_win32_delete_object(surface->bitmap)) surface->bitmap = LIB_NULL;
        else status = LIB_STATUS_IO_ERROR;
    }
    surface->pixels = LIB_NULL;
    surface->width = 0u;
    surface->height = 0u;
    surface->valid = LIB_FALSE;
    return status;
}

static lib_bool win32_window_ensure_surface(lib_win32_hwnd window,
    kvm_win32_surface *surface, lib_u32 width, lib_u32 height)
{
    lib_win32_bitmapinfo info;
    lib_win32_hdc dc;

    if (surface->dc != LIB_NULL && surface->width == width &&
        surface->height == height) return LIB_TRUE;
    if (win32_window_destroy_surface(surface) != LIB_STATUS_OK) return LIB_FALSE;
    dc = lib_win32_get_dc(window);
    if (dc == LIB_NULL) return LIB_FALSE;
    surface->dc = lib_win32_create_compatible_dc(dc);
    lib_win32_zero_memory(&info, sizeof(info));
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = (lib_win32_long)width;
    info.bmiHeader.biHeight = -(lib_win32_long)height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = LIB_WIN32_BI_RGB;
    if (surface->dc != LIB_NULL)
        surface->bitmap = lib_win32_create_dibsection(dc, &info, LIB_WIN32_DIB_RGB_COLORS,
            (void **)&surface->pixels, LIB_NULL, 0u);
    if (!lib_win32_release_dc(window, dc)) return LIB_FALSE;
    if (surface->dc == LIB_NULL || surface->bitmap == LIB_NULL ||
        surface->pixels == LIB_NULL) {
        win32_window_destroy_surface(surface);
        return LIB_FALSE;
    }
    surface->previous_bitmap = lib_win32_select_object(surface->dc,
        surface->bitmap);
    if (surface->previous_bitmap == LIB_NULL) {
        win32_window_destroy_surface(surface);
        return LIB_FALSE;
    }
    surface->width = width;
    surface->height = height;
    surface->valid = LIB_FALSE;
    lib_memory_set(surface->pixels, 0,
        (lib_size)width * height * sizeof(*surface->pixels));
    return LIB_TRUE;
}

lib_bool win32_window_display_rect(const kvm_win32_window_context *context,
    kvm_window_rect *display)
{
    *display = (kvm_window_rect){ 0, 0, context->geometry.client_width,
        context->geometry.client_height };
    if (context->surface.width == 0u || context->surface.height == 0u ||
        display->right <= 0 || display->bottom <= 0) return LIB_FALSE;
    if (kvm_window_adaptive(context->logic.component, context->logic.mode)) {
        lib_i32 width = (lib_i32)context->surface.width;
        lib_i32 height = (lib_i32)context->surface.height;
        if (context->geometry.sizing) {
            lib_win32_point client = {0};
            if (!lib_win32_client_to_screen(context->window, &client)) return LIB_FALSE;
            display->left = context->sizing_origin.x - client.x;
            display->top = context->sizing_origin.y - client.y;
        } else kvm_window_center_display(display, width, height);
        display->right = display->left + width;
        display->bottom = display->top + height;
    }
    return LIB_TRUE;
}

void win32_window_begin_sizing(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    kvm_window_rect display;
    if (!win32_window_display_rect(context, &display)) return;
    context->sizing_origin = (lib_win32_point){ display.left, display.top };
    context->geometry.sizing = lib_win32_client_to_screen(window, &context->sizing_origin);
}

lib_bool kvm_window_platform_cursor(kvm_window_state *state, kvm_window_rect *cursor)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    kvm_window_rect display;
    return win32_window_display_rect(context, &display) &&
        kvm_window_cursor_rect(state->frame, &display, cursor);
}

lib_bool kvm_window_platform_damage(kvm_window_state *state, const kvm_window_rect *cursor)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    lib_win32_rect target;
    kvm_win32_rect_store(&target, cursor);
    return win32_window_invalidate(context->window, context, &target);
}

static lib_bool win32_window_paint(kvm_win32_window_context *context,
    lib_win32_hdc dc)
{
    kvm_window_rect display;

    if (context->surface.dc == LIB_NULL ||
        context->logic.frame == LIB_NULL || (context->logic.frame->text == LIB_NULL && context->logic.frame->graphics == LIB_NULL) ||
        !win32_window_display_rect(context, &display)) return LIB_TRUE;
    /* The paint DC clips overflow. Side strips own the corners. */
    const lib_i32 width = context->geometry.client_width;
    const lib_i32 height = context->geometry.client_height;
    const lib_i32 span = display.right - display.left;
    if (display.left > 0 && !lib_win32_pat_blt(dc, 0, 0,
            display.left, height, LIB_WIN32_BLACKNESS)) return LIB_FALSE;
    if (width > display.right && !lib_win32_pat_blt(dc, display.right, 0,
            width - display.right, height, LIB_WIN32_BLACKNESS)) return LIB_FALSE;
    if (display.top > 0 && !lib_win32_pat_blt(dc, display.left, 0,
            span, display.top, LIB_WIN32_BLACKNESS)) return LIB_FALSE;
    if (height > display.bottom && !lib_win32_pat_blt(dc, display.left, display.bottom,
            span, height - display.bottom, LIB_WIN32_BLACKNESS)) return LIB_FALSE;
    if (!lib_win32_stretch_blt(dc, display.left, display.top, span,
        display.bottom - display.top, context->surface.dc, 0, 0,
        (lib_i32)context->surface.width, (lib_i32)context->surface.height, LIB_WIN32_SRCCOPY)) return LIB_FALSE;
    if (kvm_window_cursor_visible(&context->logic)) {
        kvm_window_rect spans[2];
        lib_u32 count = kvm_window_cursor_rects(context->logic.frame, &display, spans);
        for (lib_u32 i = 0u; i < count; ++i) {
            lib_win32_rect cursor;
            kvm_win32_rect_store(&cursor, &spans[i]);
            if (!lib_win32_invert_rect(dc, &cursor)) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

lib_bool win32_window_invalidate(lib_win32_hwnd window,
    kvm_win32_window_context *context, const lib_win32_rect *rect)
{
    if (lib_win32_invalidate_rect(window, rect, LIB_WIN32_FALSE)) return LIB_TRUE;
    kvm_component_fail(&context->logic.component->base, LIB_STATUS_IO_ERROR);
    return LIB_FALSE;
}

void win32_window_advance_cursor_blink(kvm_win32_window_context *context)
{
    kvm_window_rect cursor;
    if (kvm_window_tick_cursor(&context->logic, kvm_window_platform_ticks()) &&
        kvm_window_platform_cursor(&context->logic, &cursor))
        (void)kvm_window_platform_damage(&context->logic, &cursor);
}

lib_bool kvm_window_platform_present(kvm_window_state *state, const kvm_window_frame *incoming)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    lib_win32_hwnd window = context->window;
    lib_u32 width, height;
    if (!kvm_window_frame_size(incoming, &width, &height)) {
        kvm_component_fail(&context->logic.component->base, LIB_STATUS_UNSUPPORTED);
        return LIB_FALSE;
    }
    const lib_bool resized = width != context->surface.width || height != context->surface.height;
    if (!win32_window_ensure_surface(window, &context->surface, width, height)) {
        kvm_component_fail(&context->logic.component->base, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    win32_window_resize_client(window, context, LIB_TRUE);
    /* Native resizing can dispatch messages before returning. */
    if (!win32_window_accepting_input(context) || context->logic.frame != incoming ||
        !context->surface.pixels || width != context->surface.width ||
        height != context->surface.height) return LIB_FALSE;
    kvm_window_rect changed, display, changed_target;
    lib_win32_rect target;
    if (!kvm_window_render_frame(incoming, context->surface.pixels, width, height,
            &context->surface.valid, &changed) ||
        !win32_window_display_rect(context, &display)) return LIB_TRUE;
    kvm_window_map_dirty_rect(&changed, &display, width, height, &changed_target);
    kvm_win32_rect_store(&target, &changed_target);
    return win32_window_invalidate(window, context, resized ? LIB_NULL : &target);
}

void win32_window_present(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    lib_win32_paintstruct paint;
    lib_win32_hdc dc = lib_win32_begin_paint(window, &paint);
    lib_i32 painted = dc != LIB_NULL && win32_window_paint(context, dc);
    /* End the paint transaction even if drawing failed. */
    if (dc != LIB_NULL && !lib_win32_end_paint(window, &paint)) painted = 0;
    if (!painted) kvm_component_fail(&context->logic.component->base, LIB_STATUS_IO_ERROR);
}
