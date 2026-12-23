#include "lib/types/memory_interface.h"
#include "kvm/window/win32/presentation.h"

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
    if (surface->font && !surface->dc) {
        if (lib_win32_delete_object(surface->font)) surface->font = LIB_NULL;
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

/* A private memory DC starts with black text on a white background.
 * Never let a fallback glyph paint in its neighbour's rectangle. */
const lib_u32 *kvm_window_platform_raster(kvm_window_state *state,
    const lib_u32 *scalars, const lib_u32 *edges, lib_u32 count, lib_u32 height)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    kvm_win32_surface *strip = &context->masks;
    if (!win32_window_ensure_surface(context->window, strip, KVM_WINDOW_MASK_WIDTH, height))
        return LIB_NULL;
    if (!strip->font) {
        strip->font = lib_win32_create_font_w((lib_i32)height, 0, 0, 0, 0, 0, 0, 0,
            LIB_WIN32_DEFAULT_CHARSET, 0, 0, LIB_WIN32_NONANTIALIASED_QUALITY, 0, L"Consolas");
        if (!strip->font || !lib_win32_select_object(strip->dc, strip->font)) return LIB_NULL;
    }
    for (lib_u32 i = 0; i < count; ++i) {
        lib_u32 scalar = scalars[i];
        lib_win32_wchar units[2] = {(lib_win32_wchar)scalar, 0};
        if (scalar >= 0x10000u) {
            scalar -= 0x10000u;
            units[0] = (lib_win32_wchar)(0xd800u + (scalar >> 10));
            units[1] = (lib_win32_wchar)(0xdc00u + (scalar & 0x3ffu));
        }
        lib_win32_rect clip = {(lib_i32)edges[i], 0, (lib_i32)edges[i + 1u], (lib_i32)height};
        if (!lib_win32_ext_text_out_w(strip->dc, clip.left, 0,
                LIB_WIN32_ETO_CLIPPED | LIB_WIN32_ETO_OPAQUE, &clip, units,
                units[1] ? 2u : 1u, LIB_NULL)) return LIB_NULL;
    }
    return lib_win32_gdi_flush() ? strip->pixels : LIB_NULL;
}

lib_bool kvm_window_platform_surface(kvm_window_state *state, lib_u32 width, lib_u32 height,
    lib_bool *resized)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    *resized = width != context->surface.width || height != context->surface.height;
    return win32_window_ensure_surface(context->window, &context->surface, width, height);
}

lib_u32 *kvm_window_platform_pixels(kvm_window_state *state, lib_u32 width, lib_u32 height,
    lib_bool **valid)
{
    kvm_win32_surface *surface = &((kvm_win32_window_context *)state)->surface;
    *valid = &surface->valid;
    return surface->width == width && surface->height == height ? surface->pixels : LIB_NULL;
}

lib_bool kvm_window_platform_origin(const kvm_window_state *state, kvm_window_rect *display)
{
    const kvm_win32_window_context *context = (const kvm_win32_window_context *)state;
    lib_win32_point client = {0};
    if (!lib_win32_client_to_screen(context->window, &client)) return LIB_FALSE;
    display->left = context->sizing_origin.x - client.x;
    display->top = context->sizing_origin.y - client.y;
    return LIB_TRUE;
}

void win32_window_begin_sizing(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    kvm_window_rect display;
    if (!kvm_window_display_rect(&context->logic, &display)) return;
    context->sizing_origin = (lib_win32_point){ display.left, display.top };
    context->geometry.sizing = lib_win32_client_to_screen(window, &context->sizing_origin);
}

lib_bool kvm_window_platform_damage(kvm_window_state *state, const kvm_window_rect *rect)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    lib_win32_rect target;
    if (rect) kvm_win32_rect_store(&target, rect);
    if (lib_win32_invalidate_rect(context->window, rect ? &target : LIB_NULL, LIB_WIN32_FALSE))
        return LIB_TRUE;
    kvm_component_fail(&state->component->base, LIB_STATUS_IO_ERROR);
    return LIB_FALSE;
}

static lib_bool win32_window_paint(kvm_win32_window_context *context,
    lib_win32_hdc dc)
{
    kvm_window_paint paint;
    if (!context->surface.dc || !kvm_window_prepare_paint(&context->logic, &paint))
        return LIB_TRUE;
    const kvm_window_rect display = paint.display;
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
    for (lib_u32 i = 0u; i < paint.count; ++i) {
        lib_win32_rect cursor;
        kvm_win32_rect_store(&cursor, &paint.cursor[i]);
        if (!lib_win32_invert_rect(dc, &cursor)) return LIB_FALSE;
    }
    return LIB_TRUE;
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
