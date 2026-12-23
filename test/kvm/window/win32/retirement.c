#include "retirement_interface.h"
static kvm_frame_exchange *frames;
#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "kvm/window/window.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/os_sync_interface.h"

static lib_win32_handle waiting, proceed;
static lib_win32_hwnd created;
static lib_i32 scenario, retired, failures, ordinary, closes;
static lib_u32 input_resets, foreground_requests, focus_requests;
static void input_scenario(void);
static void paint_scenario(void);
static lib_u32 paint_ends;
static lib_i32 inject_output_failure;
static lib_u32 notification_attempts;
static lib_win32_bool LIB_WIN32_WINAPI startup_signal(lib_win32_handle h)
{ return scenario==19 ? LIB_WIN32_FALSE : lib_win32_set_event(h); }
static lib_win32_bool LIB_WIN32_WINAPI set_title(lib_win32_hwnd w, lib_win32_lpcwstr title)
{ return scenario==22 ? LIB_WIN32_FALSE : lib_win32_set_window_text_w(w,title); }
static lib_status select_notify(kvm_component_mailboxes *mailboxes,
    kvm_mailbox_notify_fn notify_fn, void *context)
{
    return scenario==23 ? LIB_STATUS_INVALID_STATE :
        kvm_component_mailboxes_select_notify(mailboxes,notify_fn,context);
}
static lib_win32_uint_ptr LIB_WIN32_WINAPI start_timer(lib_win32_hwnd w,lib_win32_uint_ptr id,lib_win32_uint ms,lib_win32_timer_proc fn)
{ return scenario==15 || scenario==16 ? 0 : lib_win32_set_timer(w,id,ms,fn); }
static lib_win32_bool LIB_WIN32_WINAPI stop_timer(lib_win32_hwnd w,lib_win32_uint_ptr id)
{ return scenario==17 ? LIB_WIN32_FALSE : lib_win32_kill_timer(w,id); }
static lib_win32_bool LIB_WIN32_WINAPI notify(lib_win32_hwnd w, lib_win32_uint m, lib_win32_wparam a, lib_win32_lparam b)
{
    if(scenario==18) { ++notification_attempts; return LIB_WIN32_FALSE; }
    if (scenario == 14 && notification_attempts++ == 0) return LIB_WIN32_FALSE;
    return lib_win32_send_notify_message_w(w,m,a,b);
}
static lib_win32_bool LIB_WIN32_WINAPI invalidate(lib_win32_hwnd w,const lib_win32_rect *r,lib_win32_bool erase)
{ return inject_output_failure && scenario==9 ? LIB_WIN32_FALSE : lib_win32_invalidate_rect(w,r,erase); }
static lib_win32_bool LIB_WIN32_WINAPI blit(lib_win32_hdc d,lib_i32 x,lib_i32 y,lib_i32 w,lib_i32 h,lib_win32_hdc s,lib_i32 sx,lib_i32 sy,lib_i32 sw,lib_i32 sh,lib_win32_dword op)
{ return scenario==10 ? LIB_WIN32_FALSE : lib_win32_stretch_blt(d,x,y,w,h,s,sx,sy,sw,sh,op); }
static lib_win32_bool LIB_WIN32_WINAPI invert(lib_win32_hdc d,const lib_win32_rect *r)
{ return scenario==11 ? LIB_WIN32_FALSE : lib_win32_invert_rect(d,r); }
static lib_win32_hdc LIB_WIN32_WINAPI begin(lib_win32_hwnd w,lib_win32_paintstruct *p)
{ return inject_output_failure && scenario==12 ? LIB_NULL : lib_win32_begin_paint(w,p); }
static lib_win32_bool LIB_WIN32_WINAPI end(lib_win32_hwnd w,const lib_win32_paintstruct *p)
{ ++paint_ends; lib_win32_bool result=lib_win32_end_paint(w,p); return scenario==20 && inject_output_failure ? LIB_WIN32_FALSE : result; }
static lib_win32_bool LIB_WIN32_WINAPI dispose_cursor(lib_win32_hcursor cursor)
{ lib_win32_bool result=lib_win32_destroy_cursor(cursor); return scenario==21 ? LIB_WIN32_FALSE : result; }
static lib_win32_hcursor LIB_WIN32_WINAPI make_cursor(lib_win32_hinstance i,lib_i32 x,lib_i32 y,lib_i32 w,lib_i32 h,const void *a,const void *b)
{ return scenario==13 ? LIB_NULL : lib_win32_create_cursor(i,x,y,w,h,a,b); }
static lib_win32_hwnd LIB_WIN32_WINAPI create_window(lib_win32_dword ex, lib_win32_lpcwstr klass, lib_win32_lpcwstr title,
    lib_win32_dword style, lib_i32 x, lib_i32 y, lib_i32 width, lib_i32 height, lib_win32_hwnd parent, lib_win32_hmenu menu,
    lib_win32_hinstance instance, lib_win32_lpvoid param)
{
    created = lib_win32_create_window_ex_w(ex, klass, title, style, x, y, width, height,
        parent, menu, instance, param);
    lib_test_assert(created == LIB_NULL || lib_win32_is_window_unicode(created));
    return created;
}
static lib_win32_bool LIB_WIN32_WINAPI hide_window(lib_win32_hwnd window, lib_i32 command)
{ (void)command; return lib_win32_show_window(window, LIB_WIN32_SW_HIDE); }
static lib_win32_bool LIB_WIN32_WINAPI no_foreground(lib_win32_hwnd window)
{ lib_test_assert(window == created); ++foreground_requests; return LIB_WIN32_TRUE; }
static lib_win32_hwnd LIB_WIN32_WINAPI no_focus(lib_win32_hwnd window)
{ lib_test_assert(window == created); ++focus_requests; return window; }
static lib_win32_hdc LIB_WIN32_WINAPI create_dc(lib_win32_hdc dc)
{ return scenario == 2 ? LIB_NULL : lib_win32_create_compatible_dc(dc); }
static lib_win32_dword LIB_WIN32_WINAPI controlled_wait(lib_win32_dword count, const lib_win32_handle *handles,
    lib_win32_bool all, lib_win32_dword timeout, lib_win32_dword mask)
{
    (void)count; (void)handles; (void)all; (void)mask; (void)timeout;
    lib_win32_set_event(waiting);
    lib_test_assert(lib_win32_wait_for_single_object(proceed, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0);
    inject_output_failure=1;
    if (scenario == 1 || scenario == 6) return LIB_WIN32_WAIT_FAILED;
    if (scenario == 3) lib_win32_post_quit_message(0);
    if (scenario == 4) lib_test_assert(lib_win32_destroy_window(created));
    if (scenario == 7 || scenario == 8) input_scenario();
    if ((scenario >= 10 && scenario <= 12) || scenario==20) paint_scenario();
    lib_win32_send_message_w(created, LIB_WIN32_WM_APP + 1, 0, 0);
    /* Production waits on stop at index zero; report queued Window work. */
    return LIB_WIN32_WAIT_OBJECT_0 + 1u;
}
#undef lib_win32_create_window_ex_w
#undef lib_win32_show_window
#undef lib_win32_set_foreground_window
#undef lib_win32_set_focus
#undef lib_win32_create_compatible_dc
#define lib_win32_create_window_ex_w create_window
#define lib_win32_show_window hide_window
#define lib_win32_set_foreground_window no_foreground
#define lib_win32_set_focus no_focus
#define lib_win32_create_compatible_dc create_dc
#undef lib_win32_invalidate_rect
#undef lib_win32_stretch_blt
#undef lib_win32_invert_rect
#undef lib_win32_begin_paint
#undef lib_win32_end_paint
#undef lib_win32_create_cursor
#define lib_win32_invalidate_rect invalidate
#define lib_win32_stretch_blt blit
#define lib_win32_invert_rect invert
#define lib_win32_begin_paint begin
#define lib_win32_end_paint end
#define lib_win32_create_cursor make_cursor
#undef lib_win32_destroy_cursor
#define lib_win32_destroy_cursor dispose_cursor
#undef lib_win32_send_notify_message_w
#define lib_win32_send_notify_message_w notify
#undef lib_win32_set_timer
#undef lib_win32_kill_timer
#define lib_win32_set_timer start_timer
#define lib_win32_kill_timer stop_timer
#undef lib_win32_msg_wait_for_multiple_objects
#define lib_win32_msg_wait_for_multiple_objects controlled_wait
#undef lib_win32_set_event
#define lib_win32_set_event startup_signal
#undef lib_win32_set_window_text_w
#define lib_win32_set_window_text_w set_title
#define kvm_component_mailboxes_select_notify select_notify
static void checked_fail(kvm_component *component, lib_status status)
{
    kvm_component_fail(component, status);
    lib_test_assert(kvm_component_mailboxes_publish_frame(&component->mailboxes, frames) ==
        LIB_STATUS_INVALID_STATE);
    kvm_component_control title = { .kind = KVM_WINDOW_CONTROL_SET_TITLE };
    lib_test_assert(kvm_component_mailboxes_enqueue_control(&component->mailboxes, &title) ==
        LIB_STATUS_INVALID_STATE);
}
static lib_bool fail_raster;
static lib_win32_bool flush_masks(void)
{
    return lib_win32_gdi_flush() && !fail_raster;
}
#undef lib_win32_gdi_flush
#define lib_win32_gdi_flush flush_masks
#define kvm_component_fail checked_fail
#include "kvm/window/worker.c"
#include "kvm/window/win32/presentation.c"
#include "kvm/window/win32/component.c"
#undef kvm_component_fail

void test_window_text_raster(void)
{
    kvm_win32_window_context context = {0};
    kvm_window_frame_storage storage = {0};
    lib_bool valid = LIB_FALSE;
    kvm_window_rect damage;
    lib_u32 pixels[68u * 8u * 16u];
    lib_test_assert(kvm_window_frame_prepare_text(&storage, 68u, 1u, 68u, LIB_TRUE) == LIB_STATUS_OK);
    kvm_text_frame *text = storage.data.text;
    text->text_palette[1] = 0xff0000u;
    text->text_palette[2] = 0x0000ffu;
    text->underline_row = 14u;
    text->cells[0] = kvm_text_character('A', 1u, KVM_TEXT_NARROW);
    /* The first strip must stop before, never inside, a two-cell scalar. */
    text->cells[63] = kvm_text_character(0x4e2du, 0x121u, KVM_TEXT_WIDE);
    text->cells[64] = kvm_text_character(0u, 0u, KVM_TEXT_TAIL);
    text->cells[65] = kvm_text_character(0x1f642u, 1u, KVM_TEXT_WIDE);
    text->cells[66] = kvm_text_character(0u, 0u, KVM_TEXT_TAIL);
    text->cells[67] = kvm_text_glyph(256u, 2u);
    text->font->secondary[0] = 0x80u;
    lib_test_assert(kvm_window_frame_validate(&storage.frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_render_frame(&storage.frame, pixels, 544, 16, &valid, &damage, &context.logic));
    lib_u32 ink = 0u, paper = 0u;
    for (lib_size y = 0; y < 16; ++y) {
        lib_u32 *line = pixels + y * 544u;
        for (lib_size x = 0; x < 8; ++x) ink += line[x] == 0xff0000u;
        for (lib_size x = 8; x < 63u * 8u; ++x) lib_test_assert(!line[x]);
        for (lib_size x = 63u * 8u; x < 65u * 8u; ++x) {
            if (y == 14u) lib_test_assert(line[x] == 0xff0000u);
            paper += line[x] == 0x0000ffu;
        }
        for (lib_size x = 67u * 8u; x < 544u; ++x)
            lib_test_assert(line[x] == (!y && x == 67u * 8u ? 0x0000ffu : 0u));
    }
    lib_test_assert(ink && ink < 128u && paper);
    lib_test_assert(!kvm_window_render_frame(&storage.frame, pixels, 544, 16, &valid, &damage, &context.logic) && valid);
    fail_raster = LIB_TRUE;
    lib_test_assert(!kvm_window_render_frame(&storage.frame, pixels, 544, 16, &valid, &damage, &context.logic) && !valid);
    fail_raster = LIB_FALSE;
    lib_test_assert(kvm_window_render_frame(&storage.frame, pixels, 544, 16, &valid, &damage, &context.logic));
    lib_test_assert(damage.left == 0 && damage.right == 544 && damage.top == 0 && damage.bottom == 16);
    kvm_window_frame_release(&storage);
    lib_test_assert(win32_window_destroy_surface(&context.masks) == LIB_STATUS_OK);
}

static lib_bool input(void *context, const kvm_input_event *event)
{
    (void)context;
    if (event->type == KVM_EVENT_INPUT_RESET) {
        lib_test_assert(event->source_identity != 0u);
        ++input_resets;
        return LIB_TRUE;
    }
    if (scenario == 7 && event->type == KVM_EVENT_KEY) { ++ordinary; return LIB_FALSE; }
    if (scenario == 8 && event->type == KVM_EVENT_WINDOW_CLOSE) { ++closes; return LIB_TRUE; }
    lib_test_assert(event->type == KVM_EVENT_SOURCE_RETIRED);
    ++retired;
    return scenario < 5 || scenario >= 7;
}
static void failure(void *context, lib_u64 identity, lib_status status)
{
    (void)context;
    lib_test_assert(identity != 0u && status == LIB_STATUS_IO_ERROR);
    ++failures;
}
static void input_scenario(void)
{
    kvm_win32_window_context *ctx = win32_window_context(created);
    kvm_input_event key = { .type = KVM_EVENT_KEY };
    key.data.key.pressed = LIB_TRUE; key.data.key.scan_code = 0x1d;
    key.data.key.key = scenario == 7 ? 'A' : LIB_KEY_CONTROL;
    key.data.key.modifiers = LIB_KEY_MODIFIER_CONTROL;
    if (scenario == 7) {
        lib_test_assert(!kvm_window_emit_normalized(&ctx->logic, &key));
        lib_test_assert(!kvm_window_emit_normalized(&ctx->logic, &key));
    } else {
        lib_test_assert(kvm_window_emit_normalized(&ctx->logic, &key));
        lib_win32_send_message_a(created, LIB_WIN32_WM_CLOSE, 0, 0);
        key.data.key.pressed = LIB_FALSE;
        lib_test_assert(kvm_window_emit_normalized(&ctx->logic, &key));
        lib_test_assert(kvm_component_request_stop(&ctx->logic.component->base) == LIB_STATUS_OK);
    }
}
static void paint_scenario(void)
{
    kvm_win32_window_context *ctx=win32_window_context(created);
    if (!ctx->surface.dc) return; /* First wake consumes the copied frame. */
    lib_win32_send_message_w(created,LIB_WIN32_WM_PAINT,0,0);
}

typedef struct delayed_destroy_context {
    kvm_window *window;
    lib_win32_handle entered;
    lib_win32_handle done;
    lib_status status;
} delayed_destroy_context;

static lib_win32_dword LIB_WIN32_WINAPI delayed_destroy(void *opaque)
{
    delayed_destroy_context *context = (delayed_destroy_context *)opaque;

    lib_win32_set_event(context->entered);
    context->status = kvm_window_destroy(context->window);
    lib_win32_set_event(context->done);
    return 0u;
}

void test_delayed_destroy(void)
{
    delayed_destroy_context context = { 0 };
    kvm_window_options options = { 0 };
    lib_win32_handle thread;

    scenario = 24;
    waiting = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    proceed = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    context.entered = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    context.done = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_test_assert(waiting && proceed && context.entered && context.done);
    retired = failures = ordinary = closes = 0;
    input_resets = 0u;
    paint_ends = 0u;
    inject_output_failure = 0;
    notification_attempts = 0u;
    options.component.input_sink = input;
    options.component.failure_sink = failure;
    lib_test_assert(kvm_window_create(&options, "delayed retirement proof", LIB_FALSE, &context.window) == LIB_STATUS_OK);
    lib_test_assert(lib_win32_wait_for_single_object(waiting, LIB_WIN32_INFINITE) ==
        LIB_WIN32_WAIT_OBJECT_0);
    thread = lib_win32_create_thread(LIB_NULL, 0u, delayed_destroy, &context, 0u, LIB_NULL);
    lib_test_assert(thread != LIB_NULL);
    lib_test_assert(lib_win32_wait_for_single_object(context.entered, LIB_WIN32_INFINITE) ==
        LIB_WIN32_WAIT_OBJECT_0);
    /* The worker is known to be in an in-flight operation.  Destroy must wait
     * for real exit beyond the former five-second product deadline; this is a
     * synchronized ownership proof, not a production timeout. */
    lib_test_assert(lib_win32_wait_for_single_object(context.done, 5100u) ==
        LIB_WIN32_WAIT_TIMEOUT);
    lib_win32_set_event(proceed);
    lib_test_assert(lib_win32_wait_for_single_object(context.done, LIB_WIN32_INFINITE) ==
        LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(context.status == LIB_STATUS_OK && retired == 1 && failures == 0);
    lib_test_assert(lib_win32_wait_for_single_object(thread, LIB_WIN32_INFINITE) ==
        LIB_WIN32_WAIT_OBJECT_0);
    lib_win32_close_handle(thread);
    lib_win32_close_handle(context.entered);
    lib_win32_close_handle(context.done);
    lib_win32_close_handle(waiting);
    lib_win32_close_handle(proceed);
}

kvm_window *test_window_start(lib_i32 fault, kvm_frame_exchange *exchange)
{
    scenario = fault;
    frames = exchange;
    kvm_window_options options = { 0 };
    kvm_window *window = LIB_NULL;
    waiting = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    proceed = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
    lib_test_assert(waiting && proceed);
    retired = failures = ordinary = closes = 0;
    input_resets = foreground_requests = focus_requests = 0u;
    paint_ends=0;
    inject_output_failure=0;
    notification_attempts=0;
    options.component.input_sink = input;
    options.component.failure_sink = failure;
    const lib_bool frozen = scenario == 8 || scenario == 16;
    options.keep_mouse_capture_on_unfocus = scenario == 0;
    lib_test_assert(kvm_hotkey_registry_register(&options.component.hotkeys,
        &(kvm_hotkey_registration){ 'P',
            LIB_KEY_MODIFIER_CONTROL | LIB_KEY_MODIFIER_ALT, "toggle", LIB_FALSE }) == LIB_STATUS_OK);
    if (scenario==13 || scenario==15 || scenario==19 || scenario>=22) {
        lib_test_assert(kvm_window_create(&options, "retirement proof", frozen, &window)==
            (scenario==23 ? LIB_STATUS_INVALID_STATE : LIB_STATUS_IO_ERROR) && !window);
        lib_test_assert(!lib_win32_is_window(created) && retired==(scenario==19));
        lib_win32_close_handle(waiting); lib_win32_close_handle(proceed);
        return LIB_NULL;
    }
    lib_test_assert(kvm_window_create(&options, "retirement proof", frozen, &window) == LIB_STATUS_OK);
    lib_test_assert(lib_win32_wait_for_single_object(waiting, LIB_WIN32_INFINITE) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(foreground_requests == 1u && focus_requests == 1u);
    lib_test_assert(window->keep_mouse_capture_on_unfocus == options.keep_mouse_capture_on_unfocus);
    return window;
}

void test_window_retire(kvm_window *window)
{
    if (scenario == 0 || scenario == 5 || scenario==21)
        lib_test_assert(kvm_component_request_stop(&window->base) == LIB_STATUS_OK);
    if (scenario==16) lib_test_assert(kvm_window_set_frozen(window, LIB_FALSE)==LIB_STATUS_OK);
    if (scenario==17) lib_test_assert(kvm_window_set_frozen(window, LIB_TRUE)==LIB_STATUS_OK);
    lib_win32_set_event(proceed);
    /* Wait for the actual worker before the owner joins and disposes it. */
    kvm_window_win32_state *state = window->worker_state;
    lib_test_assert(lib_win32_wait_for_single_object(state->worker, 5000u) == LIB_WIN32_WAIT_OBJECT_0);
    lib_test_assert(retired == 1);
    lib_test_assert(failures == (scenario != 0 && scenario != 8));
    if (scenario == 17) lib_test_assert(input_resets != 0u);
    lib_test_assert(!lib_win32_is_window(created));
    if (scenario==10 || scenario==11) lib_test_assert(paint_ends>0);
    lib_test_assert(ordinary == (scenario == 7) && closes == (scenario == 8));
}

void test_window_closed(void)
{
    lib_test_assert(retired == 1);
    lib_win32_close_handle(waiting);
    lib_win32_close_handle(proceed);
}
