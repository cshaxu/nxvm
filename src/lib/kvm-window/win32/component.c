#include "lib/types/win32/scalar_interface.h"
#include "lib/types/win32/sync_interface.h"
#include "lib/types/types_interface.h"
#include "lib/kvm-window/window.h"
#include "lib/kvm-window/render.h"

#include "lib/kvm-window/win32/geometry.h"
#include "lib/kvm-base/input_interface.h"
#include "lib/kvm-window/win32/input.h"
#include "lib/kvm-base/mailbox_interface.h"
#include "lib/kvm-window/win32/mouse.h"

#include "lib/types/win32/window_interface.h"
#include "lib/types/win32/text_interface.h"

static lib_bool kvm_window_apply_title(lib_win32_hwnd window, const char *title)
{
    lib_win32_wchar wide[KVM_WINDOW_TITLE_CAPACITY];
    return lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, title, -1, wide,
        KVM_WINDOW_TITLE_CAPACITY) != 0 && lib_win32_set_window_text_w(window, wide);
}

#define WIN32_WINDOW_MAILBOX_READY (LIB_WIN32_WM_APP + 1u)
#define WIN32_WINDOW_MOUSE_READY (LIB_WIN32_WM_APP + 2u)
#define WIN32_WINDOW_DEFAULT_WIDTH 680
#define WIN32_WINDOW_DEFAULT_HEIGHT 560
#define WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS 250u
#define WIN32_WINDOW_CURSOR_TIMER 1u

typedef struct kvm_win32_window_context {
    kvm_window *component;
    const kvm_window_frame *frame;
    lib_win32_hdc surface_dc;
    lib_win32_hbitmap surface_bitmap;
    lib_win32_hgdiobj surface_previous_bitmap;
    lib_u32 *surface_pixels;
    lib_u32 surface_width;
    lib_u32 surface_height;
    lib_bool surface_valid;
    base_keyboard_decoder keyboard_normalizer;
    lib_bool left_button;
    lib_bool right_button;
    lib_i64 pending_mouse_dx;
    lib_i64 pending_mouse_dy;
    lib_u32 pending_mouse_buttons;
    lib_bool mouse_delivery_posted;
    kvm_win32_mouse mouse;
    lib_u32 client_surface_width;
    lib_u32 client_surface_height;
    lib_i32 client_width;
    lib_i32 client_height;
    lib_u32 scale_pixels;
    lib_u32 scale_source;
    lib_bool correcting_aspect;
    lib_bool sizing;
    lib_bool moving;
    kvm_window_content_policy policy;
    lib_win32_get_dpi_for_window_proc get_dpi;
    lib_win32_srwlock viewport_lock;
    kvm_window_viewport viewport;
    lib_bool viewport_pending;
    kvm_win32_snap snap;
    lib_bool frozen;
    lib_bool cursor_blink_visible;
    lib_win32_dword cursor_blink_due;
    lib_win32_hcursor transparent_cursor;
    lib_win32_hwnd window;
    lib_bool consuming;
    lib_bool notified;
    volatile lib_win32_long notification_pending;
} kvm_win32_window_context;

static kvm_win32_window_context *win32_window_context(lib_win32_hwnd window)
{
    return window == LIB_NULL ? LIB_NULL : (kvm_win32_window_context *)
        lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA);
}

static lib_bool win32_window_accepting_input(const kvm_win32_window_context *context)
{
    return context != LIB_NULL && context->component != LIB_NULL &&
        lib_atomic_i32_load_explicit(&context->component->base.stopping,
            LIB_MEMORY_ORDER_ACQUIRE) == 0;
}

/* Frozen is an application-requested content-input boundary. It is deliberately
 * separate from component lifetime: Window close and capture-release cleanup
 * still use accepting_input(). Native key transitions still reach kvm-base's
 * generic matcher so a registered product hotkey can be delivered. */
static lib_bool win32_window_accepting_content_input(
    const kvm_win32_window_context *context)
{
    return win32_window_accepting_input(context) &&
        context->frozen == LIB_FALSE;
}

/* kvm-base has already attributed and matched this event.  Frozen Window
 * consumes ordinary matcher output, including mismatch replay, but continues
 * to forward the copied registered-hotkey event to the application sink. */
static lib_bool win32_window_deliver_normalized(void *opaque,
    const kvm_input_event *event)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)opaque;

    if (!win32_window_accepting_input(context) || event == LIB_NULL) return LIB_FALSE;
    if (context->frozen != LIB_FALSE &&
        (event->type == KVM_EVENT_KEY || event->type == KVM_EVENT_TEXT ||
         event->type == KVM_EVENT_MOUSE)) return LIB_TRUE;
    return context->component->base.input_sink(
        context->component->base.input_context, event);
}

static lib_bool win32_window_emit_normalized(void *opaque, const kvm_input_event *event)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)opaque;

    if (!win32_window_accepting_input(context)) return LIB_FALSE;
    return kvm_component_emit_to(&context->component->base, event,
        win32_window_deliver_normalized, context, context->frozen == LIB_FALSE);
}

static lib_win32_hcursor win32_window_create_transparent_cursor(void)
{
    lib_u8 and_mask[32u * 4u];
    lib_u8 xor_mask[32u * 4u];

    /* AND=1, XOR=0 preserves every underlying pixel, which is a transparent
       monochrome cursor.  Unlike SetCursor(NULL), this is an actual cursor
       image for remote-desktop cursor transport. */
    lib_memory_set(and_mask, 0xff, sizeof(and_mask));
    lib_memory_set(xor_mask, 0, sizeof(xor_mask));
    return lib_win32_create_cursor(lib_win32_get_module_handle_a(LIB_NULL), 0, 0, 32, 32,
        and_mask, xor_mask);
}

static void win32_window_set_client_cursor(
    const kvm_win32_window_context *context, lib_bool captured)
{
    if (captured && context != LIB_NULL && context->transparent_cursor != LIB_NULL)
        lib_win32_set_cursor(context->transparent_cursor);
    else
        lib_win32_set_cursor(lib_win32_load_cursor_a(LIB_NULL, LIB_WIN32_IDC_ARROW));
}

static void win32_window_initial_bounds(lib_i32 *left, lib_i32 *top, lib_i32 *width,
    lib_i32 *height)
{
    lib_win32_point point = { 0, 0 };
    lib_win32_monitorinfo monitor_info;
    lib_win32_hmonitor monitor;
    kvm_window_rect work, fitted;

    if (left == LIB_NULL || top == LIB_NULL || width == LIB_NULL || height == LIB_NULL) return;
    *left = LIB_WIN32_CW_USEDEFAULT;
    *top = 0;
    *width = WIN32_WINDOW_DEFAULT_WIDTH;
    *height = WIN32_WINDOW_DEFAULT_HEIGHT;
    (void)lib_win32_get_cursor_pos(&point);
    monitor = lib_win32_monitor_from_point(point, LIB_WIN32_MONITOR_DEFAULTTOPRIMARY);
    lib_win32_zero_memory(&monitor_info, sizeof(monitor_info));
    monitor_info.cbSize = sizeof(monitor_info);
    if (monitor == LIB_NULL || !lib_win32_get_monitor_info_a(monitor, &monitor_info))
        return;
    work = kvm_win32_rect_value(&monitor_info.rcWork);
    if (!kvm_window_fit_outer_rect(&work,
            WIN32_WINDOW_DEFAULT_WIDTH, WIN32_WINDOW_DEFAULT_HEIGHT, &fitted))
        return;
    *left = fitted.left;
    *top = fitted.top;
    *width = fitted.right - fitted.left;
    *height = fitted.bottom - fitted.top;
}

static lib_status win32_window_destroy_surface(kvm_win32_window_context *context)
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

static lib_bool win32_window_ensure_surface(lib_win32_hwnd window,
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

static lib_bool win32_window_display_rect(const kvm_win32_window_context *context,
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

static void win32_window_capture_client_size(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_win32_rect client;

    if (window == LIB_NULL || context == LIB_NULL) return;
    if (!lib_win32_get_client_rect(window, &client)) {
        kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
        return;
    }
    context->client_width = client.right - client.left;
    context->client_height = client.bottom - client.top;
}

static void win32_window_withdraw_viewport(kvm_win32_window_context *context)
{
    lib_win32_acquire_srwlock_exclusive(&context->viewport_lock);
    context->viewport_pending = LIB_FALSE;
    context->viewport.width = 0u;
    lib_win32_release_srwlock_exclusive(&context->viewport_lock);
}

static void win32_window_report_viewport(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    if (context->moving || context->frozen || context->client_width <= 0 ||
        context->client_height <= 0 || lib_win32_is_iconic(window)) return;
    kvm_window_viewport *last = &context->viewport;
    const lib_u32 width = (lib_u32)context->client_width;
    const lib_u32 height = (lib_u32)context->client_height;
    const lib_u32 dpi = context->get_dpi ? context->get_dpi(window) : 0u;
    /* Only this thread writes the snapshot. The reader clears pending. */
    if (last->width == width && last->height == height && last->dpi == dpi) return;
    lib_win32_acquire_srwlock_exclusive(&context->viewport_lock);
    *last = (kvm_window_viewport){ width, height, dpi, last->revision + 1u };
    lib_bool notify = !context->viewport_pending;
    context->viewport_pending = LIB_TRUE;
    lib_win32_release_srwlock_exclusive(&context->viewport_lock);
    if (notify) {
        const kvm_input_event event = { .type = KVM_EVENT_WINDOW_VIEWPORT_CHANGED };
        (void)win32_window_emit_normalized(context, &event);
    }
}

static void win32_window_enforce_aspect(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_status status;
    if (context == LIB_NULL || context->correcting_aspect != LIB_FALSE ||
        context->surface_width == 0u || context->surface_height == 0u) return;
    if (lib_win32_is_iconic(window)) return;
    kvm_win32_snap snap = kvm_win32_snap_state(window);
    kvm_win32_size_basis basis = snap != KVM_WIN32_SNAP_NONE ? KVM_WIN32_SIZE_FIT :
        context->snap == KVM_WIN32_SNAP_SIDE ? KVM_WIN32_SIZE_HEIGHT : KVM_WIN32_SIZE_WIDTH;
    /* Observe native state before our synchronous correction. Nested size
       messages must neither consume restoration nor replace the chosen axis. */
    context->snap = snap;
    context->correcting_aspect = LIB_TRUE;
    status = kvm_win32_enforce_client_aspect(window, context->surface_width,
        context->surface_height, basis);
    context->correcting_aspect = LIB_FALSE;
    if (status != LIB_STATUS_OK) kvm_component_fail(&context->component->base, status);
}

static void win32_window_resize_client(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_u32 width, lib_u32 height,
    lib_bool automatic)
{
    if (window == LIB_NULL || context == LIB_NULL || width == 0u || height == 0u ||
        (context->client_surface_width == width &&
         context->client_surface_height == height)) return;
    lib_u64 target_width = width, target_height = height;
    lib_bool initial = context->scale_source == 0u;
    if (automatic && !initial) {
        lib_u32 pixels = context->scale_pixels;
        lib_u32 source = context->scale_source;
        /* A snapped window uses its current region without replacing the
           scale to restore when the window leaves that state. */
        if (context->snap != KVM_WIN32_SNAP_NONE && context->client_width > 0 &&
            context->client_surface_width != 0u) {
            pixels = (lib_u32)context->client_width;
            source = context->client_surface_width;
        }
        target_width = ((lib_u64)width * pixels + source / 2u) / source;
        target_height = ((lib_u64)height * pixels + source / 2u) / source;
    }
    if (target_width == 0u) target_width = 1u;
    if (target_height == 0u) target_height = 1u;
    if (target_width > LIB_INT32_MAX || target_height > LIB_INT32_MAX) {
        kvm_component_fail(&context->component->base, LIB_STATUS_UNSUPPORTED);
        return;
    }
    /* Programmatic size changes must not replace the user's scale with a
       rounded intermediate ratio or enforce the previous frame's aspect. */
    context->correcting_aspect = LIB_TRUE;
    lib_status status = kvm_win32_resize_client(window, (lib_u32)target_width,
        (lib_u32)target_height, automatic && initial);
    context->correcting_aspect = LIB_FALSE;
    if (status != LIB_STATUS_OK) {
        kvm_component_fail(&context->component->base, status);
        return;
    }
    context->client_surface_width = width;
    context->client_surface_height = height;
    if (initial || !automatic) {
        win32_window_capture_client_size(window, context);
        if (context->client_width > 0 && context->client_height > 0) {
            context->scale_pixels = (lib_u32)context->client_width;
            /* A native minimum is not an initial user-selected enlargement. */
            if (initial && automatic && context->scale_pixels > width)
                context->scale_pixels = width;
            context->scale_source = width;
        }
    }
}

static lib_bool win32_window_cursor_rect(lib_win32_hwnd window,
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

static lib_bool win32_window_invalidate(lib_win32_hwnd window,
    kvm_win32_window_context *context, const lib_win32_rect *rect)
{
    if (lib_win32_invalidate_rect(window, rect, LIB_WIN32_FALSE)) return LIB_TRUE;
    kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
    return LIB_FALSE;
}

static void win32_window_advance_cursor_blink(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_win32_rect cursor;
    lib_win32_dword now = lib_win32_get_tick_count();
    lib_win32_dword periods;

    /* KillTimer does not remove an already queued tick. The frozen/due guards
     * also prevent an old tick from advancing a newly unfrozen phase early. */
    if (!win32_window_accepting_input(context) || context->frozen ||
        context->frame == LIB_NULL || (context->frame->text == LIB_NULL && context->frame->graphics == LIB_NULL) || context->frame->graphics ||
        context->frame->text->base.cursor_mode != KVM_CURSOR_HOST ||
        (lib_win32_long)(now - context->cursor_blink_due) < 0)
        return;
    periods = (now - context->cursor_blink_due) / WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS + 1u;
    if ((periods & 1u) != 0u)
        context->cursor_blink_visible = context->cursor_blink_visible == LIB_FALSE;
    context->cursor_blink_due += periods * WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS;
    if (win32_window_cursor_rect(window, context, &cursor))
        (void)win32_window_invalidate(window, context, &cursor);
}

static lib_i32 win32_window_transition(kvm_win32_window_context *context,
    lib_win32_wparam key, lib_win32_lparam lparam, lib_bool released)
{
    base_keyboard_record record = {
        BASE_KEYBOARD_TRANSITION, (lib_u16)((lparam >> 16) & 0xffu),
        (lib_u16)key, 0u,
        kvm_window_keyboard_flags_from_lparam((lib_u64)lparam),
        kvm_window_modifiers_from_key_state(), !released, (lib_u16)lparam };
    return kvm_keyboard_submit_record(&context->keyboard_normalizer,
        &context->component->base.hotkey_matcher, context,
        win32_window_emit_normalized, &record);
}

static lib_i32 win32_window_mouse_clamp(lib_i64 value)
{
    return value > LIB_INT32_MAX ? LIB_INT32_MAX :
        value < LIB_INT32_MIN ? LIB_INT32_MIN : (lib_i32)value;
}

static void win32_window_emit_mouse(kvm_win32_window_context *context,
    lib_i32 dx, lib_i32 dy, lib_u32 buttons)
{
    kvm_input_event event = { 0 };

    event.type = KVM_EVENT_MOUSE;
    event.data.mouse.delta_x = dx;
    event.data.mouse.delta_y = dy;
    event.data.mouse.relative = LIB_TRUE;
    event.data.mouse.buttons = buttons;
    (void)win32_window_emit_normalized(context, &event);
}

static void win32_window_flush_mouse(kvm_win32_window_context *context)
{
    if (context == LIB_NULL || !context->mouse_delivery_posted) return;
    context->mouse_delivery_posted = LIB_FALSE;
    win32_window_emit_mouse(context,
        win32_window_mouse_clamp(context->pending_mouse_dx),
        win32_window_mouse_clamp(context->pending_mouse_dy),
        context->pending_mouse_buttons);
    context->pending_mouse_dx = 0;
    context->pending_mouse_dy = 0;
}

static void win32_window_queue_mouse(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_i32 dx, lib_i32 dy)
{
    if (window == LIB_NULL || context == LIB_NULL) return;
    context->pending_mouse_dx += dx;
    context->pending_mouse_dy += dy;
    context->pending_mouse_buttons =
        (context->left_button ? BASE_MOUSE_BUTTON_LEFT : 0u) |
        (context->right_button ? BASE_MOUSE_BUTTON_RIGHT : 0u);
    if (context->mouse_delivery_posted) return;
    context->mouse_delivery_posted = LIB_TRUE;
    if (!lib_win32_post_message_a(window, WIN32_WINDOW_MOUSE_READY, 0u, 0))
        win32_window_flush_mouse(context);
}

static void win32_window_release_mouse(kvm_win32_window_context *context);

static void win32_window_mouse(lib_win32_hwnd window, kvm_win32_window_context *context,
    lib_win32_lparam record)
{
    lib_i32 dx = 0;
    lib_i32 dy = 0;

    if (!win32_window_accepting_content_input(context)) return;
    if (!kvm_win32_mouse_move(&context->mouse, record, context->client_width,
            context->client_height, context->surface_width, context->surface_height,
            &dx, &dy)) {
        win32_window_release_mouse(context);
        return;
    }
    if (dx != 0 || dy != 0)
        win32_window_queue_mouse(window, context, dx, dy);
}

static void win32_window_release_mouse(kvm_win32_window_context *context)
{
    if (context == LIB_NULL) return;
    win32_window_flush_mouse(context);
    /* left/right_button is content state only. A real content press must never
     * survive a host capture release, whereas the host-only capture gesture
     * leaves both bits clear and therefore emits nothing here. */
    lib_bool notify_release = (context->left_button || context->right_button) &&
        win32_window_accepting_input(context);
    context->left_button = LIB_FALSE;
    context->right_button = LIB_FALSE;
    if (notify_release) win32_window_emit_mouse(context, 0, 0, 0u);
    if (kvm_win32_mouse_release(&context->mouse) != LIB_STATUS_OK)
        kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
}

static lib_bool win32_window_reset_input(kvm_win32_window_context *context)
{
    if (!win32_window_accepting_input(context)) return LIB_FALSE;
    if (!kvm_component_reset_input(&context->component->base)) return LIB_FALSE;
    lib_memory_set(&context->keyboard_normalizer, 0,
        sizeof(context->keyboard_normalizer));
    return LIB_TRUE;
}

static void win32_window_capture_mouse(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_status status;
    if (!win32_window_accepting_content_input(context))
        return;
    status = kvm_win32_mouse_capture(&context->mouse, window);
    /* Focus/capture can legitimately be declined by the desktop. */
    if (status == LIB_STATUS_INVALID_STATE) return;
    if (status != LIB_STATUS_OK) {
        kvm_component_fail(&context->component->base, status);
        return;
    }
    win32_window_set_client_cursor(context, 1);
}

static void win32_window_consume_frame(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    lib_u32 width;
    lib_u32 height;
    lib_win32_rect old_cursor = {0}, new_cursor = {0};
    const kvm_cursor_mode old_mode = context->frame == LIB_NULL || context->frame->graphics ?
        KVM_CURSOR_DISABLED : context->frame->text->base.cursor_mode;
    lib_bool old_visible = win32_window_cursor_visible(context) &&
        win32_window_cursor_rect(window, context, &old_cursor);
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
    if (!kvm_window_frame_size(context->frame, &width, &height)) {
        kvm_component_fail(&context->component->base, LIB_STATUS_UNSUPPORTED);
        goto failed;
    }
    if (!win32_window_ensure_surface(window, context, width, height)) {
        kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
        goto failed;
    }
    if (context->policy == KVM_WINDOW_CONTENT_FIXED)
        win32_window_resize_client(window, context, width, height, LIB_TRUE);
    if (!win32_window_accepting_input(context)) goto failed;
    {
        kvm_window_rect changed;
        kvm_window_rect changed_target;
        kvm_window_rect display;
        lib_win32_rect target;
        if (kvm_window_render_frame(context->frame, context->surface_pixels,
                context->surface_width, context->surface_height,
                &context->surface_valid, &changed) &&
            win32_window_display_rect(context, width, height, &display)) {
            kvm_window_map_dirty_rect(&changed, &display, width, height, &changed_target);
            kvm_win32_rect_store(&target, &changed_target);
            if (!win32_window_invalidate(window, context, &target)) goto failed;
        }
    }
    new_visible = win32_window_cursor_visible(context) &&
        win32_window_cursor_rect(window, context, &new_cursor);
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

static void win32_window_set_policy(lib_win32_hwnd window,
    kvm_win32_window_context *context, kvm_window_content_policy policy)
{
    if (context->policy == policy) return;
    context->policy = policy;
    context->snap = KVM_WIN32_SNAP_NONE;
    context->sizing = LIB_FALSE;
    if (policy == KVM_WINDOW_CONTENT_ADAPTIVE) {
        union {
            lib_win32_farproc address;
            lib_win32_get_dpi_for_window_proc call;
        } dpi;
        dpi.address = lib_win32_get_proc_address(
            lib_win32_get_module_handle_a("user32.dll"), "GetDpiForWindow");
        context->get_dpi = dpi.call;
        win32_window_capture_client_size(window, context);
        win32_window_report_viewport(window, context);
        return;
    }
    win32_window_withdraw_viewport(context);
    if (lib_win32_is_zoomed(window))
        lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
    context->client_surface_width = 0u;
    win32_window_resize_client(window, context, context->surface_width,
        context->surface_height, LIB_TRUE);
}

static lib_bool win32_window_set_frozen(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_bool frozen)
{
    if (context->frozen == frozen) return LIB_TRUE;
    if (frozen) {
        win32_window_release_mouse(context);
        if (!win32_window_accepting_input(context)) return LIB_FALSE;
        if (!win32_window_reset_input(context)) return LIB_FALSE;
    } else {
        (void)lib_win32_set_foreground_window(window);
        if (!win32_window_accepting_input(context)) return LIB_FALSE;
        (void)lib_win32_set_focus(window);
        if (!win32_window_accepting_input(context)) return LIB_FALSE;
        context->cursor_blink_visible = LIB_TRUE;
        context->cursor_blink_due = lib_win32_get_tick_count() +
            WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS;
    }
    context->frozen = frozen;
    if (context->policy == KVM_WINDOW_CONTENT_ADAPTIVE) {
        if (frozen) win32_window_withdraw_viewport(context);
        else win32_window_report_viewport(window, context);
    }
    if (context->frozen ?
        !lib_win32_kill_timer(window, WIN32_WINDOW_CURSOR_TIMER) :
        !lib_win32_set_timer(window, WIN32_WINDOW_CURSOR_TIMER,
            WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS, LIB_NULL)) {
        kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    return win32_window_invalidate(window, context, LIB_NULL);
}

static lib_bool win32_window_consume_mailboxes(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    kvm_component_control control;

    if (context == LIB_NULL || context->component == LIB_NULL) return LIB_FALSE;
    while (win32_window_accepting_input(context) &&
        kvm_component_mailboxes_take_control(&context->component->base.mailboxes,
            &control)) {
        if (control.kind == KVM_COMPONENT_CONTROL_STOP) {
            lib_atomic_i32_store_explicit(&context->component->base.stopping, 1,
                LIB_MEMORY_ORDER_RELEASE);
            return LIB_FALSE;
        }
        if (control.kind > KVM_WINDOW_CONTROL_SET_CONTENT_POLICY ||
            (control.kind == KVM_WINDOW_CONTROL_SET_TITLE &&
                lib_memory_find(control.payload, '\0', KVM_WINDOW_TITLE_CAPACITY) == LIB_NULL) ||
            (control.kind == KVM_WINDOW_CONTROL_SET_FROZEN && control.payload[0] > 1u)) {
            kvm_component_fail(&context->component->base, LIB_STATUS_INVALID_ARGUMENT);
            return LIB_FALSE;
        }
        if (control.kind == KVM_WINDOW_CONTROL_SET_TITLE) {
            if (!kvm_window_apply_title(window, (char *)control.payload)) {
                kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
                return LIB_FALSE;
            }
        } else if (control.kind == KVM_WINDOW_CONTROL_SET_FROZEN) {
            if (!win32_window_set_frozen(window, context, control.payload[0])) return LIB_FALSE;
        } else if (control.kind == KVM_WINDOW_CONTROL_SET_CONTENT_POLICY)
            win32_window_set_policy(window, context, (kvm_window_content_policy)control.payload[0]);
        else if (control.kind == KVM_WINDOW_CONTROL_RELEASE_MOUSE)
            win32_window_release_mouse(context);
        else if (control.kind == KVM_WINDOW_CONTROL_REQUEST_ACK) {
            const kvm_input_event ack = { .type = KVM_EVENT_WINDOW_ACK };
            win32_window_consume_frame(window, context);
            (void)win32_window_emit_normalized(context, &ack);
        }
    }
    return win32_window_accepting_input(context);
}

static lib_status win32_window_notify(void *opaque)
{
    kvm_win32_window_context *context = opaque;
    if (lib_win32_interlocked_exchange(&context->notification_pending, 1))
        return LIB_STATUS_OK;
    /* Asynchronous across threads, also delivered by native modal loops.
     * Unlike posted messages this does not consume the posted-message quota.
     * Same-thread delivery can reenter; the sole consumer below guards it. */
    if (lib_win32_send_notify_message_w(context->window,
            WIN32_WINDOW_MAILBOX_READY, 0, 0)) return LIB_STATUS_OK;
    lib_win32_interlocked_exchange(&context->notification_pending, 0);
    return LIB_STATUS_IO_ERROR;
}

static void win32_window_button(lib_win32_hwnd window, kvm_win32_window_context *context,
    lib_bool *button, lib_bool pressed)
{
    if (!win32_window_accepting_content_input(context)) return;
    /* The first click captures the host mouse. Only release a guest-visible press. */
    if (!kvm_win32_mouse_captured(&context->mouse)) {
        if (pressed) win32_window_capture_mouse(window, context);
        return;
    }
    if (!pressed && !*button) return;
    win32_window_flush_mouse(context);
    *button = pressed;
    win32_window_emit_mouse(context, 0, 0,
        (context->left_button ? BASE_MOUSE_BUTTON_LEFT : 0u) |
        (context->right_button ? BASE_MOUSE_BUTTON_RIGHT : 0u));
}

static void win32_window_fixed_size(lib_win32_hwnd window,
    kvm_win32_window_context *context)
{
    kvm_win32_snap previous_snap = context->snap;
    win32_window_enforce_aspect(window, context);
    /* Restoring a native snap chooses the restored window's scale. */
    if (!context->correcting_aspect && previous_snap != KVM_WIN32_SNAP_NONE &&
        context->snap == KVM_WIN32_SNAP_NONE && context->client_width > 0 &&
        context->client_height > 0 && context->surface_width != 0u) {
        context->scale_pixels = (lib_u32)context->client_width;
        context->scale_source = context->surface_width;
    }
}

static void win32_window_end_move(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    context->moving = LIB_FALSE;
    if (context->policy == KVM_WINDOW_CONTENT_ADAPTIVE)
        win32_window_report_viewport(window, context);
    else if (context->sizing && context->client_width > 0 &&
        context->client_height > 0 && context->surface_width != 0u) {
        context->scale_pixels = (lib_u32)context->client_width;
        context->scale_source = context->surface_width;
    }
    context->sizing = LIB_FALSE;
}

static lib_win32_lresult LIB_WIN32_CALLBACK win32_window_proc(lib_win32_hwnd window, lib_win32_uint message,
    lib_win32_wparam wparam, lib_win32_lparam lparam)
{
    kvm_win32_window_context *context;

    if (message == LIB_WIN32_WM_NCCREATE) {
        lib_win32_createstructw *create = (lib_win32_createstructw *)lparam;
        lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA, (lib_win32_long_ptr)create->lpCreateParams);
        if (win32_window_context(window) != create->lpCreateParams) return LIB_WIN32_FALSE;
    }
    context = win32_window_context(window);
    if (context == LIB_NULL) return lib_win32_def_window_proc_w(window, message, wparam, lparam);
    switch (message) {
    case LIB_WIN32_WM_GETMINMAXINFO:
        /* Manual sizing is not limited by the virtual desktop. */
        ((lib_win32_minmaxinfo *)lparam)->ptMaxTrackSize.x = LIB_INT32_MAX;
        ((lib_win32_minmaxinfo *)lparam)->ptMaxTrackSize.y = LIB_INT32_MAX;
        return 0;
    case LIB_WIN32_WM_TIMER:
        if (wparam == WIN32_WINDOW_CURSOR_TIMER) {
            win32_window_advance_cursor_blink(window, context);
            return 0;
        }
        break;
    case WIN32_WINDOW_MAILBOX_READY:
        context->notified = LIB_TRUE;
        if (context->consuming) return 0;
        context->consuming = LIB_TRUE;
        do {
            context->notified = LIB_FALSE;
            lib_win32_interlocked_exchange(&context->notification_pending, 0);
            if (win32_window_consume_mailboxes(window, context))
                win32_window_consume_frame(window, context);
        } while (context->notified && win32_window_accepting_input(context));
        /* Unwind native move/size/menu loops before the worker's cleanup. */
        if (!win32_window_accepting_input(context))
            lib_win32_send_message_a(window, LIB_WIN32_WM_CANCELMODE, 0, 0);
        context->consuming = LIB_FALSE;
        return 0;
    case WIN32_WINDOW_MOUSE_READY:
        win32_window_flush_mouse(context);
        return 0;
    case LIB_WIN32_WM_PAINT:
        {
            lib_win32_paintstruct paint;
            lib_win32_hdc dc = lib_win32_begin_paint(window, &paint);
            lib_i32 painted = dc != LIB_NULL && win32_window_paint(context, dc);
            /* End the paint transaction even if drawing failed. */
            if (dc != LIB_NULL && !lib_win32_end_paint(window, &paint)) painted = 0;
            if (!painted) kvm_component_fail(&context->component->base, LIB_STATUS_IO_ERROR);
        }
        return 0;
    case LIB_WIN32_WM_DPICHANGED:
        if (context->policy == KVM_WINDOW_CONTENT_ADAPTIVE)
            win32_window_report_viewport(window, context);
        break;
    case LIB_WIN32_WM_SIZE: {
        win32_window_capture_client_size(window, context);
        if (context->policy == KVM_WINDOW_CONTENT_ADAPTIVE)
            win32_window_report_viewport(window, context);
        else win32_window_fixed_size(window, context);
        if (!kvm_win32_mouse_refresh_bounds(&context->mouse))
            win32_window_release_mouse(context);
        (void)win32_window_invalidate(window, context, LIB_NULL);
        return 0;
    }
    case LIB_WIN32_WM_ENTERSIZEMOVE:
        context->moving = LIB_TRUE;
        context->sizing = LIB_FALSE;
        return 0;
    case LIB_WIN32_WM_EXITSIZEMOVE:
        win32_window_end_move(window, context);
        return 0;
    case LIB_WIN32_WM_MOVE:
        if (!kvm_win32_mouse_refresh_bounds(&context->mouse))
            win32_window_release_mouse(context);
        return 0;
    case LIB_WIN32_WM_CAPTURECHANGED:
        win32_window_release_mouse(context);
        return 0;
    case LIB_WIN32_WM_ERASEBKGND:
        return 1;
    case LIB_WIN32_WM_NCLBUTTONDBLCLK:
        if (context->policy == KVM_WINDOW_CONTENT_ADAPTIVE) break;
        if (wparam == LIB_WIN32_HTCAPTION) {
            context->snap = KVM_WIN32_SNAP_NONE;
            context->correcting_aspect = LIB_TRUE;
            if (kvm_win32_snap_state(window) != KVM_WIN32_SNAP_NONE)
                lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
            context->correcting_aspect = LIB_FALSE;
            context->client_surface_width = 0u;
            context->client_surface_height = 0u;
            if (context->surface_width != 0u)
                win32_window_resize_client(window, context, context->surface_width,
                    context->surface_height, LIB_FALSE);
            return 0;
        }
        break;
    case LIB_WIN32_WM_SYSCOMMAND:
        if (context->policy == KVM_WINDOW_CONTENT_ADAPTIVE) break;
        if ((wparam & 0xfff0u) == LIB_WIN32_SC_MAXIMIZE) {
            if (context->surface_width != 0u && context->surface_height != 0u) {
                context->snap = KVM_WIN32_SNAP_NONE;
                context->correcting_aspect = LIB_TRUE;
                if (kvm_win32_snap_state(window) != KVM_WIN32_SNAP_NONE)
                    lib_win32_show_window(window, LIB_WIN32_SW_RESTORE);
                lib_status status = kvm_win32_maximize_client(window, context->surface_width,
                    context->surface_height);
                context->correcting_aspect = LIB_FALSE;
                win32_window_capture_client_size(window, context);
                if (status == LIB_STATUS_OK && context->client_width > 0) {
                    context->scale_pixels = (lib_u32)context->client_width;
                    context->scale_source = context->surface_width;
                }
                if (status != LIB_STATUS_OK) kvm_component_fail(&context->component->base, status);
            }
            return 0;
        }
        break;
    case LIB_WIN32_WM_SIZING:
        if (context->policy == KVM_WINDOW_CONTENT_ADAPTIVE) break;
        {
            lib_status status = kvm_win32_constrain_sizing(window, wparam,
                (lib_win32_rect *)lparam, context->surface_width, context->surface_height);
            if (status == LIB_STATUS_UNSUPPORTED) break;
            if (status != LIB_STATUS_OK) kvm_component_fail(&context->component->base, status);
            else context->sizing = LIB_TRUE;
            return LIB_WIN32_TRUE;
        }
    case LIB_WIN32_WM_KEYDOWN:
    case LIB_WIN32_WM_SYSKEYDOWN:
        if (win32_window_accepting_input(context) &&
            win32_window_transition(context, wparam, lparam, 0) == BASE_KEYBOARD_UNMAPPED) {
            lib_win32_msg native = { 0 };
            native.hwnd = window; native.message = message;
            native.wParam = wparam; native.lParam = lparam;
            /* Only unmapped keys may produce characters. Accepted physical
             * input has no second WM_CHAR stream to correlate or suppress. */
            lib_win32_translate_message(&native);
        }
        return 0;
    case LIB_WIN32_WM_KEYUP:
    case LIB_WIN32_WM_SYSKEYUP:
        if (win32_window_accepting_input(context))
            win32_window_transition(context, wparam, lparam, 1);
        return 0;
    case LIB_WIN32_WM_CHAR:
    case LIB_WIN32_WM_SYSCHAR:
        if (win32_window_accepting_input(context)) {
            base_keyboard_record record = {
                BASE_KEYBOARD_CHARACTER, (lib_u16)((lparam >> 16) & 0xffu),
                0u, (lib_u16)wparam, 0u, 0u, LIB_TRUE, (lib_u16)lparam };
            (void)kvm_keyboard_submit_record(&context->keyboard_normalizer,
                &context->component->base.hotkey_matcher, context,
                win32_window_emit_normalized, &record);
        }
        return 0;
    case LIB_WIN32_WM_INPUT:
        if (kvm_win32_mouse_captured(&context->mouse))
            win32_window_mouse(window, context, lparam);
        /* Foreground raw input requires default processing for OS cleanup. */
        return lib_win32_def_window_proc_w(window, message, wparam, lparam);
    case LIB_WIN32_WM_MOUSEMOVE:
        /* Legacy positions are not a second captured-motion stream. */
        return 0;
    case LIB_WIN32_WM_SETCURSOR:
        if (lib_win32_loword(lparam) == LIB_WIN32_HTCLIENT) {
            win32_window_set_client_cursor(context,
                kvm_win32_mouse_captured(&context->mouse));
            return LIB_WIN32_TRUE;
        }
        break;
    case LIB_WIN32_WM_LBUTTONDOWN:
    case LIB_WIN32_WM_LBUTTONUP:
        win32_window_button(window, context, &context->left_button, message == LIB_WIN32_WM_LBUTTONDOWN);
        return 0;
    case LIB_WIN32_WM_RBUTTONDOWN:
    case LIB_WIN32_WM_RBUTTONUP:
        win32_window_button(window, context, &context->right_button, message == LIB_WIN32_WM_RBUTTONDOWN);
        return 0;
    case LIB_WIN32_WM_KILLFOCUS:
        win32_window_release_mouse(context);
        (void)win32_window_reset_input(context);
        return 0;
    case LIB_WIN32_WM_ACTIVATEAPP:
        if (!wparam) {
            win32_window_release_mouse(context);
            (void)win32_window_reset_input(context);
        }
        break;
    case LIB_WIN32_WM_CLOSE:
        { kvm_input_event close_event = { 0 };
        win32_window_release_mouse(context);
        close_event.type = KVM_EVENT_WINDOW_CLOSE;
        (void)win32_window_emit_normalized(context, &close_event); }
        return 0;
    case LIB_WIN32_WM_DESTROY:
        win32_window_release_mouse(context);
        lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA, 0);
        return 0;
    }
    return lib_win32_def_window_proc_w(window, message, wparam, lparam);
}

static lib_status win32_window_destroy(kvm_win32_window_context *context, lib_win32_hwnd window)
{
    lib_status status = LIB_STATUS_OK;
    if (window != LIB_NULL && lib_win32_is_window(window) && !lib_win32_destroy_window(window))
        status = LIB_STATUS_IO_ERROR;
    if (win32_window_destroy_surface(context) != LIB_STATUS_OK) status = LIB_STATUS_IO_ERROR;
    if (context != LIB_NULL && context->transparent_cursor != LIB_NULL) {
        if (lib_win32_destroy_cursor(context->transparent_cursor)) context->transparent_cursor = LIB_NULL;
        else status = LIB_STATUS_IO_ERROR;
    }
    return status;
}

typedef struct kvm_window_win32_state {
    lib_win32_handle worker;
    lib_win32_handle ready;
    lib_win32_handle stop;
    lib_status startup_status;
    kvm_win32_window_context context;
} kvm_window_win32_state;

lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source_identity,
    kvm_window_viewport *out_viewport)
{
    if (!window || !out_viewport || window->base.source_identity != source_identity)
        return LIB_FALSE;
    kvm_window_win32_state *state = window->worker_state;
    kvm_win32_window_context *context = &state->context;
    lib_win32_acquire_srwlock_exclusive(&context->viewport_lock);
    lib_bool pending = context->viewport_pending;
    if (pending) {
        *out_viewport = context->viewport;
        context->viewport_pending = LIB_FALSE;
    }
    lib_win32_release_srwlock_exclusive(&context->viewport_lock);
    return pending;
}

static lib_win32_dword LIB_WIN32_WINAPI kvm_window_worker(void *opaque)
{
    kvm_window *component = (kvm_window *)opaque;
    kvm_window_win32_state *state = component == LIB_NULL ? LIB_NULL :
        (kvm_window_win32_state *)component->worker_state;
    kvm_win32_window_context *context;
    lib_win32_wndclassw klass;
    lib_win32_msg message;
    lib_win32_hwnd window;
    lib_i32 initial_left;
    lib_i32 initial_top;
    lib_i32 initial_width;
    lib_i32 initial_height;

    if (state == LIB_NULL) return 0u;
    context = &state->context;
    lib_win32_zero_memory(&klass, sizeof(klass));
    klass.lpfnWndProc = win32_window_proc;
    klass.hInstance = lib_win32_get_module_handle_a(LIB_NULL);
    /* Client cursor selection is explicit in WM_SETCURSOR.  A class arrow
       would be restored by Windows (and, in practice, an RDP client) as the
       pointer moves, defeating content capture. */
    klass.hCursor = LIB_NULL;
    klass.hbrBackground = (lib_win32_hbrush)lib_win32_get_stock_object(LIB_WIN32_BLACK_BRUSH);
    klass.lpszClassName = L"LibKvmWindow";
    if (lib_win32_register_class_w(&klass) == 0 && lib_win32_get_last_error() != LIB_WIN32_ERROR_CLASS_ALREADY_EXISTS) {
        state->startup_status = LIB_STATUS_INVALID_STATE;
        (void)lib_win32_set_event(state->ready);
        return 0u; /* Creator also observes worker exit. */
    }
    win32_window_initial_bounds(&initial_left, &initial_top, &initial_width,
        &initial_height);
    window = lib_win32_create_window_ex_w(0, klass.lpszClassName, L"",
        LIB_WIN32_WS_THICKFRAME | LIB_WIN32_WS_OVERLAPPED | LIB_WIN32_WS_CAPTION | LIB_WIN32_WS_SYSMENU |
        LIB_WIN32_WS_MINIMIZEBOX | LIB_WIN32_WS_MAXIMIZEBOX, initial_left, initial_top,
        initial_width, initial_height,
        LIB_NULL, LIB_NULL, klass.hInstance, context);
    if (window == LIB_NULL) {
        state->startup_status = LIB_STATUS_INVALID_STATE;
        (void)lib_win32_set_event(state->ready);
        return 0u; /* Creator also observes worker exit. */
    }
    state->startup_status = LIB_STATUS_IO_ERROR;
    if (!kvm_window_apply_title(window, component->initial_title)) goto startup_failed;
    context->transparent_cursor = win32_window_create_transparent_cursor();
    if (context->transparent_cursor == LIB_NULL) goto startup_failed;
    if (!context->frozen && !lib_win32_set_timer(window,
            WIN32_WINDOW_CURSOR_TIMER, WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS, LIB_NULL))
        goto startup_failed;
    context->window = window;
    state->startup_status = kvm_component_mailboxes_select_notify(&component->base.mailboxes,
        win32_window_notify, context);
    if (state->startup_status != LIB_STATUS_OK) goto startup_failed;
    kvm_win32_mouse_reset(&context->mouse);
    lib_win32_send_message_a(window, WIN32_WINDOW_MAILBOX_READY, 0, 0);
    lib_win32_show_window(window, LIB_WIN32_SW_SHOW);
    lib_win32_update_window(window);
    lib_win32_set_foreground_window(window);
    lib_win32_set_focus(window);
    if (!lib_win32_set_event(state->ready)) {
        state->startup_status = LIB_STATUS_IO_ERROR;
        kvm_component_fail(&component->base, LIB_STATUS_IO_ERROR);
    }
    while (lib_win32_is_window(window) && win32_window_accepting_input(context)) {
        lib_win32_dword wait = lib_win32_msg_wait_for_multiple_objects(
            1u, &state->stop, LIB_WIN32_FALSE,
            LIB_WIN32_INFINITE, LIB_WIN32_QS_ALLINPUT);
        if (wait == LIB_WIN32_WAIT_OBJECT_0) break;
        if (wait == LIB_WIN32_WAIT_FAILED) {
            kvm_component_fail(&component->base, LIB_STATUS_IO_ERROR);
        }
        while (win32_window_accepting_input(context) &&
            lib_win32_peek_message_w(&message, LIB_NULL, 0, 0, LIB_WIN32_PM_REMOVE)) {
            if (message.message == LIB_WIN32_WM_QUIT) {
                kvm_component_fail(&component->base, LIB_STATUS_IO_ERROR);
                break;
            }
            lib_win32_dispatch_message_w(&message);
        }
    }
    if (!lib_win32_is_window(window)) kvm_component_fail(&component->base, LIB_STATUS_IO_ERROR);
    win32_window_release_mouse(context);
    lib_status cleanup = win32_window_destroy(context, window);
    kvm_component_retire(&component->base, cleanup);
    return (lib_win32_dword)cleanup;

startup_failed:
    (void)win32_window_destroy(context, window);
    (void)lib_win32_set_event(state->ready);
    return 0u; /* Creator observes worker exit and the original startup status. */
}

lib_status kvm_window_worker_start(kvm_window *component)
{
    kvm_window_win32_state *state;
    lib_status startup_status;
    lib_win32_handle completion[2];
    lib_win32_dword wait;

    if (component == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    state = lib_allocate_zero(1u, sizeof(*state));
    if (state == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    state->context.viewport_lock = (lib_win32_srwlock)LIB_WIN32_SRWLOCK_INIT;
    state->context.component = component;
    state->context.frozen = component->initial_frozen;
    state->context.cursor_blink_visible = LIB_TRUE;
    state->context.cursor_blink_due = lib_win32_get_tick_count() +
        WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS;
    state->ready = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    if (state->ready == LIB_NULL) {
        lib_release(state); return LIB_STATUS_NO_MEMORY;
    }
    state->stop = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    if (state->stop == LIB_NULL) {
        lib_win32_close_handle(state->ready);
        lib_release(state); return LIB_STATUS_NO_MEMORY;
    }
    component->worker_state = state;
    state->worker = lib_win32_create_thread(LIB_NULL, 0u, kvm_window_worker, component, 0u, LIB_NULL);
    if (state->worker == LIB_NULL) {
        component->worker_state = LIB_NULL;
        lib_win32_close_handle(state->ready);
        lib_win32_close_handle(state->stop);
        lib_release(state); return LIB_STATUS_NO_MEMORY;
    }
    completion[0] = state->ready;
    completion[1] = state->worker;
    wait = lib_win32_wait_for_multiple_objects(2u, completion, LIB_WIN32_FALSE, LIB_WIN32_INFINITE);
    if (wait != LIB_WIN32_WAIT_OBJECT_0 || state->startup_status != LIB_STATUS_OK) {
        startup_status = state->startup_status;
        if (wait != LIB_WIN32_WAIT_OBJECT_0 &&
            wait != LIB_WIN32_WAIT_OBJECT_0 + 1u)
            startup_status = LIB_STATUS_IO_ERROR;
        if (startup_status == LIB_STATUS_OK) startup_status = LIB_STATUS_IO_ERROR;
        /* An unsuccessful wait is not permission to free a live worker. */
        (void)kvm_window_worker_join(component);
        return startup_status;
    }
    return LIB_STATUS_OK;
}

lib_status kvm_window_worker_join(kvm_window *component)
{
    kvm_window_win32_state *state;
    lib_win32_dword result = LIB_STATUS_OK;
    if (component == LIB_NULL || (state = (kvm_window_win32_state *)
            component->worker_state) == LIB_NULL) return LIB_STATUS_OK;
    /* STOP closes normal admission. This terminal wake exits the native
     * message wait even if the ordinary mailbox notification failed. */
    lib_win32_dword timeout = lib_win32_set_event(state->stop) ? LIB_WIN32_INFINITE : 0u;
    if (lib_win32_wait_for_single_object(state->worker, timeout) != LIB_WIN32_WAIT_OBJECT_0)
        lib_process_exit_immediate(LIB_STATUS_INTERNAL_ERROR);
    if (!lib_win32_get_exit_code_thread(state->worker, &result) || timeout == 0u) result = LIB_STATUS_IO_ERROR;
    if (!lib_win32_close_handle(state->worker)) result = LIB_STATUS_IO_ERROR;
    if (!lib_win32_close_handle(state->ready)) result = LIB_STATUS_IO_ERROR;
    if (!lib_win32_close_handle(state->stop)) result = LIB_STATUS_IO_ERROR;
    component->worker_state = LIB_NULL;
    lib_release(state);
    return (lib_status)result;
}
