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
    const kvm_component_delivery *delivery, const char *initial_title, lib_bool initial_frozen, kvm_window **window)
{
    lib_test_assert(delivery->input_context == &publisher);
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

lib_status kvm_console_create(const kvm_console_options *options,
    const kvm_component_delivery *delivery, kvm_console **console)
{
    (void)options;
    lib_test_assert(delivery->input_context == &publisher);
    *console = (kvm_console *)&console_calls;
    return LIB_STATUS_OK;
}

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

static void check_routing(void)
{
    kvm_session_route route = kvm_session_route_for(KVM_SESSION_CONSOLE,
        KVM_SESSION_ACTIVE, LIB_FALSE, LIB_FALSE);
    lib_test_assert(!route.window_enabled && route.console == KVM_CONSOLE_UNUSED);
    route = kvm_session_route_for(KVM_SESSION_CONSOLE, KVM_SESSION_ACTIVE, LIB_TRUE, LIB_FALSE);
    lib_test_assert(!route.window_enabled && route.console == KVM_CONSOLE_TEXT);
    route = kvm_session_route_for(KVM_SESSION_CONSOLE, KVM_SESSION_ACTIVE, LIB_TRUE, LIB_TRUE);
    lib_test_assert(route.window_enabled && route.console == KVM_CONSOLE_STATUS);
    lib_test_assert(kvm_session_next_action(route, 1, 0, 0, 0) == KVM_SURFACE_CREATE_CONSOLE);
    lib_test_assert(kvm_session_next_action(route, 1, 0, 1, 0) == KVM_SURFACE_ATTACH_CONSOLE);
    lib_test_assert(kvm_session_next_action(route, 1, 0, 1, 1) == KVM_SURFACE_CREATE_WINDOW);
    route = kvm_session_route_for(KVM_SESSION_WINDOW, KVM_SESSION_FROZEN, LIB_TRUE, LIB_FALSE);
    lib_test_assert(route.window_enabled && route.console == KVM_CONSOLE_UNUSED);
    lib_test_assert(kvm_session_next_action(route, 0, 1, 1, 1) == KVM_SURFACE_DETACH_CONSOLE);
    lib_test_assert(kvm_session_next_action(route, 0, 1, 1, 0) == KVM_SURFACE_DESTROY_CONSOLE);
    lib_test_assert(kvm_session_next_action(route, 0, 0, 0, 0) == KVM_SURFACE_NONE);
    lib_test_assert(kvm_session_next_action(route, 0, 1, 0, 0) == KVM_SURFACE_NONE);
    route = kvm_session_route_for(KVM_SESSION_WINDOW, KVM_SESSION_INACTIVE, LIB_TRUE, LIB_TRUE);
    lib_test_assert(!route.window_enabled && route.console == KVM_CONSOLE_UNUSED);
    lib_test_assert(kvm_session_next_action(route, 0, 1, 0, 0) == KVM_SURFACE_DESTROY_WINDOW);
}

static lib_status fill(void *context, kvm_window_frame_storage *storage, lib_bool *produced)
{
    *produced = LIB_TRUE;
    return *(lib_bool *)context ?
        kvm_window_frame_prepare_graphics(storage, 1, 1, 1) :
        kvm_window_frame_prepare_text(storage, 1, 1, 1, LIB_FALSE);
}

static lib_status status_page(void *context, kvm_text_frame *frame)
{
    (void)context;
    lib_test_assert(kvm_console_frame_prepare(frame, 1, 1, 1, LIB_FALSE) == LIB_STATUS_OK);
    frame->cells[0] = kvm_text_character('G', 0, KVM_TEXT_NARROW);
    return LIB_STATUS_OK;
}

static kvm_frame_publication capture(lib_bool graphics)
{
    kvm_frame_output output = kvm_publisher_output(&publisher);
    const kvm_window_frame *frame;
    lib_test_assert(output.capture(output.context, 1, fill, &graphics, &frame) == LIB_STATUS_OK);
    return (kvm_frame_publication){ .sequence = frame->sequence,
        .graphics = graphics, .console_current = LIB_TRUE };
}

int main(void)
{
    check_routing();
    kvm_frame_publication frame = {0};
    kvm_session_options options = { .delivery.input_context = &publisher,
        .window.content_policy = KVM_WINDOW_CONTENT_ADAPTIVE };
    kvm_input_event select = { .type = KVM_EVENT_HOTKEY, .data.hotkey.identifier = KVM_TOGGLE_INTERFACE };
    kvm_input_event toggle = { .type = KVM_EVENT_HOTKEY, .data.hotkey.identifier = KVM_TOGGLE_FULLSCREEN };
    const kvm_input_event release = { .type = KVM_EVENT_HOTKEY, .data.hotkey.identifier = KVM_RELEASE_MOUSE };
    const kvm_input_event product = { .type = KVM_EVENT_HOTKEY, .data.hotkey.identifier = "product" };
    kvm_session *session;
    kvm_window_viewport viewport;
    lib_bool handled;
    lib_test_assert(kvm_session_classify_hotkey(select.data.hotkey.identifier) == KVM_ACTION_INTERFACE);
    lib_test_assert(kvm_session_classify_hotkey(toggle.data.hotkey.identifier) == KVM_ACTION_FULLSCREEN);
    lib_test_assert(kvm_session_classify_hotkey(release.data.hotkey.identifier) == KVM_ACTION_RELEASE_MOUSE);
    lib_test_assert(kvm_session_classify_hotkey(product.data.hotkey.identifier) == KVM_ACTION_UNHANDLED);
    lib_test_assert(kvm_session_create(&options, &session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_handle_hotkey(session, &product, &handled) == LIB_STATUS_OK && !handled);
    lib_test_assert(*kvm_session_get_selection(session) == KVM_SESSION_CONSOLE);
    lib_test_assert(kvm_session_release_window_mouse(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_publisher_initialize(&publisher) == LIB_STATUS_OK);
    kvm_publisher_set_console_status_source(&publisher, status_page, LIB_NULL, LIB_FALSE);
    frame = capture(LIB_TRUE);
    lib_test_assert(kvm_session_bind_publisher(session, &publisher) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(session, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_handle_hotkey(session, &release, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_IO_ERROR);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 2 && console_calls == 1);
    toggle.origin = (kvm_input_origin){ .identity = identity, .source = KVM_INPUT_WINDOW };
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
    lib_test_assert(!kvm_session_take_viewport(session, toggle.origin.identity, &viewport));
    lib_test_assert(kvm_session_take_viewport(session, identity, &viewport));
    toggle.origin = (kvm_input_origin){ .identity = identity, .source = KVM_INPUT_WINDOW };
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && !fullscreen);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 3 && console_calls == 1);
    lib_test_assert(kvm_session_destroy_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_request_ack(session, KVM_SESSION_CONSOLE) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_session_create_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_request_ack(session, KVM_SESSION_CONSOLE) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 3 && console_calls == 2);
    /* Dynamic status follows every frame. A fixed notice survives until text or retirement. */
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK);
    frame = capture(LIB_TRUE);
    frame.console_current = LIB_FALSE;
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 4 && console_calls == 2);
    frame.console_current = LIB_TRUE;
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 4 && console_calls == 3);
    kvm_publisher_set_console_status_source(&publisher, status_page, LIB_NULL, LIB_TRUE);
    (void)capture(LIB_FALSE);
    frame = capture(LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    frame = capture(LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 6 && console_calls == 4);
    frame = capture(LIB_FALSE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 6 && console_calls == 5);
    frame = capture(LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_destroy_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(window_calls == 7 && console_calls == 7);

    /* The pending graphics wake can actually consume an intervening text frame.
     * Session sees only graphics on both sides of that skipped observation. */
    (void)capture(LIB_FALSE);
    const kvm_text_frame *page = kvm_frame_exchange_take(publisher.console_frames, LIB_NULL);
    lib_test_assert(page && page->cells[0] == 0);
    kvm_frame_exchange_finish(publisher.console_frames, LIB_TRUE);
    frame = capture(LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(console_calls == 8);
    page = kvm_frame_exchange_take(publisher.console_frames, LIB_NULL);
    lib_test_assert(page && kvm_text_symbol(page->cells[0]) == 'G');
    kvm_frame_exchange_finish(publisher.console_frames, LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, capture(LIB_TRUE)) == LIB_STATUS_OK);
    lib_test_assert(console_calls == 8);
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
