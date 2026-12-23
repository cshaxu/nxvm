#include "kvm/session/session_interface.h"
#include "kvm/base/publisher_interface.h"
#include "kvm/console/console_interface.h"
#include "kvm/window/window_interface.h"
#include "lib/types/test_interface.h"

/* Record leaf calls without opening a desktop or starting either worker. */
static kvm_publisher publisher;
static lib_u64 identity;
static lib_bool fullscreen, retired;
static lib_u32 destroyed;
static lib_u32 window_calls, console_calls;

lib_status kvm_window_create(const kvm_window_options *options,
    const char *initial_title, lib_bool initial_frozen, kvm_window **window)
{
    lib_test_assert(initial_title && !initial_frozen);
    lib_test_assert(options->content_policy == KVM_WINDOW_CONTENT_ADAPTIVE);
    *window = (kvm_window *)&identity;
    ++identity;
    fullscreen = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_u64 kvm_window_source_identity(const kvm_window *window)
{ (void)window; return identity; }

lib_status kvm_window_set_fullscreen(kvm_window *window, lib_bool enabled)
{
    (void)window;
    if (retired) return LIB_STATUS_INVALID_STATE;
    fullscreen = enabled;
    return LIB_STATUS_OK;
}

lib_status kvm_window_publish_frame(kvm_window *window, kvm_frame_exchange *frames)
{
    lib_test_assert(window && frames == publisher.frames);
    return ++window_calls == 1u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

lib_status kvm_console_create(const kvm_console_options *options, kvm_console **console)
{ (void)options; *console = (kvm_console *)&console_calls; return LIB_STATUS_OK; }

lib_status kvm_console_publish_frame(kvm_console *console, kvm_frame_exchange *frames)
{
    lib_test_assert(console && frames == publisher.console_frames);
    ++console_calls;
    return LIB_STATUS_OK;
}

lib_status kvm_window_destroy(kvm_window *window)
{
    lib_test_assert(window == (kvm_window *)&identity);
    ++destroyed;
    return LIB_STATUS_OK;
}
lib_status kvm_console_destroy(kvm_console *console)
{ (void)console; return LIB_STATUS_OK; }
lib_console *kvm_console_get_console(const kvm_console *console)
{ return (lib_console *)console; }
lib_status kvm_window_set_title(kvm_window *window, const char *title)
{ (void)window; (void)title; return LIB_STATUS_OK; }
lib_status kvm_window_set_frozen(kvm_window *window, lib_bool frozen)
{ (void)window; (void)frozen; return LIB_STATUS_OK; }
lib_status kvm_window_release_mouse(kvm_window *window)
{ lib_test_assert(window != LIB_NULL); return LIB_STATUS_OK; }
lib_status kvm_window_request_ack(kvm_window *window)
{ (void)window; return LIB_STATUS_OK; }
lib_status kvm_console_request_ack(kvm_console *console)
{ (void)console; return LIB_STATUS_OK; }
lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source, kvm_window_viewport *viewport)
{ (void)viewport; return window && source == identity; }

int main(void)
{
    kvm_session_options options = { .window.content_policy = KVM_WINDOW_CONTENT_ADAPTIVE };
    kvm_input_event select = { .type = KVM_EVENT_HOTKEY, .data.hotkey.identifier = KVM_TOGGLE_INTERFACE };
    kvm_input_event toggle = { .type = KVM_EVENT_HOTKEY, .data.hotkey.identifier = KVM_TOGGLE_FULLSCREEN };
    kvm_session *session;
    kvm_window_viewport viewport;
    lib_bool handled;
    lib_test_assert(kvm_session_create(&options, &session) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(session) == KVM_SESSION_CONSOLE);
    lib_test_assert(kvm_session_release_window_mouse(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, 1, 1, 1) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(session, &publisher) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(session, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, 1, 1, 1) == LIB_STATUS_IO_ERROR);
    lib_test_assert(kvm_session_publish_frame(session, 1, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, 1, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 2 && console_calls == 1);
    toggle.source_identity = identity;
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && fullscreen);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(session) == KVM_SESSION_CONSOLE);
    lib_test_assert(kvm_session_destroy_window(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK);
    /* Retirement races the initial fullscreen request. Tear down before retry. */
    retired = LIB_TRUE;
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_session_destroy_window(session) == LIB_STATUS_OK && destroyed == 2u);
    retired = LIB_FALSE;
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_OK && fullscreen);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && fullscreen);
    lib_test_assert(!kvm_session_take_viewport(session, toggle.source_identity, &viewport));
    lib_test_assert(kvm_session_take_viewport(session, identity, &viewport));
    toggle.source_identity = identity;
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && !fullscreen);
    lib_test_assert(kvm_session_publish_frame(session, 1, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 3 && console_calls == 1);
    lib_test_assert(kvm_session_destroy_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_request_ack(session, KVM_SESSION_CONSOLE) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_session_create_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_request_ack(session, KVM_SESSION_CONSOLE) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, 1, 1, 1) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 3 && console_calls == 2);
    lib_test_assert(kvm_session_destroy(session) == LIB_STATUS_OK && destroyed == 3u);
    kvm_publisher_dispose(&publisher);

    /* Console can remember fullscreen without selecting Window at startup. */
    options.full_screen = LIB_TRUE;
    lib_test_assert(kvm_session_create(&options, &session) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(session) == KVM_SESSION_CONSOLE);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_OK && fullscreen);
    lib_test_assert(kvm_session_destroy(session) == LIB_STATUS_OK && destroyed == 4u);
    return 0;
}
