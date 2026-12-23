#include "lib/types/atomic_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/process_interface.h"
#include "kvm/window/window.h"
#include "kvm/window/render.h"

#include "kvm/window/win32/presentation.h"
#include "kvm/base/input_interface.h"
#include "kvm/window/win32/input.h"
#include "kvm/base/mailbox_interface.h"
#include "kvm/window/win32/mouse.h"

#include "lib/types/os_window_interface.h"
#include "lib/types/os_text_interface.h"

lib_bool kvm_window_platform_title(kvm_window_state *state, const char *title)
{
    lib_win32_hwnd window = ((kvm_win32_window_context *)state)->window;
    lib_win32_wchar wide[KVM_WINDOW_TITLE_CAPACITY];
    return lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, title, -1, wide,
        KVM_WINDOW_TITLE_CAPACITY) != 0 && lib_win32_set_window_text_w(window, wide);
}

#define WIN32_WINDOW_MAILBOX_READY (LIB_WIN32_WM_APP + 1u)
#define WIN32_WINDOW_MOUSE_READY (LIB_WIN32_WM_APP + 2u)

static kvm_win32_window_context *win32_window_context(lib_win32_hwnd window)
{
    return (kvm_win32_window_context *)
        lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA);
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
    if (captured && context->transparent_cursor != LIB_NULL)
        lib_win32_set_cursor(context->transparent_cursor);
    else
        lib_win32_set_cursor(lib_win32_load_cursor_a(LIB_NULL, LIB_WIN32_IDC_ARROW));
}

lib_bool kvm_window_platform_viewport(kvm_window_state *state, kvm_window_viewport *out)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    lib_win32_hwnd window = context->window;
    if (context->geometry.moving || context->geometry.client_width <= 0 ||
        context->geometry.client_height <= 0 || lib_win32_is_iconic(window)) return LIB_FALSE;
    out->width = (lib_u32)context->geometry.client_width;
    out->height = (lib_u32)context->geometry.client_height;
    out->dpi = context->get_dpi ? context->get_dpi(window) : 0u;
    return LIB_TRUE;
}

static base_keyboard_result win32_window_transition(kvm_win32_window_context *context,
    lib_win32_wparam key, lib_win32_lparam lparam, lib_bool released)
{
    if (!kvm_window_running(&context->logic)) return BASE_KEYBOARD_REJECTED;
    base_keyboard_record record = {
        BASE_KEYBOARD_TRANSITION, (lib_u16)((lparam >> 16) & 0xffu),
        (lib_u16)key, 0u,
        kvm_window_keyboard_flags_from_lparam((lib_u64)lparam),
        kvm_window_modifiers_from_key_state(), !released, (lib_u16)lparam };
    return kvm_window_key(&context->logic, &record);
}

static void win32_window_mouse(lib_win32_hwnd window, kvm_win32_window_context *context,
    lib_win32_lparam record)
{
    lib_i32 dx, dy;

    if (!kvm_window_accepts_content(&context->logic)) return;
    kvm_window_rect display;
    (void)kvm_window_display_rect(&context->logic, &display);
    if (!kvm_win32_mouse_move(&context->mouse, record,
            display.right - display.left, display.bottom - display.top,
            context->surface.width, context->surface.height, &dx, &dy)) {
        kvm_window_drop_capture(&context->logic);
        return;
    }
    if ((dx || dy) && kvm_window_queue_mouse(&context->logic, dx, dy) &&
        !lib_win32_post_message_a(window, WIN32_WINDOW_MOUSE_READY, 0u, 0))
        kvm_window_flush_mouse(&context->logic);
}

void kvm_window_platform_release(kvm_window_state *state)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    if (kvm_win32_mouse_release(&context->mouse) != LIB_STATUS_OK)
        kvm_component_fail(&context->logic.component->base, LIB_STATUS_IO_ERROR);
}

lib_status kvm_window_platform_capture(kvm_window_state *state)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    lib_status status = kvm_win32_mouse_capture(&context->mouse, context->window);
    if (status == LIB_STATUS_OK) win32_window_set_client_cursor(context, 1);
    return status;
}

lib_u32 kvm_window_platform_ticks(void)
{
    return lib_win32_get_tick_count();
}

lib_bool kvm_window_platform_focus(kvm_window_state *state)
{
    kvm_win32_window_context *context = (kvm_win32_window_context *)state;
    lib_win32_hwnd window = context->window;
    (void)lib_win32_set_foreground_window(window);
    if (!kvm_window_running(state)) return LIB_FALSE;
    (void)lib_win32_set_focus(window);
    return kvm_window_running(state);
}

lib_bool kvm_window_platform_timer(kvm_window_state *state, lib_u32 interval)
{
    lib_win32_hwnd window = ((kvm_win32_window_context *)state)->window;
    return interval ? lib_win32_set_timer(window, WIN32_WINDOW_CURSOR_TIMER, interval, LIB_NULL) != 0 :
        lib_win32_kill_timer(window, WIN32_WINDOW_CURSOR_TIMER) != 0;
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

static void win32_window_update_clip(kvm_win32_window_context *context)
{
    if (!kvm_win32_mouse_refresh_bounds(&context->mouse))
        kvm_window_drop_capture(&context->logic);
}

static void win32_window_drain_mailboxes(lib_win32_hwnd window, kvm_win32_window_context *context)
{
    context->notified = LIB_TRUE;
    if (context->consuming) return;
    context->consuming = LIB_TRUE;
    do {
        context->notified = LIB_FALSE;
        lib_win32_interlocked_exchange(&context->notification_pending, 0);
        (void)kvm_window_consume_mailboxes(&context->logic);
    } while (context->notified && kvm_window_running(&context->logic));
    /* Unwind native move/size/menu loops before the worker's cleanup. */
    if (!kvm_window_running(&context->logic))
        lib_win32_send_message_a(window, LIB_WIN32_WM_CANCELMODE, 0, 0);
    context->consuming = LIB_FALSE;
}

static void win32_window_lose_focus(kvm_win32_window_context *context)
{
    kvm_window_lose_focus(&context->logic);
    context->mouse.motion = (kvm_window_motion){0};
}

static lib_win32_lresult win32_window_management(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_win32_uint message,
    lib_win32_wparam wparam, lib_win32_lparam lparam)
{
    switch (message) {
    case LIB_WIN32_WM_GETMINMAXINFO:
        /* Manual sizing is not limited by the virtual desktop. */
        ((lib_win32_minmaxinfo *)lparam)->ptMaxTrackSize.x = LIB_INT32_MAX;
        ((lib_win32_minmaxinfo *)lparam)->ptMaxTrackSize.y = LIB_INT32_MAX;
        return 0;
    case LIB_WIN32_WM_DPICHANGED:
        kvm_window_report_viewport(&context->logic);
        break;
    case LIB_WIN32_WM_SIZE:
        kvm_window_platform_measure(&context->logic);
        kvm_window_size_changed(&context->logic);
        win32_window_update_clip(context);
        (void)kvm_window_platform_damage(&context->logic, LIB_NULL);
        return 0;
    case LIB_WIN32_WM_ENTERSIZEMOVE:
        context->geometry.moving = LIB_TRUE;
        context->geometry.sizing = LIB_FALSE;
        return 0;
    case LIB_WIN32_WM_EXITSIZEMOVE:
        context->geometry.moving = LIB_FALSE;
        kvm_window_end_move(&context->logic, context->geometry.sizing);
        context->geometry.sizing = LIB_FALSE;
        return 0;
    case LIB_WIN32_WM_MOVE:
        win32_window_update_clip(context);
        return 0;
    case LIB_WIN32_WM_NCLBUTTONDBLCLK:
        if (wparam == LIB_WIN32_HTCAPTION && kvm_window_zoom(&context->logic, LIB_TRUE)) return 0;
        break;
    case LIB_WIN32_WM_SYSCOMMAND:
        if ((wparam & 0xfff0u) == LIB_WIN32_SC_MAXIMIZE &&
            kvm_window_zoom(&context->logic, LIB_FALSE)) return 0;
        break;
    case LIB_WIN32_WM_SIZING:
        if (!kvm_window_constrains_sizing(&context->logic)) {
            if (context->geometry.moving && !context->geometry.sizing)
                win32_window_begin_sizing(window, context);
            break;
        }
        {
            lib_status status = kvm_win32_constrain_sizing(&context->logic, wparam,
                (lib_win32_rect *)lparam, context->surface.width, context->surface.height);
            if (status == LIB_STATUS_UNSUPPORTED) break;
            if (status != LIB_STATUS_OK) kvm_component_fail(&context->logic.component->base, status);
            else context->geometry.sizing = LIB_TRUE;
            return LIB_WIN32_TRUE;
        }
    case LIB_WIN32_WM_KILLFOCUS:
        win32_window_lose_focus(context);
        return 0;
    case LIB_WIN32_WM_ACTIVATEAPP:
        if (!wparam) win32_window_lose_focus(context);
        break;
    case LIB_WIN32_WM_CLOSE: {
        kvm_window_request_close(&context->logic);
        return 0;
    }
    case LIB_WIN32_WM_DESTROY:
        kvm_window_drop_capture(&context->logic);
        lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA, 0);
        return 0;
    }
    return lib_win32_def_window_proc_w(window, message, wparam, lparam);
}

static lib_win32_lresult win32_window_pointer(lib_win32_hwnd window,
    kvm_win32_window_context *context, lib_win32_uint message,
    lib_win32_wparam wparam, lib_win32_lparam lparam)
{
    lib_bool captured = context->mouse.captured;
    switch (message) {
    case LIB_WIN32_WM_LBUTTONDOWN:
    case LIB_WIN32_WM_LBUTTONDBLCLK:
    case LIB_WIN32_WM_LBUTTONUP:
        kvm_window_button(&context->logic, captured,
            LIB_MOUSE_BUTTON_LEFT, message != LIB_WIN32_WM_LBUTTONUP,
            message == LIB_WIN32_WM_LBUTTONDBLCLK);
        return 0;
    case LIB_WIN32_WM_RBUTTONDOWN:
    case LIB_WIN32_WM_RBUTTONDBLCLK:
    case LIB_WIN32_WM_RBUTTONUP:
        kvm_window_button(&context->logic, captured,
            LIB_MOUSE_BUTTON_RIGHT, message != LIB_WIN32_WM_RBUTTONUP,
            message == LIB_WIN32_WM_RBUTTONDBLCLK);
        return 0;
    case LIB_WIN32_WM_MBUTTONDOWN:
    case LIB_WIN32_WM_MBUTTONDBLCLK:
    case LIB_WIN32_WM_MBUTTONUP:
        kvm_window_button(&context->logic, captured,
            LIB_MOUSE_BUTTON_MIDDLE, message != LIB_WIN32_WM_MBUTTONUP,
            message == LIB_WIN32_WM_MBUTTONDBLCLK);
        return 0;
    case LIB_WIN32_WM_XBUTTONDOWN:
    case LIB_WIN32_WM_XBUTTONDBLCLK:
    case LIB_WIN32_WM_XBUTTONUP:
        kvm_window_button(&context->logic, captured,
            (wparam >> 16) == LIB_WIN32_XBUTTON1 ? LIB_MOUSE_BUTTON_X1 : LIB_MOUSE_BUTTON_X2,
            message != LIB_WIN32_WM_XBUTTONUP,
            message == LIB_WIN32_WM_XBUTTONDBLCLK);
        return LIB_WIN32_TRUE;
    case LIB_WIN32_WM_MOUSEWHEEL:
        kvm_window_wheel(&context->logic, captured, 0, (lib_i16)(wparam >> 16));
        return 0;
    case LIB_WIN32_WM_MOUSEHWHEEL:
        kvm_window_wheel(&context->logic, captured, (lib_i16)(wparam >> 16), 0);
        return 0;
    default:
        return lib_win32_def_window_proc_w(window, message, wparam, lparam);
    }
}

static lib_win32_lresult LIB_WIN32_CALLBACK win32_window_proc(lib_win32_hwnd window, lib_win32_uint message,
    lib_win32_wparam wparam, lib_win32_lparam lparam)
{
    kvm_win32_window_context *context;

    if (message == LIB_WIN32_WM_NCCREATE) {
        lib_win32_createstructw *create = (lib_win32_createstructw *)lparam;
        lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA, (lib_win32_long_ptr)create->lpCreateParams);
        context = create->lpCreateParams;
        if (win32_window_context(window) != context) return LIB_WIN32_FALSE;
        context->window = window;
    } else {
        context = win32_window_context(window);
    }
    if (context == LIB_NULL) return lib_win32_def_window_proc_w(window, message, wparam, lparam);
    if (message >= LIB_WIN32_WM_LBUTTONDOWN && message <= LIB_WIN32_WM_MOUSEHWHEEL)
        return win32_window_pointer(window, context, message, wparam, lparam);
    switch (message) {
    case LIB_WIN32_WM_TIMER:
        if (wparam == WIN32_WINDOW_CURSOR_TIMER) {
            kvm_window_advance_cursor_blink(&context->logic);
            return 0;
        }
        break;
    case WIN32_WINDOW_MAILBOX_READY:
        win32_window_drain_mailboxes(window, context);
        return 0;
    case WIN32_WINDOW_MOUSE_READY:
        kvm_window_flush_mouse(&context->logic);
        return 0;
    case LIB_WIN32_WM_PAINT:
        win32_window_present(window, context);
        return 0;
    case LIB_WIN32_WM_CAPTURECHANGED:
        kvm_window_drop_capture(&context->logic);
        return 0;
    case LIB_WIN32_WM_ERASEBKGND:
        return 1;
    case LIB_WIN32_WM_KEYDOWN:
    case LIB_WIN32_WM_SYSKEYDOWN:
        if (win32_window_transition(context, wparam, lparam, LIB_FALSE) == BASE_KEYBOARD_UNMAPPED) {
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
        (void)win32_window_transition(context, wparam, lparam, LIB_TRUE);
        return 0;
    case LIB_WIN32_WM_CHAR:
    case LIB_WIN32_WM_SYSCHAR:
        if (kvm_window_running(&context->logic)) {
            base_keyboard_record record = {
                BASE_KEYBOARD_CHARACTER, (lib_u16)((lparam >> 16) & 0xffu),
                0u, (lib_u16)wparam, 0u, 0u, LIB_TRUE, (lib_u16)lparam };
            (void)kvm_window_key(&context->logic, &record);
        }
        return 0;
    case LIB_WIN32_WM_INPUT:
        if (context->mouse.captured)
            win32_window_mouse(window, context, lparam);
        /* Foreground raw input requires default processing for OS cleanup. */
        break;
    case LIB_WIN32_WM_MOUSEMOVE:
        /* Legacy positions are not a second captured-motion stream. */
        return 0;
    case LIB_WIN32_WM_SETCURSOR:
        if (lib_win32_loword(lparam) == LIB_WIN32_HTCLIENT) {
            win32_window_set_client_cursor(context,
                context->mouse.captured);
            return LIB_WIN32_TRUE;
        }
        break;
    default:
        return win32_window_management(window, context, message, wparam, lparam);
    }
    return lib_win32_def_window_proc_w(window, message, wparam, lparam);
}

static lib_status win32_window_destroy(kvm_win32_window_context *context, lib_win32_hwnd window)
{
    lib_status status = LIB_STATUS_OK;
    if (window != LIB_NULL && lib_win32_is_window(window) && !lib_win32_destroy_window(window))
        status = LIB_STATUS_IO_ERROR;
    if (win32_window_destroy_surface(&context->masks) != LIB_STATUS_OK) status = LIB_STATUS_IO_ERROR;
    if (win32_window_destroy_surface(&context->surface) != LIB_STATUS_OK) status = LIB_STATUS_IO_ERROR;
    if (context->transparent_cursor != LIB_NULL) {
        if (lib_win32_destroy_cursor(context->transparent_cursor)) context->transparent_cursor = LIB_NULL;
        else status = LIB_STATUS_IO_ERROR;
    }
    return status;
}

typedef struct kvm_window_win32_state {
    kvm_win32_window_context context; /* Window logic is the leading subobject. */
    lib_win32_handle worker;
    lib_win32_handle ready;
    lib_win32_handle stop;
    lib_status startup_status;
} kvm_window_win32_state;

static lib_win32_dword LIB_WIN32_WINAPI kvm_window_worker(void *opaque)
{
    kvm_window *component = (kvm_window *)opaque;
    kvm_window_win32_state *state = component->worker_state;
    kvm_win32_window_context *context = &state->context;
    lib_win32_wndclassw klass;
    lib_win32_msg message;
    lib_win32_hwnd window;
    lib_i32 initial_left;
    lib_i32 initial_top;
    lib_i32 initial_width;
    lib_i32 initial_height;

    lib_win32_zero_memory(&klass, sizeof(klass));
    klass.style = LIB_WIN32_CS_DBLCLKS;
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
    {
        union {
            lib_win32_farproc address;
            lib_win32_get_dpi_for_window_proc call;
        } dpi;
        dpi.address = lib_win32_get_proc_address(
            lib_win32_get_module_handle_a("user32.dll"), "GetDpiForWindow");
        context->get_dpi = dpi.call;
    }
    win32_window_initial_bounds(&initial_left, &initial_top, &initial_width,
        &initial_height);
    window = lib_win32_create_window_ex_w(0, klass.lpszClassName, L"",
        LIB_WIN32_WS_OVERLAPPEDWINDOW, initial_left, initial_top,
        initial_width, initial_height,
        LIB_NULL, LIB_NULL, klass.hInstance, context);
    if (window == LIB_NULL) {
        state->startup_status = LIB_STATUS_INVALID_STATE;
        (void)lib_win32_set_event(state->ready);
        return 0u; /* Creator also observes worker exit. */
    }
    state->startup_status = LIB_STATUS_IO_ERROR;
    if (!kvm_window_platform_title(&context->logic, component->initial_title)) goto startup_failed;
    context->transparent_cursor = win32_window_create_transparent_cursor();
    if (context->transparent_cursor == LIB_NULL) goto startup_failed;
    if (!kvm_window_start_cursor(&context->logic)) goto startup_failed;
    state->startup_status = kvm_component_mailboxes_select_notify(&component->base.mailboxes,
        win32_window_notify, context);
    if (state->startup_status != LIB_STATUS_OK) goto startup_failed;
    lib_win32_send_message_a(window, WIN32_WINDOW_MAILBOX_READY, 0, 0);
    lib_win32_show_window(window, LIB_WIN32_SW_SHOW);
    lib_win32_update_window(window);
    lib_win32_set_foreground_window(window);
    lib_win32_set_focus(window);
    if (!lib_win32_set_event(state->ready)) {
        state->startup_status = LIB_STATUS_IO_ERROR;
        kvm_component_fail(&component->base, LIB_STATUS_IO_ERROR);
    }
    while (lib_win32_is_window(window) && kvm_window_running(&context->logic)) {
        lib_win32_dword wait = lib_win32_msg_wait_for_multiple_objects(
            1u, &state->stop, LIB_WIN32_FALSE,
            LIB_WIN32_INFINITE, LIB_WIN32_QS_ALLINPUT);
        if (wait == LIB_WIN32_WAIT_OBJECT_0) {
            win32_window_drain_mailboxes(window, context);
            break;
        }
        if (wait == LIB_WIN32_WAIT_FAILED) {
            kvm_component_fail(&component->base, LIB_STATUS_IO_ERROR);
        }
        while (kvm_window_running(&context->logic) &&
            lib_win32_peek_message_w(&message, LIB_NULL, 0, 0, LIB_WIN32_PM_REMOVE)) {
            if (message.message == LIB_WIN32_WM_QUIT) {
                kvm_component_fail(&component->base, LIB_STATUS_IO_ERROR);
                break;
            }
            lib_win32_dispatch_message_w(&message);
        }
    }
    if (!lib_win32_is_window(window)) kvm_component_fail(&component->base, LIB_STATUS_IO_ERROR);
    kvm_window_drop_capture(&context->logic);
    lib_status cleanup = win32_window_destroy(context, window);
    kvm_component_retire(&component->base, cleanup);
    return (lib_win32_dword)cleanup;

startup_failed:
    (void)win32_window_destroy(context, window);
    (void)lib_win32_set_event(state->ready);
    return 0u; /* Creator observes worker exit and the original startup status. */
}

lib_status kvm_window_platform_start(kvm_window *component)
{
    kvm_window_win32_state *state;
    lib_status startup_status;
    lib_win32_handle completion[2];
    lib_win32_dword wait;

    state = lib_allocate_zero(1u, sizeof(*state));
    if (state == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    kvm_window_initialize(&state->context.logic, component);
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
        (void)kvm_window_platform_join(component);
        return startup_status;
    }
    return LIB_STATUS_OK;
}

lib_status kvm_window_platform_join(kvm_window *component)
{
    kvm_window_win32_state *state = component->worker_state;
    lib_win32_dword result = LIB_STATUS_OK;
    /* Destruction closes admission. This terminal wake exits the native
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
