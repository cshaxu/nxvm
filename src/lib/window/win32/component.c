#include "lib/types/atomic_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/process_interface.h"

#include "lib/window/win32/presentation.h"
#include "lib/window/win32/input.h"
#include "lib/window/win32/mouse.h"

#include "lib/types/os_window_interface.h"
#include "lib/types/os_text_interface.h"

lib_bool lib_window_title(lib_window *context, const char *title)
{
    lib_win32_hwnd window = context->window;
    lib_win32_wchar wide[LIB_WINDOW_TITLE_CAPACITY];
    return lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, title, -1, wide,
        LIB_WINDOW_TITLE_CAPACITY) != 0 && lib_win32_set_window_text_w(window, wide);
}

#define LIB_WINDOW_WIN32_WAKE (LIB_WIN32_WM_APP + 1u)
#define LIB_WINDOW_WIN32_MOTION (LIB_WIN32_WM_APP + 2u)

static lib_window *lib_window_win32_context(lib_win32_hwnd window)
{
    return (lib_window *)
        lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA);
}

static lib_win32_hcursor lib_window_win32_create_transparent_cursor(void)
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

static void lib_window_win32_set_client_cursor(
    const lib_window *context, lib_bool captured)
{
    if (captured && context->transparent_cursor != LIB_NULL)
        lib_win32_set_cursor(context->transparent_cursor);
    else
        lib_win32_set_cursor(lib_win32_load_cursor_a(LIB_NULL, LIB_WIN32_IDC_ARROW));
}

lib_bool lib_window_viewport(lib_window *context, lib_u32 *out_width,
    lib_u32 *out_height, lib_u32 *out_dpi)
{
    lib_win32_hwnd window = context->window;
    if (context->geometry.moving || context->geometry.client_width <= 0 ||
        context->geometry.client_height <= 0 || lib_win32_is_iconic(window)) return LIB_FALSE;
    *out_width = (lib_u32)context->geometry.client_width;
    *out_height = (lib_u32)context->geometry.client_height;
    *out_dpi = context->get_dpi ? context->get_dpi(window) : 0u;
    return LIB_TRUE;
}

static lib_base_keyboard_result lib_window_win32_transition(lib_window *context,
    lib_win32_wparam key, lib_win32_lparam lparam, lib_bool released)
{
    if (!context->callbacks->running(context->context)) return LIB_BASE_KEYBOARD_REJECTED;
    lib_base_keyboard_record record = {
        LIB_BASE_KEYBOARD_TRANSITION, (lib_u16)((lparam >> 16) & 0xffu),
        (lib_u16)key, 0u,
        lib_window_win32_keyboard_flags_from_lparam((lib_u64)lparam),
        lib_window_win32_modifiers_from_key_state(), !released, (lib_u16)lparam };
    return context->callbacks->key(context->context, &record);
}

lib_bool lib_window_post_motion(lib_window *context)
{
    return lib_win32_post_message_a(context->window, LIB_WINDOW_WIN32_MOTION, 0u, 0);
}

lib_status lib_window_release(lib_window *context)
{
    return lib_window_win32_mouse_release(&context->mouse);
}

lib_status lib_window_capture(lib_window *context)
{
    lib_status status = lib_window_win32_mouse_capture(&context->mouse, context->window);
    if (status == LIB_STATUS_OK) lib_window_win32_set_client_cursor(context, 1);
    return status;
}

lib_u32 lib_window_ticks(void)
{
    return lib_win32_get_tick_count();
}

lib_bool lib_window_focus(lib_window *context)
{
    lib_win32_hwnd window = context->window;
    (void)lib_win32_set_foreground_window(window);
    if (!context->callbacks->running(context->context)) return LIB_FALSE;
    (void)lib_win32_set_focus(window);
    return context->callbacks->running(context->context);
}

lib_bool lib_window_timer(lib_window *context, lib_u32 interval)
{
    lib_win32_hwnd window = context->window;
    return interval ? lib_win32_set_timer(window, LIB_WINDOW_WIN32_CURSOR_TIMER, interval, LIB_NULL) != 0 :
        lib_win32_kill_timer(window, LIB_WINDOW_WIN32_CURSOR_TIMER) != 0;
}

lib_status lib_window_notify(void *opaque)
{
    lib_window *context = opaque;
    if (lib_win32_interlocked_exchange(&context->notification_pending, 1))
        return LIB_STATUS_OK;
    /* Cross-thread sends are asynchronous, including in modal loops.
     * The owner cannot retire during its own synchronous, reentrant send. */
    lib_bool remote = lib_win32_get_current_thread_id() != context->owner_thread;
    if (remote) lib_win32_acquire_srwlock_exclusive(&context->notification_lock);
    lib_bool sent = !context->window || lib_win32_send_notify_message_w(
        context->window, LIB_WINDOW_WIN32_WAKE, 0, 0);
    if (remote) lib_win32_release_srwlock_exclusive(&context->notification_lock);
    if (sent) return LIB_STATUS_OK;
    lib_win32_interlocked_exchange(&context->notification_pending, 0);
    return LIB_STATUS_IO_ERROR;
}

static void lib_window_win32_update_clip(lib_window *context)
{
    context->callbacks->signal(context->context, LIB_WINDOW_ORIGIN_CHANGED);
    if (!lib_window_win32_mouse_refresh_bounds(&context->mouse))
        context->callbacks->signal(context->context, LIB_WINDOW_CAPTURE_LOST);
}

static void lib_window_win32_dispatch_wake(lib_win32_hwnd window, lib_window *context)
{
    context->notified = LIB_TRUE;
    if (context->consuming) return;
    context->consuming = LIB_TRUE;
    do {
        context->notified = LIB_FALSE;
        lib_win32_interlocked_exchange(&context->notification_pending, 0);
        context->callbacks->signal(context->context, LIB_WINDOW_WAKE);
    } while (context->notified && context->callbacks->running(context->context));
    /* Unwind native move/size/menu loops before the worker's cleanup. */
    if (!context->callbacks->running(context->context))
        lib_win32_send_message_a(window, LIB_WIN32_WM_CANCELMODE, 0, 0);
    context->consuming = LIB_FALSE;
}

static lib_win32_lresult lib_window_win32_management(lib_win32_hwnd window,
    lib_window *context, lib_win32_uint message,
    lib_win32_wparam wparam, lib_win32_lparam lparam)
{
    switch (message) {
    case LIB_WIN32_WM_GETMINMAXINFO:
        /* Manual sizing is not limited by the virtual desktop. */
        ((lib_win32_minmaxinfo *)lparam)->ptMaxTrackSize.x = LIB_INT32_MAX;
        ((lib_win32_minmaxinfo *)lparam)->ptMaxTrackSize.y = LIB_INT32_MAX;
        return 0;
    case LIB_WIN32_WM_DPICHANGED:
        context->callbacks->signal(context->context, LIB_WINDOW_DPI_CHANGED);
        break;
    case LIB_WIN32_WM_SIZE:
        lib_window_measure(context);
        context->callbacks->signal(context->context, LIB_WINDOW_RESIZE);
        lib_window_win32_update_clip(context);
        (void)lib_window_damage(context, LIB_NULL);
        return 0;
    case LIB_WIN32_WM_ENTERSIZEMOVE:
        context->geometry.moving = LIB_TRUE;
        context->geometry.sizing = LIB_FALSE;
        return 0;
    case LIB_WIN32_WM_EXITSIZEMOVE:
        context->geometry.moving = LIB_FALSE;
        context->callbacks->end_move(context->context, context->geometry.sizing);
        context->geometry.sizing = LIB_FALSE;
        return 0;
    case LIB_WIN32_WM_MOVE:
        lib_window_win32_update_clip(context);
        return 0;
    case LIB_WIN32_WM_NCLBUTTONDBLCLK:
        if (wparam == LIB_WIN32_HTCAPTION && context->callbacks->zoom(context->context, LIB_TRUE)) return 0;
        break;
    case LIB_WIN32_WM_SYSCOMMAND:
        if ((wparam & 0xfff0u) == LIB_WIN32_SC_MAXIMIZE &&
            context->callbacks->zoom(context->context, LIB_FALSE)) return 0;
        break;
    case LIB_WIN32_WM_SIZING:
        if (!lib_window_win32_constrain_sizing(context, wparam, (lib_win32_rect *)lparam)) break;
        return LIB_WIN32_TRUE;
    case LIB_WIN32_WM_KILLFOCUS:
        context->callbacks->signal(context->context, LIB_WINDOW_FOCUS_LOST);
        return 0;
    case LIB_WIN32_WM_ACTIVATEAPP:
        if (!wparam) context->callbacks->signal(context->context, LIB_WINDOW_FOCUS_LOST);
        break;
    case LIB_WIN32_WM_CLOSE: {
        context->callbacks->signal(context->context, LIB_WINDOW_CLOSE);
        return 0;
    }
    case LIB_WIN32_WM_DESTROY:
        context->callbacks->signal(context->context, LIB_WINDOW_CAPTURE_LOST);
        lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA, 0);
        return 0;
    }
    return lib_win32_def_window_proc_w(window, message, wparam, lparam);
}

static lib_win32_lresult lib_window_win32_pointer(lib_win32_hwnd window,
    lib_window *context, lib_win32_uint message,
    lib_win32_wparam wparam, lib_win32_lparam lparam)
{
    lib_bool captured = context->mouse.captured;
    switch (message) {
    case LIB_WIN32_WM_LBUTTONDOWN:
    case LIB_WIN32_WM_LBUTTONDBLCLK:
    case LIB_WIN32_WM_LBUTTONUP:
        context->callbacks->button(context->context, captured,
            LIB_MOUSE_BUTTON_LEFT, message != LIB_WIN32_WM_LBUTTONUP,
            message == LIB_WIN32_WM_LBUTTONDBLCLK);
        return 0;
    case LIB_WIN32_WM_RBUTTONDOWN:
    case LIB_WIN32_WM_RBUTTONDBLCLK:
    case LIB_WIN32_WM_RBUTTONUP:
        context->callbacks->button(context->context, captured,
            LIB_MOUSE_BUTTON_RIGHT, message != LIB_WIN32_WM_RBUTTONUP,
            message == LIB_WIN32_WM_RBUTTONDBLCLK);
        return 0;
    case LIB_WIN32_WM_MBUTTONDOWN:
    case LIB_WIN32_WM_MBUTTONDBLCLK:
    case LIB_WIN32_WM_MBUTTONUP:
        context->callbacks->button(context->context, captured,
            LIB_MOUSE_BUTTON_MIDDLE, message != LIB_WIN32_WM_MBUTTONUP,
            message == LIB_WIN32_WM_MBUTTONDBLCLK);
        return 0;
    case LIB_WIN32_WM_XBUTTONDOWN:
    case LIB_WIN32_WM_XBUTTONDBLCLK:
    case LIB_WIN32_WM_XBUTTONUP:
        context->callbacks->button(context->context, captured,
            (wparam >> 16) == LIB_WIN32_XBUTTON1 ? LIB_MOUSE_BUTTON_X1 : LIB_MOUSE_BUTTON_X2,
            message != LIB_WIN32_WM_XBUTTONUP,
            message == LIB_WIN32_WM_XBUTTONDBLCLK);
        return LIB_WIN32_TRUE;
    case LIB_WIN32_WM_MOUSEWHEEL:
        context->callbacks->wheel(context->context, captured, 0, (lib_i16)(wparam >> 16));
        return 0;
    case LIB_WIN32_WM_MOUSEHWHEEL:
        context->callbacks->wheel(context->context, captured, (lib_i16)(wparam >> 16), 0);
        return 0;
    default:
        return lib_win32_def_window_proc_w(window, message, wparam, lparam);
    }
}

static lib_win32_lresult LIB_WIN32_CALLBACK lib_window_win32_proc(lib_win32_hwnd window, lib_win32_uint message,
    lib_win32_wparam wparam, lib_win32_lparam lparam)
{
    lib_window *context;

    if (message == LIB_WIN32_WM_NCCREATE) {
        lib_win32_createstructw *create = (lib_win32_createstructw *)lparam;
        lib_win32_set_window_long_ptr_a(window, LIB_WIN32_GWLP_USERDATA, (lib_win32_long_ptr)create->lpCreateParams);
        context = create->lpCreateParams;
        if (lib_window_win32_context(window) != context) return LIB_WIN32_FALSE;
        context->owner_thread = lib_win32_get_current_thread_id();
        context->window = window;
    } else {
        context = lib_window_win32_context(window);
    }
    if (context == LIB_NULL) return lib_win32_def_window_proc_w(window, message, wparam, lparam);
    if (message >= LIB_WIN32_WM_LBUTTONDOWN && message <= LIB_WIN32_WM_MOUSEHWHEEL)
        return lib_window_win32_pointer(window, context, message, wparam, lparam);
    switch (message) {
    case LIB_WIN32_WM_TIMER:
        if (wparam == LIB_WINDOW_WIN32_CURSOR_TIMER) {
            context->callbacks->signal(context->context, LIB_WINDOW_TIMER);
            return 0;
        }
        break;
    case LIB_WINDOW_WIN32_WAKE:
        lib_window_win32_dispatch_wake(window, context);
        return 0;
    case LIB_WINDOW_WIN32_MOTION:
        context->callbacks->signal(context->context, LIB_WINDOW_FLUSH_MOTION);
        return 0;
    case LIB_WIN32_WM_PAINT:
        lib_window_win32_present(window, context);
        return 0;
    case LIB_WIN32_WM_CAPTURECHANGED:
        context->callbacks->signal(context->context, LIB_WINDOW_CAPTURE_LOST);
        return 0;
    case LIB_WIN32_WM_ERASEBKGND:
        return 1;
    case LIB_WIN32_WM_KEYDOWN:
    case LIB_WIN32_WM_SYSKEYDOWN:
        if (lib_window_win32_transition(context, wparam, lparam, LIB_FALSE) == LIB_BASE_KEYBOARD_UNMAPPED) {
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
        (void)lib_window_win32_transition(context, wparam, lparam, LIB_TRUE);
        return 0;
    case LIB_WIN32_WM_CHAR:
    case LIB_WIN32_WM_SYSCHAR:
        if (context->callbacks->running(context->context)) {
            lib_base_keyboard_record record = {
                LIB_BASE_KEYBOARD_CHARACTER, (lib_u16)((lparam >> 16) & 0xffu),
                0u, (lib_u16)wparam, 0u, 0u, LIB_TRUE, (lib_u16)lparam };
            (void)context->callbacks->key(context->context, &record);
        }
        return 0;
    case LIB_WIN32_WM_INPUT:
        if (context->mouse.captured && !lib_window_win32_mouse_move(&context->mouse, context, lparam))
            context->callbacks->signal(context->context, LIB_WINDOW_CAPTURE_LOST);
        /* Foreground raw input requires default processing for OS cleanup. */
        break;
    case LIB_WIN32_WM_MOUSEMOVE:
        /* Legacy positions are not a second captured-motion stream. */
        return 0;
    case LIB_WIN32_WM_SETCURSOR:
        if (lib_win32_loword(lparam) == LIB_WIN32_HTCLIENT) {
            lib_window_win32_set_client_cursor(context,
                context->mouse.captured);
            return LIB_WIN32_TRUE;
        }
        break;
    default:
        return lib_window_win32_management(window, context, message, wparam, lparam);
    }
    return lib_win32_def_window_proc_w(window, message, wparam, lparam);
}

static lib_status lib_window_win32_destroy(lib_window *context)
{
    /* A previous wake can drain the mailbox before the final sender runs. */
    lib_win32_acquire_srwlock_exclusive(&context->notification_lock);
    lib_win32_hwnd window = context->window;
    context->window = LIB_NULL;
    lib_win32_release_srwlock_exclusive(&context->notification_lock);
    lib_status status = LIB_STATUS_OK;
    if (window != LIB_NULL && lib_win32_is_window(window) && !lib_win32_destroy_window(window))
        status = LIB_STATUS_IO_ERROR;
    if (lib_window_win32_destroy_surface(&context->masks) != LIB_STATUS_OK) status = LIB_STATUS_IO_ERROR;
    if (lib_window_win32_destroy_surface(&context->surface) != LIB_STATUS_OK) status = LIB_STATUS_IO_ERROR;
    if (context->transparent_cursor != LIB_NULL) {
        if (lib_win32_destroy_cursor(context->transparent_cursor)) context->transparent_cursor = LIB_NULL;
        else status = LIB_STATUS_IO_ERROR;
    }
    return status;
}

typedef struct lib_window_win32_state {
    lib_window context;
    lib_win32_handle worker;
    lib_win32_handle ready;
    lib_win32_handle stop;
    lib_status startup_status;
} lib_window_win32_state;

static lib_win32_dword LIB_WIN32_WINAPI lib_window_win32_worker(void *opaque)
{
    lib_window_win32_state *state = opaque;
    lib_window *context = &state->context;
    lib_win32_wndclassw klass;
    lib_win32_msg message;
    lib_win32_hwnd window;
    lib_bool activate;
    lib_i32 initial_left;
    lib_i32 initial_top;
    lib_i32 initial_width;
    lib_i32 initial_height;

    /* Guest keys are physical. Avoid attaching a text service to this
       transient worker and waiting for its broker during DestroyWindow. */
    (void)lib_win32_imm_disable_ime(0);
    lib_win32_zero_memory(&klass, sizeof(klass));
    klass.style = LIB_WIN32_CS_DBLCLKS;
    klass.lpfnWndProc = lib_window_win32_proc;
    klass.hInstance = lib_win32_get_module_handle_a(LIB_NULL);
    /* Client cursor selection is explicit in WM_SETCURSOR.  A class arrow
       would be restored by Windows (and, in practice, an RDP client) as the
       pointer moves, defeating content capture. */
    klass.hCursor = LIB_NULL;
    klass.hbrBackground = (lib_win32_hbrush)lib_win32_get_stock_object(LIB_WIN32_BLACK_BRUSH);
    /* Existing desktop automation locates this native class by name. */
    klass.lpszClassName = L"LibKvmWindow";
    state->startup_status = LIB_STATUS_INVALID_STATE;
    if (lib_win32_register_class_w(&klass) == 0 && lib_win32_get_last_error() != LIB_WIN32_ERROR_CLASS_ALREADY_EXISTS)
        goto startup_failed;
    {
        union {
            lib_win32_farproc address;
            lib_win32_get_dpi_for_window_proc call;
        } dpi;
        dpi.address = lib_win32_get_proc_address(
            lib_win32_get_module_handle_a("user32.dll"), "GetDpiForWindow");
        context->get_dpi = dpi.call;
    }
    lib_window_win32_initial_bounds(context->callbacks, &initial_left, &initial_top, &initial_width,
        &initial_height);
    /* Creation and prepare can both deliver synchronous size messages. */
    context->geometry.moving = LIB_TRUE;
    window = lib_win32_create_window_ex_w(0, klass.lpszClassName, L"",
        LIB_WIN32_WS_OVERLAPPEDWINDOW, initial_left, initial_top,
        initial_width, initial_height,
        LIB_NULL, LIB_NULL, klass.hInstance, context);
    if (window == LIB_NULL) goto startup_failed;
    context->transparent_cursor = lib_window_win32_create_transparent_cursor();
    state->startup_status = context->transparent_cursor ?
        context->callbacks->prepare(context->context, &activate) : LIB_STATUS_IO_ERROR;
    if (state->startup_status != LIB_STATUS_OK) {
        (void)lib_window_win32_destroy(context);
        goto startup_failed;
    }
    lib_win32_send_message_a(window, LIB_WINDOW_WIN32_WAKE, 0, 0);
    lib_win32_show_window(window, LIB_WIN32_SW_SHOWNA);
    lib_win32_update_window(window);
    if (activate) (void)lib_window_focus(context);
    context->geometry.moving = LIB_FALSE;
    context->callbacks->signal(context->context, LIB_WINDOW_SHOWN);
    if (!lib_win32_set_event(state->ready)) {
        state->startup_status = LIB_STATUS_IO_ERROR;
        context->callbacks->failure(context->context, LIB_STATUS_IO_ERROR);
    }
    while (lib_win32_is_window(window) && context->callbacks->running(context->context)) {
        lib_win32_dword wait = lib_win32_msg_wait_for_multiple_objects(
            1u, &state->stop, LIB_WIN32_FALSE,
            LIB_WIN32_INFINITE, LIB_WIN32_QS_ALLINPUT);
        if (wait == LIB_WIN32_WAIT_OBJECT_0) {
            lib_window_win32_dispatch_wake(window, context);
            break;
        }
        if (wait == LIB_WIN32_WAIT_FAILED) {
            context->callbacks->failure(context->context, LIB_STATUS_IO_ERROR);
        }
        while (context->callbacks->running(context->context) &&
            lib_win32_peek_message_w(&message, LIB_NULL, 0, 0, LIB_WIN32_PM_REMOVE)) {
            if (message.message == LIB_WIN32_WM_QUIT) {
                context->callbacks->failure(context->context, LIB_STATUS_IO_ERROR);
                break;
            }
            lib_win32_dispatch_message_w(&message);
        }
    }
    if (!lib_win32_is_window(window)) context->callbacks->failure(context->context, LIB_STATUS_IO_ERROR);
    context->callbacks->signal(context->context, LIB_WINDOW_CAPTURE_LOST);
    lib_status cleanup = lib_window_win32_destroy(context);
    context->callbacks->retire(context->context, cleanup);
    return (lib_win32_dword)cleanup;

startup_failed:
    (void)lib_win32_set_event(state->ready);
    return 0u; /* Creator observes worker exit and the original startup status. */
}

lib_status lib_window_start(const lib_window_callbacks *callbacks, void *context,
    lib_window **out_window)
{
    lib_window_win32_state *state;
    lib_status startup_status;
    lib_win32_handle completion[2];
    lib_win32_dword wait;

    *out_window = LIB_NULL;
    state = lib_allocate_zero(1u, sizeof(*state));
    if (state == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    state->context.notification_lock = (lib_win32_srwlock)LIB_WIN32_SRWLOCK_INIT;
    state->context.callbacks = callbacks;
    state->context.context = context;
    state->ready = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    if (state->ready == LIB_NULL) {
        lib_release(state); return LIB_STATUS_IO_ERROR;
    }
    state->stop = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    if (state->stop == LIB_NULL) {
        lib_win32_close_handle(state->ready);
        lib_release(state); return LIB_STATUS_IO_ERROR;
    }
    *out_window = &state->context;
    state->worker = lib_win32_create_thread(LIB_NULL, 0u, lib_window_win32_worker, state, 0u, LIB_NULL);
    if (state->worker == LIB_NULL) {
        *out_window = LIB_NULL;
        lib_win32_close_handle(state->ready);
        lib_win32_close_handle(state->stop);
        lib_release(state); return LIB_STATUS_IO_ERROR;
    }
    completion[0] = state->ready;
    completion[1] = state->worker;
    wait = lib_win32_wait_for_multiple_objects(2u, completion, LIB_WIN32_FALSE, LIB_WIN32_INFINITE);
    startup_status = (wait == LIB_WIN32_WAIT_OBJECT_0 || wait == LIB_WIN32_WAIT_OBJECT_0 + 1u) ?
        state->startup_status : LIB_STATUS_IO_ERROR;
    if (wait == LIB_WIN32_WAIT_OBJECT_0 && startup_status == LIB_STATUS_OK)
        return LIB_STATUS_OK;
    /* An unsuccessful wait is not permission to free a live worker. */
    (void)lib_window_join(*out_window);
    *out_window = LIB_NULL;
    return startup_status == LIB_STATUS_OK ? LIB_STATUS_IO_ERROR : startup_status;
}

lib_status lib_window_join(lib_window *window)
{
    lib_window_win32_state *state = (lib_window_win32_state *)window;
    lib_win32_dword result = LIB_STATUS_OK;
    /* Destruction closes admission. This terminal wake exits the native
     * message wait even if the ordinary notification failed. */
    lib_win32_dword timeout = lib_win32_set_event(state->stop) ? LIB_WIN32_INFINITE : 0u;
    if (lib_win32_wait_for_single_object(state->worker, timeout) != LIB_WIN32_WAIT_OBJECT_0)
        lib_process_exit_immediate(LIB_STATUS_INTERNAL_ERROR);
    if (!lib_win32_get_exit_code_thread(state->worker, &result) || timeout == 0u) result = LIB_STATUS_IO_ERROR;
    if (!lib_win32_close_handle(state->worker)) result = LIB_STATUS_IO_ERROR;
    if (!lib_win32_close_handle(state->ready)) result = LIB_STATUS_IO_ERROR;
    if (!lib_win32_close_handle(state->stop)) result = LIB_STATUS_IO_ERROR;
    lib_release(state);
    return (lib_status)result;
}
