#include "lib/kvm-window/win32/presentation.h"

lib_status win32_window_destroy_surface(kvm_win32_window_context *context)
{
    lib_status status = LIB_STATUS_OK;
    if (context == LIB_NULL) return LIB_STATUS_OK;
    /* Deleting the owned DC releases its selection, not the owned bitmap.
       If that fails, never delete a bitmap still selected into the live DC. */
    if (context->surface_dc != LIB_NULL) {
        if (lib_win32_delete_dc(context->surface_dc)) {
            context->surface_dc = LIB_NULL;
            context->surface_previous_bitmap = LIB_NULL;
        } else status = LIB_STATUS_IO_ERROR;
    }
    if (context->surface_bitmap != LIB_NULL && context->surface_previous_bitmap == LIB_NULL) {
        if (lib_win32_delete_object(context->surface_bitmap)) context->surface_bitmap = LIB_NULL;
        else status = LIB_STATUS_IO_ERROR;
    }
    context->surface_pixels = LIB_NULL;
    context->surface_width = 0u;
    context->surface_height = 0u;
    context->surface_valid = LIB_FALSE;
    return status;
}

lib_bool win32_window_ensure_surface(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_u32 width, lib_u32 height)
{
    lib_win32_bitmapinfo info;
    lib_win32_hdc dc;

    if (window == LIB_NULL || context == LIB_NULL || width == 0u || height == 0u)
        return LIB_FALSE;
    if (context->surface_dc != LIB_NULL && context->surface_width == width &&
        context->surface_height == height) return LIB_TRUE;
    if (win32_window_destroy_surface(context) != LIB_STATUS_OK) return LIB_FALSE;
    dc = lib_win32_get_dc(window);
    if (dc == LIB_NULL) return LIB_FALSE;
    context->surface_dc = lib_win32_create_compatible_dc(dc);
    lib_win32_zero_memory(&info, sizeof(info));
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = (lib_win32_long)width;
    info.bmiHeader.biHeight = -(lib_win32_long)height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = LIB_WIN32_BI_RGB;
    if (context->surface_dc != LIB_NULL)
        context->surface_bitmap = lib_win32_create_dibsection(dc, &info, LIB_WIN32_DIB_RGB_COLORS,
            (void **)&context->surface_pixels, LIB_NULL, 0u);
    if (!lib_win32_release_dc(window, dc)) return LIB_FALSE;
    if (context->surface_dc == LIB_NULL || context->surface_bitmap == LIB_NULL ||
        context->surface_pixels == LIB_NULL) {
        win32_window_destroy_surface(context);
        return LIB_FALSE;
    }
    context->surface_previous_bitmap = lib_win32_select_object(context->surface_dc,
        context->surface_bitmap);
    if (context->surface_previous_bitmap == LIB_NULL) {
        win32_window_destroy_surface(context);
        return LIB_FALSE;
    }
    context->surface_width = width;
    context->surface_height = height;
    context->surface_valid = LIB_FALSE;
    lib_memory_set(context->surface_pixels, 0,
        (lib_size)width * height * sizeof(*context->surface_pixels));
    return LIB_TRUE;
}

lib_bool win32_window_display_rect(const kvm_win32_window_context *context,
    lib_u32 source_width, lib_u32 source_height, kvm_window_rect *display)
{
    if (context == LIB_NULL || display == LIB_NULL || source_width == 0u ||
        source_height == 0u || context->client_width <= 0 ||
        context->client_height <= 0) return LIB_FALSE;
    display->left = 0;
    display->top = 0;
    display->right = context->client_width;
    display->bottom = context->client_height;
    return LIB_TRUE;
}

lib_bool win32_window_cursor_rect(lib_win32_hwnd window,
    const kvm_win32_window_context *context, lib_win32_rect *cursor)
{
    kvm_window_rect display;
    kvm_window_rect result;
    if (!window || !context || !cursor || !win32_window_display_rect(context,
            context->surface_width, context->surface_height, &display)) return LIB_FALSE;
    if (!kvm_window_cursor_rect(context->frame, &display, &result)) return LIB_FALSE;
    kvm_win32_rect_store(cursor, &result);
    return LIB_TRUE;
}

lib_bool win32_window_cursor_visible(const kvm_win32_window_context *context)
{
    if (context->frame == LIB_NULL) return LIB_FALSE;
    if (context->frame->text == LIB_NULL) return LIB_FALSE;
    const kvm_text_frame *text = &context->frame->text->base;
    return (text->cursor_mode == KVM_CURSOR_SOURCE ? text->cursor_phase :
            text->cursor_mode == KVM_CURSOR_HOST && context->cursor_blink_visible);
}

lib_bool win32_window_paint(kvm_win32_window_context *context,
    lib_win32_hdc dc)
{
    kvm_window_rect display;

    if (context == LIB_NULL || context->surface_dc == LIB_NULL ||
        context->frame == LIB_NULL || (context->frame->text == LIB_NULL && context->frame->graphics == LIB_NULL) ||
        !win32_window_display_rect(context, context->surface_width,
            context->surface_height, &display)) return LIB_TRUE;
    if (!lib_win32_stretch_blt(dc, display.left, display.top, display.right - display.left,
        display.bottom - display.top, context->surface_dc, 0, 0,
        (lib_i32)context->surface_width, (lib_i32)context->surface_height, LIB_WIN32_SRCCOPY)) return LIB_FALSE;
    if (win32_window_cursor_visible(context)) {
        kvm_window_rect spans[2];
        lib_u32 count = kvm_window_cursor_rects(context->frame, &display, spans);
        for (lib_u32 i = 0u; i < count; ++i) {
            lib_win32_rect cursor;
            kvm_win32_rect_store(&cursor, &spans[i]);
            if (!lib_win32_invert_rect(dc, &cursor)) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}
