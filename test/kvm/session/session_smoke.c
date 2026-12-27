#include "kvm/session/session_interface.h"
#include "kvm/base/publisher_interface.h"
#include "kvm/console/console_interface.h"
#include "kvm/window/window_interface.h"
#include "lib/types/test_interface.h"

/* Record leaf calls without opening a desktop or starting either worker. */
static kvm_base_publisher kvm_session_test_publisher;
static lib_u64 kvm_session_test_identity;
static lib_bool kvm_session_test_fullscreen, kvm_session_test_create_failure;
static lib_u32 kvm_session_test_destroyed, kvm_session_test_fullscreen_requests;
static lib_status kvm_session_test_control_status = LIB_STATUS_OK;
static lib_u32 kvm_session_test_window_calls, kvm_session_test_console_calls;

lib_status kvm_window_create(const kvm_window_options *options,
    const kvm_base_component_delivery *delivery, const char *initial_title, lib_bool initial_frozen, kvm_window **out_window)
{
    lib_test_assert(delivery->input_context == &kvm_session_test_publisher);
    lib_test_assert(initial_title && !initial_frozen);
    lib_test_assert(options->content_policy == KVM_TYPES_WINDOW_CONTENT_ADAPTIVE);
    if (kvm_session_test_create_failure) return LIB_STATUS_INVALID_STATE;
    *out_window = (kvm_window *)&kvm_session_test_identity;
    ++kvm_session_test_identity;
    kvm_session_test_fullscreen = options->full_screen;
    return LIB_STATUS_OK;
}

lib_u64 kvm_window_source_identity(const kvm_window *window)
{ (void)window; return kvm_session_test_identity; }

lib_status kvm_window_set_fullscreen(kvm_window *window, lib_bool enabled)
{
    lib_test_assert(window == (kvm_window *)&kvm_session_test_identity);
    lib_test_assert(enabled != kvm_session_test_fullscreen);
    ++kvm_session_test_fullscreen_requests;
    if (kvm_session_test_control_status != LIB_STATUS_OK) return kvm_session_test_control_status;
    kvm_session_test_fullscreen = enabled;
    return LIB_STATUS_OK;
}

lib_status kvm_window_publish_frame(kvm_window *window, kvm_base_frame_exchange *frames)
{
    lib_test_assert(window && frames == kvm_session_test_publisher.frames);
    return ++kvm_session_test_window_calls == 1u ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

lib_status kvm_console_create(const kvm_console_options *options,
    const kvm_base_component_delivery *delivery, kvm_console **out_console)
{
    (void)options;
    lib_test_assert(delivery->input_context == &kvm_session_test_publisher);
    *out_console = (kvm_console *)&kvm_session_test_console_calls;
    return LIB_STATUS_OK;
}

lib_status kvm_console_publish_frame(kvm_console *console, kvm_base_frame_exchange *frames)
{
    lib_test_assert(console && frames == kvm_session_test_publisher.console_frames);
    ++kvm_session_test_console_calls;
    return LIB_STATUS_OK;
}

lib_status kvm_window_destroy(kvm_window *window)
{
    lib_test_assert(window == (kvm_window *)&kvm_session_test_identity);
    ++kvm_session_test_destroyed;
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
{ lib_test_assert(window == (kvm_window *)&kvm_session_test_identity); return kvm_session_test_control_status; }
lib_status kvm_window_request_ack(kvm_window *window)
{ (void)window; return LIB_STATUS_OK; }
lib_status kvm_console_request_ack(kvm_console *console)
{ (void)console; return LIB_STATUS_OK; }
lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source_identity, kvm_types_window_viewport *out_viewport)
{
    if (!window || source_identity != kvm_session_test_identity) return LIB_FALSE;
    lib_test_assert(window == (kvm_window *)&kvm_session_test_identity);
    out_viewport->revision = 5u;
    return LIB_TRUE;
}

static void kvm_session_test_check_routing(void)
{
    kvm_session_route route = kvm_session_route_for(KVM_TYPES_SESSION_CONSOLE,
        KVM_SESSION_ACTIVE, LIB_FALSE, LIB_FALSE);
    lib_test_assert(!route.window_enabled && route.console == KVM_SESSION_CONSOLE_UNUSED);
    route = kvm_session_route_for(KVM_TYPES_SESSION_CONSOLE, KVM_SESSION_ACTIVE, LIB_TRUE, LIB_FALSE);
    lib_test_assert(!route.window_enabled && route.console == KVM_SESSION_CONSOLE_TEXT);
    route = kvm_session_route_for(KVM_TYPES_SESSION_CONSOLE, KVM_SESSION_ACTIVE, LIB_TRUE, LIB_TRUE);
    lib_test_assert(route.window_enabled && route.console == KVM_SESSION_CONSOLE_STATUS);
    lib_test_assert(kvm_session_next_action(route, 1, 0, 0, 0) == KVM_SESSION_SURFACE_CREATE_CONSOLE);
    lib_test_assert(kvm_session_next_action(route, 1, 0, 1, 0) == KVM_SESSION_SURFACE_ATTACH_CONSOLE);
    lib_test_assert(kvm_session_next_action(route, 1, 0, 1, 1) == KVM_SESSION_SURFACE_CREATE_WINDOW);
    route = kvm_session_route_for(KVM_TYPES_SESSION_WINDOW, KVM_SESSION_FROZEN, LIB_TRUE, LIB_FALSE);
    lib_test_assert(route.window_enabled && route.console == KVM_SESSION_CONSOLE_UNUSED);
    lib_test_assert(kvm_session_next_action(route, 0, 1, 1, 1) == KVM_SESSION_SURFACE_DETACH_CONSOLE);
    lib_test_assert(kvm_session_next_action(route, 0, 1, 1, 0) == KVM_SESSION_SURFACE_DESTROY_CONSOLE);
    lib_test_assert(kvm_session_next_action(route, 0, 0, 0, 0) == KVM_SESSION_SURFACE_NONE);
    lib_test_assert(kvm_session_next_action(route, 0, 1, 0, 0) == KVM_SESSION_SURFACE_NONE);
    route = kvm_session_route_for(KVM_TYPES_SESSION_WINDOW, KVM_SESSION_INACTIVE, LIB_TRUE, LIB_TRUE);
    lib_test_assert(!route.window_enabled && route.console == KVM_SESSION_CONSOLE_UNUSED);
    lib_test_assert(kvm_session_next_action(route, 0, 1, 0, 0) == KVM_SESSION_SURFACE_DESTROY_WINDOW);
}

static lib_status kvm_session_test_fill(void *context, kvm_types_window_frame_storage *storage, lib_bool *out_produced)
{
    *out_produced = LIB_TRUE;
    return *(lib_bool *)context ?
        kvm_base_window_frame_prepare_graphics(storage, 1, 1, 1) :
        kvm_base_window_frame_prepare_text(storage, 1, 1, 1, LIB_FALSE);
}

static lib_status kvm_session_test_status_page(void *context, kvm_types_text_frame *frame)
{
    (void)context;
    lib_test_assert(kvm_base_console_frame_prepare(frame, 1, 1, 1, LIB_FALSE) == LIB_STATUS_OK);
    frame->cells[0] = kvm_base_text_character('G', 0, KVM_TYPES_TEXT_NARROW);
    return LIB_STATUS_OK;
}

static kvm_session_frame_publication kvm_session_test_capture(lib_bool graphics)
{
    kvm_types_frame_output output = kvm_base_publisher_output(&kvm_session_test_publisher);
    const kvm_types_window_frame *frame;
    lib_test_assert(output.capture(output.context, 1, kvm_session_test_fill, &graphics, &frame) == LIB_STATUS_OK);
    return (kvm_session_frame_publication){ .sequence = frame->sequence,
        .graphics = graphics, .console_current = LIB_TRUE };
}

int main(void)
{
    kvm_session_test_check_routing();
    kvm_session_frame_publication frame = {0};
    kvm_session_options options = { .delivery.input_context = &kvm_session_test_publisher,
        .window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE };
    kvm_types_input_event select = { .type = KVM_TYPES_EVENT_HOTKEY, .data.hotkey.identifier = KVM_TYPES_TOGGLE_INTERFACE };
    kvm_types_input_event toggle = { .type = KVM_TYPES_EVENT_HOTKEY, .data.hotkey.identifier = KVM_TYPES_TOGGLE_FULLSCREEN };
    const kvm_types_input_event release = { .type = KVM_TYPES_EVENT_HOTKEY, .data.hotkey.identifier = KVM_TYPES_RELEASE_MOUSE };
    kvm_types_input_event product = { .type = KVM_TYPES_EVENT_HOTKEY, .data.hotkey.identifier = "product" };
    kvm_session *session;
    kvm_types_window_viewport viewport;
    lib_bool handled;
    lib_test_assert(kvm_session_classify_hotkey(select.data.hotkey.identifier) == KVM_SESSION_ACTION_INTERFACE);
    lib_test_assert(kvm_session_classify_hotkey(toggle.data.hotkey.identifier) == KVM_SESSION_ACTION_FULLSCREEN);
    lib_test_assert(kvm_session_classify_hotkey(release.data.hotkey.identifier) == KVM_SESSION_ACTION_RELEASE_MOUSE);
    lib_test_assert(kvm_session_classify_hotkey(product.data.hotkey.identifier) == KVM_SESSION_ACTION_UNHANDLED);
    lib_test_assert(kvm_session_create(&options, &session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_handle_hotkey(session, &product, &handled) == LIB_STATUS_OK && !handled);
    lib_test_assert(*kvm_session_get_selection(session) == KVM_TYPES_SESSION_CONSOLE);
    lib_test_assert(kvm_session_release_window_mouse(session) == LIB_STATUS_OK);
    product.data.hotkey.identifier[0] = 0;
    lib_test_assert(kvm_session_handle_hotkey(session, &product, &handled) == LIB_STATUS_OK && !handled);
    lib_test_assert(kvm_session_handle_hotkey(session, &release, &handled) == LIB_STATUS_OK && handled);
    toggle.origin = (kvm_types_input_origin){ .identity = 17u, .source = KVM_TYPES_INPUT_WINDOW };
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_test_fullscreen_requests == 0u);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_publisher_initialize(&kvm_session_test_publisher) == LIB_STATUS_OK);
    kvm_base_publisher_set_console_status_source(&kvm_session_test_publisher, kvm_session_test_status_page, LIB_NULL, LIB_FALSE);
    frame = kvm_session_test_capture(LIB_TRUE);
    lib_test_assert(kvm_session_bind_publisher(session, &kvm_session_test_publisher) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(session, LIB_NULL) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(*kvm_session_get_selection(session) == KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_test_fullscreen_requests == 0u);
    kvm_session_test_control_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(kvm_session_handle_hotkey(session, &release, &handled) == LIB_STATUS_IO_ERROR && handled);
    kvm_session_test_control_status = LIB_STATUS_OK;
    lib_test_assert(kvm_session_handle_hotkey(session, &release, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_IO_ERROR);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_window_calls == 2 && kvm_session_test_console_calls == 1);
    toggle.origin = (kvm_types_input_origin){ .identity = kvm_session_test_identity, .source = KVM_TYPES_INPUT_WINDOW };
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_test_fullscreen_requests == 1u && kvm_session_test_fullscreen);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK && handled);
    /* A graphics Window handles CAF even with Console selected for text. */
    lib_test_assert(*kvm_session_get_selection(session) == KVM_TYPES_SESSION_CONSOLE);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && !kvm_session_test_fullscreen);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && kvm_session_test_fullscreen);
    kvm_session_test_control_status = LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_LIMIT_EXCEEDED && handled);
    kvm_session_test_control_status = LIB_STATUS_OK;
    lib_test_assert(kvm_session_test_fullscreen_requests == 4u && kvm_session_test_fullscreen);
    lib_test_assert(*kvm_session_get_selection(session) == KVM_TYPES_SESSION_CONSOLE);
    lib_test_assert(kvm_session_destroy_window(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK);
    /* A failed creation leaves no leaf and preserves the preference for retry. */
    kvm_session_test_create_failure = LIB_TRUE;
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_session_test_destroyed == 1u);
    kvm_session_test_create_failure = LIB_FALSE;
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_OK && kvm_session_test_fullscreen);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && kvm_session_test_fullscreen);
    lib_test_assert(!kvm_session_take_viewport(session, toggle.origin.identity, &viewport));
    lib_test_assert(kvm_session_take_viewport(session, kvm_session_test_identity, &viewport));
    lib_test_assert(viewport.revision == 5u);
    toggle.origin = (kvm_types_input_origin){ .identity = kvm_session_test_identity, .source = KVM_TYPES_INPUT_WINDOW };
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && !kvm_session_test_fullscreen);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_window_calls == 3 && kvm_session_test_console_calls == 1);
    lib_test_assert(kvm_session_destroy_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_request_ack(session, KVM_TYPES_SESSION_CONSOLE) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_session_create_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_request_ack(session, KVM_TYPES_SESSION_CONSOLE) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_window_calls == 3 && kvm_session_test_console_calls == 2);
    /* Dynamic status follows every frame. A fixed notice survives until text or retirement. */
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK);
    frame = kvm_session_test_capture(LIB_TRUE);
    frame.console_current = LIB_FALSE;
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_window_calls == 4 && kvm_session_test_console_calls == 2);
    frame.console_current = LIB_TRUE;
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_window_calls == 4 && kvm_session_test_console_calls == 3);
    kvm_base_publisher_set_console_status_source(&kvm_session_test_publisher, kvm_session_test_status_page, LIB_NULL, LIB_TRUE);
    (void)kvm_session_test_capture(LIB_FALSE);
    frame = kvm_session_test_capture(LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    frame = kvm_session_test_capture(LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_window_calls == 6 && kvm_session_test_console_calls == 4);
    frame = kvm_session_test_capture(LIB_FALSE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_window_calls == 6 && kvm_session_test_console_calls == 5);
    frame = kvm_session_test_capture(LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_destroy_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_console(session) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_window_calls == 7 && kvm_session_test_console_calls == 7);

    /* The pending graphics wake can actually consume an intervening text frame.
     * Session sees only graphics on both sides of that skipped observation. */
    (void)kvm_session_test_capture(LIB_FALSE);
    const kvm_types_text_frame *page = kvm_base_frame_exchange_take(kvm_session_test_publisher.console_frames, LIB_NULL);
    lib_test_assert(page && page->cells[0] == 0);
    kvm_base_frame_exchange_finish(kvm_session_test_publisher.console_frames, LIB_TRUE);
    frame = kvm_session_test_capture(LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_console_calls == 8);
    page = kvm_base_frame_exchange_take(kvm_session_test_publisher.console_frames, LIB_NULL);
    lib_test_assert(page && kvm_base_text_symbol(page->cells[0]) == 'G');
    kvm_base_frame_exchange_finish(kvm_session_test_publisher.console_frames, LIB_TRUE);
    lib_test_assert(kvm_session_publish_frame(session, kvm_session_test_capture(LIB_TRUE)) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_test_console_calls == 8);
    lib_test_assert(kvm_session_destroy(session) == LIB_STATUS_OK && kvm_session_test_destroyed == 2u);
    kvm_base_publisher_dispose(&kvm_session_test_publisher);

    /* Console can remember fullscreen without selecting Window at startup. */
    options.window.full_screen = LIB_TRUE;
    lib_test_assert(kvm_session_create(&options, &session) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(session) == KVM_TYPES_SESSION_CONSOLE);
    lib_test_assert(kvm_session_handle_hotkey(session, &toggle, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_handle_hotkey(session, &select, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_OK && kvm_session_test_fullscreen);
    lib_test_assert(kvm_session_destroy(session) == LIB_STATUS_OK && kvm_session_test_destroyed == 3u);
    return 0;
}
