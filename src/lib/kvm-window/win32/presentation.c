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
    if (win32_window_adaptive(context)) {
        lib_i32 width = (lib_i32)context->surface.width;
        lib_i32 height = (lib_i32)context->surface.height;
        if (context->geometry.sizing) {
            lib_win32_point client = {0};
            if (!lib_win32_client_to_screen(context->window, &client)) return LIB_FALSE;
            display->left = context->sizing_origin.x - client.x;
            display->top = context->sizing_origin.y - client.y;
        } else {
            if (display->right > width) display->left = (display->right - width) / 2;
            if (display->bottom > height) display->top = (display->bottom - height) / 2;
        }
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

static lib_bool win32_window_cursor_rect(const kvm_win32_window_context *context,
    lib_win32_rect *cursor)
{
    kvm_window_rect display;
    kvm_window_rect result;
    if (!win32_window_display_rect(context, &display)) return LIB_FALSE;
    if (!kvm_window_cursor_rect(context->frame, &display, &result)) return LIB_FALSE;
    kvm_win32_rect_store(cursor, &result);
    return LIB_TRUE;
}

static lib_bool win32_window_cursor_visible(const kvm_win32_window_context *context)
{
    if (context->frame == LIB_NULL) return LIB_FALSE;
    if (context->frame->text == LIB_NULL) return LIB_FALSE;
    const kvm_text_frame *text = &context->frame->text->base;
    return (text->cursor_mode == KVM_CURSOR_SOURCE ? text->cursor_phase :
            text->cursor_mode == KVM_CURSOR_HOST && context->cursor_blink_visible);
}

static lib_bool win32_window_paint(kvm_win32_window_context *context,
    lib_win32_hdc dc)
{
    kvm_window_rect display;

    if (context->surface.dc == LIB_NULL ||
        context->frame == LIB_NULL || (context->frame->text == LIB_NULL && context->frame->graphics == LIB_NULL) ||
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

lib_bool win32_window_invalidate(lib_win32_hwnd window,
    kvm_win32_window_context *context, const lib_win32_rect *rect)
{
    if (lib_win32_invalidate_rect(window, rect, LIB_WIN32_FALSE)) return LIB_TRUE;
    kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
    return LIB_FALSE;
}

void win32_window_advance_cursor_blink(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_win32_rect cursor;
    lib_win32_dword now = lib_win32_get_tick_count();
    lib_win32_dword periods;

    /* KillTimer does not remove an already queued tick. The frozen/due guards
     * also prevent an old tick from advancing a newly unfrozen phase early. */
    if (!win32_window_accepting_input(context) || context->frozen ||
        context->frame == LIB_NULL || context->frame->text == LIB_NULL ||
        context->frame->graphics != LIB_NULL ||
        context->frame->text->base.cursor_mode != KVM_CURSOR_HOST ||
        (lib_win32_long)(now - context->cursor_blink_due) < 0)
        return;
    periods = (now - context->cursor_blink_due) / WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS + 1u;
    if ((periods & 1u) != 0u)
        context->cursor_blink_visible = context->cursor_blink_visible == LIB_FALSE;
    context->cursor_blink_due += periods * WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS;
    if (win32_window_cursor_rect(context, &cursor))
        (void)win32_window_invalidate(window, context, &cursor);
}

static lib_bool win32_window_update_surface(lib_win32_hwnd window,
    kvm_win32_window_context *context, const kvm_window_frame *incoming)
{
    lib_u32 width, height;
    if (!kvm_window_frame_size(incoming, &width, &height)) {
        kvm_component_fail(&context->component->base, LIB_STATUS_UNSUPPORTED);
        return LIB_FALSE;
    }
    const lib_bool resized = width != context->surface.width || height != context->surface.height;
    if (!win32_window_ensure_surface(window, &context->surface, width, height)) {
        kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    win32_window_resize_client(window, context, LIB_TRUE);
    /* Native resizing can dispatch messages before returning. */
    if (!win32_window_accepting_input(context) || context->frame != incoming ||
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

void win32_window_consume_frame(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_win32_rect old_cursor = {0}, new_cursor = {0};
    const kvm_cursor_mode old_mode = context->frame == LIB_NULL || context->frame->graphics ?
        KVM_CURSOR_DISABLED : context->frame->text->base.cursor_mode;
    lib_bool old_visible = win32_window_cursor_visible(context) &&
        win32_window_cursor_rect(context, &old_cursor);
    lib_bool new_visible;

    const kvm_window_frame *previous = context->frame;
    const kvm_window_frame *incoming;
    if (!win32_window_accepting_input(context)) return;
    incoming = kvm_component_mailboxes_take_frame(&context->component->base.mailboxes, LIB_NULL);
    if (incoming == LIB_NULL) return;
    context->frame = incoming;
    if (!context->frame->graphics && context->frame->text->base.cursor_mode == KVM_CURSOR_HOST &&
        old_mode != KVM_CURSOR_HOST) {
        context->cursor_blink_visible = LIB_TRUE;
        context->cursor_blink_due = lib_win32_get_tick_count() +
            WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS;
        if (!context->frozen && !lib_win32_set_timer(window, WIN32_WINDOW_CURSOR_TIMER,
                WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS, LIB_NULL)) {
            kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
            goto failed;
        }
    }
    if (!win32_window_update_surface(window, context, incoming)) goto failed;
    new_visible = win32_window_cursor_visible(context) &&
        win32_window_cursor_rect(context, &new_cursor);
    /* Equal outer bounds can still contain different split spans. */
    if (old_visible != new_visible || (old_visible &&
        (lib_memory_compare(&old_cursor, &new_cursor, sizeof(old_cursor)) != 0 ||
         previous->text->base.font_height != incoming->text->base.font_height ||
         lib_memory_compare(previous->text->base.cursor, incoming->text->base.cursor,
             sizeof(previous->text->base.cursor)) != 0))) {
        if (old_visible && !win32_window_invalidate(window, context, &old_cursor)) goto failed;
        if (new_visible && !win32_window_invalidate(window, context, &new_cursor)) goto failed;
    }
    kvm_component_mailboxes_finish_frame(&context->component->base.mailboxes, LIB_TRUE);
    return;
failed:
    context->frame = previous;
    kvm_component_mailboxes_finish_frame(&context->component->base.mailboxes, LIB_FALSE);
}

void win32_window_present(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    lib_win32_paintstruct paint;
    lib_win32_hdc dc = lib_win32_begin_paint(window, &paint);
    lib_i32 painted = dc != LIB_NULL && win32_window_paint(context, dc);
    /* End the paint transaction even if drawing failed. */
    if (dc != LIB_NULL && !lib_win32_end_paint(window, &paint)) painted = 0;
    if (!painted) kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
}
