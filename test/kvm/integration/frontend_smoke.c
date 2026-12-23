#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"
#include "kvm/base/publisher_interface.h"
#include "lib/types/os_console_interface.h"
#include "lib/types/os_process_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/test_interface.h"

static base_sync_event *ack;
static lib_u64 source;
static lib_win32_hwnd window, captured;
static lib_u32 retired, closed, middle;

static lib_bool receive(void *context, const kvm_input_event *event)
{
    (void)context;
    if (event->type == KVM_EVENT_ACK) {
        lib_test_assert(event->data.ack.status == LIB_STATUS_OK);
        source = event->source_identity;
        /* GetCapture must execute on the Window thread. */
        captured = lib_win32_get_capture();
        return base_sync_event_signal(ack) == LIB_STATUS_OK;
    }
    if (event->type == KVM_EVENT_SOURCE_RETIRED) ++retired;
    if (event->type == KVM_EVENT_WINDOW_CLOSE) ++closed;
    if (event->type == KVM_EVENT_MOUSE && (event->data.mouse.buttons & LIB_MOUSE_BUTTON_MIDDLE))
        ++middle;
    return LIB_TRUE;
}

static void failure(void *context, lib_u64 identity, lib_status status)
{
    (void)context; (void)identity; (void)status;
    lib_test_assert(!"unexpected KVM failure");
}

static void barrier(kvm_session *kvm, kvm_session_selection target)
{
    lib_test_assert(kvm_session_request_ack(kvm, target) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(ack, 5000) == BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(source);
}

static lib_status fill(void *context, kvm_window_frame_storage *storage,
    lib_bool *produced)
{
    if (*(lib_bool *)context) {
        lib_test_assert(kvm_window_frame_prepare_graphics(storage, 320, 200, 320) == LIB_STATUS_OK);
        storage->data.graphics->pixels[0] = 0xff0000;
    } else {
        lib_test_assert(kvm_window_frame_prepare_text(storage, 80, 25, 80, LIB_TRUE) == LIB_STATUS_OK);
        storage->data.text->font->characters.primary[0] = 'A';
        storage->data.text->cells[0] = kvm_text_glyph(0, 7);
        storage->data.text->text_palette[7] = 0xffffff;
    }
    *produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

static void publish(kvm_session *kvm, kvm_publisher *publisher, lib_bool graphics)
{
    kvm_frame_output output = kvm_publisher_output(publisher);
    const kvm_window_frame *frame;
    lib_test_assert(output.capture(output.context, 1, fill, &graphics, &frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_publish_frame(kvm, frame->sequence, graphics, !graphics) == LIB_STATUS_OK);
    barrier(kvm, *kvm_session_get_selection(kvm));
}

static lib_win32_bool LIB_WIN32_CALLBACK locate(lib_win32_hwnd w, lib_win32_lparam unused)
{
    lib_win32_dword pid;
    wchar_t name[64];
    (void)unused;
    lib_win32_get_window_thread_process_id(w, &pid);
    if (pid == lib_win32_get_current_process_id() && lib_win32_get_class_name_w(w, name, 64) &&
        wcscmp(name, L"LibKvmWindow") == 0) window = w;
    return LIB_WIN32_TRUE;
}

static void send_checked(lib_win32_uint message)
{
    lib_win32_dword_ptr result;
    lib_test_assert(lib_win32_send_message_timeout_w(window, message, 0, 0,
        LIB_WIN32_SMTO_ABORT_IF_HUNG, 3000, &result));
}

int main(void)
{
    kvm_component_options sink = { .input_sink = receive, .failure_sink = failure };
    kvm_session_options options = { .window_input = sink, .console_input = sink };
    kvm_session *kvm;
    console_broker *broker;
    kvm_publisher text, graphics;
    lib_bool handled;
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &ack) == LIB_STATUS_OK);
    (void)lib_win32_free_console();
    lib_test_assert(lib_win32_alloc_console());
    lib_test_assert(kvm_session_create(&options, &kvm) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(kvm) == KVM_SESSION_CONSOLE);
    lib_test_assert(kvm_publisher_initialize(&text) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(kvm, &text) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_console(kvm) == LIB_STATUS_OK);
    lib_test_assert(console_broker_create(kvm_session_console(kvm), CONSOLE_BROKER_RAW_EVENTS,
        &broker) == LIB_STATUS_OK);
    publish(kvm, &text, LIB_FALSE);
    kvm_input_event select = { .type = KVM_EVENT_HOTKEY, .source_identity = source,
        .data.hotkey.identifier = KVM_TOGGLE_INTERFACE };
    lib_test_assert(kvm_session_handle_hotkey(kvm, &select, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(*kvm_session_get_selection(kvm) == KVM_SESSION_WINDOW);
    lib_test_assert(console_broker_destroy(broker) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_destroy_console(kvm) == LIB_STATUS_OK && retired == 1);
    lib_test_assert(kvm_session_bind_publisher(kvm, LIB_NULL) == LIB_STATUS_OK);
    kvm_publisher_dispose(&text);

    lib_test_assert(kvm_publisher_initialize(&graphics) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(kvm, &graphics) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_window(kvm, "Standalone KVM", LIB_FALSE) == LIB_STATUS_OK);
    publish(kvm, &graphics, LIB_TRUE);
    lib_win32_enum_windows(locate, 0);
    lib_test_assert(window && source != select.source_identity);
    lib_test_assert(lib_win32_get_class_long_w(window, LIB_WIN32_GCL_STYLE) & LIB_WIN32_CS_DBLCLKS);
    kvm_window_viewport viewport;
    lib_test_assert(!kvm_session_take_viewport(kvm, source, &viewport));
    kvm_input_event fullscreen = { .type = KVM_EVENT_HOTKEY, .source_identity = source,
        .data.hotkey.identifier = KVM_TOGGLE_FULLSCREEN };
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(captured == window && (lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE) & LIB_WIN32_WS_POPUP));
    lib_test_assert(!kvm_session_take_viewport(kvm, select.source_identity, &viewport));
    lib_test_assert(kvm_session_take_viewport(kvm, source, &viewport));
    lib_test_assert(viewport.width && viewport.height && viewport.revision);
    lib_test_assert(!kvm_session_take_viewport(kvm, source, &viewport));
    lib_u32 revision = viewport.revision;
    lib_test_assert(kvm_session_set_frozen(kvm, LIB_TRUE) == LIB_STATUS_OK);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(!kvm_session_take_viewport(kvm, source, &viewport));
    lib_test_assert(kvm_session_set_frozen(kvm, LIB_FALSE) == LIB_STATUS_OK);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(kvm_session_take_viewport(kvm, source, &viewport) && viewport.revision > revision);
    send_checked(LIB_WIN32_WM_MBUTTONDOWN);
    send_checked(LIB_WIN32_WM_MBUTTONUP);
    lib_test_assert(kvm_session_release_window_mouse(kvm) == LIB_STATUS_OK);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(!captured && middle);
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(!(lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE) & LIB_WIN32_WS_POPUP));
    lib_test_assert(!kvm_session_take_viewport(kvm, source, &viewport));
    send_checked(LIB_WIN32_WM_CLOSE);
    lib_test_assert(kvm_session_destroy(kvm) == LIB_STATUS_OK);
    lib_test_assert(!lib_win32_is_window(window) && closed == 1 && retired == 2);

    options.display = KVM_SESSION_WINDOW;
    options.full_screen = LIB_TRUE;
    window = LIB_NULL;
    lib_test_assert(kvm_session_create(&options, &kvm) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(kvm) == KVM_SESSION_WINDOW);
    lib_test_assert(kvm_session_bind_publisher(kvm, &graphics) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_window(kvm, "Fullscreen KVM", LIB_FALSE) == LIB_STATUS_OK);
    publish(kvm, &graphics, LIB_TRUE);
    lib_win32_enum_windows(locate, 0);
    lib_test_assert(window && captured == window && source != fullscreen.source_identity);
    lib_test_assert(lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE) & LIB_WIN32_WS_POPUP);
    fullscreen.source_identity = source;
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(!(lib_win32_get_window_long_ptr_a(window, LIB_WIN32_GWL_STYLE) & LIB_WIN32_WS_POPUP));
    lib_test_assert(kvm_session_destroy(kvm) == LIB_STATUS_OK && retired == 3);
    kvm_publisher_dispose(&graphics);
    base_sync_event_destroy(ack);
    lib_test_assert(lib_win32_free_console());
    return 0;
}
