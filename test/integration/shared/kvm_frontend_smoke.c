#include "../../../tools/test-launcher/private_console_interface.h"
#include "../../lib/window/desktop_interface.h"
#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"
#include "kvm/base/publisher_interface.h"
#include "lib/types/test_interface.h"

static lib_base_sync_event *shared_integration_test_ack;
static kvm_types_input_origin shared_integration_test_origin;
static lib_u32 shared_integration_test_retired, shared_integration_test_closed, shared_integration_test_middle;

static lib_bool shared_integration_test_receive(void *context, const kvm_types_input_event *event)
{
    (void)context;
    if (event->type == KVM_TYPES_EVENT_ACK) {
        lib_test_assert(event->data.ack.status == LIB_STATUS_OK);
        shared_integration_test_origin = event->origin;
        /* Capture must be sampled on the Window thread. */
        lib_window_test_desktop_sample_capture();
        return lib_base_sync_event_signal(shared_integration_test_ack) == LIB_STATUS_OK;
    }
    if (event->type == KVM_TYPES_EVENT_SOURCE_RETIRED) {
        lib_test_assert(event->origin.source == (shared_integration_test_retired ? KVM_TYPES_INPUT_WINDOW : KVM_TYPES_INPUT_CONSOLE));
        ++shared_integration_test_retired;
    }
    if (event->type == KVM_TYPES_EVENT_WINDOW_CLOSE) ++shared_integration_test_closed;
    if (event->type == KVM_TYPES_EVENT_MOUSE && (event->data.mouse.buttons & LIB_MOUSE_BUTTON_MIDDLE))
        ++shared_integration_test_middle;
    return LIB_TRUE;
}

static void shared_integration_test_failure(void *context, lib_u64 identity, lib_status status)
{
    (void)context; (void)identity; (void)status;
    lib_test_assert(!"unexpected KVM failure");
}

static void shared_integration_test_barrier(kvm_session *kvm, kvm_types_session_selection target)
{
    lib_test_assert(kvm_session_request_ack(kvm, target) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(shared_integration_test_ack, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(shared_integration_test_origin.identity);
    lib_test_assert(shared_integration_test_origin.source == (target == KVM_TYPES_SESSION_WINDOW ? KVM_TYPES_INPUT_WINDOW : KVM_TYPES_INPUT_CONSOLE));
}

static lib_status shared_integration_test_fill(void *context, kvm_types_window_frame_storage *storage,
    lib_bool *out_produced)
{
    if (*(lib_bool *)context) {
        lib_test_assert(kvm_base_window_frame_prepare_graphics(storage, 320, 200, 320) == LIB_STATUS_OK);
        storage->data.graphics->pixels[0] = 0xff0000;
    } else {
        lib_test_assert(kvm_base_window_frame_prepare_text(storage, 80, 25, 80, LIB_TRUE) == LIB_STATUS_OK);
        storage->data.text->font->characters.primary[0] = 'A';
        storage->data.text->cells[0] = kvm_base_text_glyph(0, 7);
        storage->data.text->text_palette[7] = 0xffffff;
    }
    *out_produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

static void shared_integration_test_publish(kvm_session *kvm, kvm_base_publisher *publisher, lib_bool graphics)
{
    kvm_types_frame_output output = kvm_base_publisher_output(publisher);
    const kvm_types_window_frame *frame;
    lib_test_assert(output.capture(output.context, 1, shared_integration_test_fill, &graphics, &frame) == LIB_STATUS_OK);
    kvm_session_frame_publication publication = {
        .sequence = frame->sequence, .graphics = graphics, .console_current = !graphics
    };
    lib_test_assert(kvm_session_publish_frame(kvm, publication) == LIB_STATUS_OK);
    shared_integration_test_barrier(kvm, *kvm_session_get_selection(kvm));
}

int main(int argc, char **argv)
{
    if (!test_private_console(argc, argv)) return 125;
    kvm_session_options options = { .delivery = { .input_sink = shared_integration_test_receive, .failure_sink = shared_integration_test_failure } };
    kvm_session *kvm;
    lib_console_broker *broker;
    kvm_base_publisher text, graphics;
    lib_bool handled;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &shared_integration_test_ack) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create(&options, &kvm) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(kvm) == KVM_TYPES_SESSION_CONSOLE);
    lib_test_assert(kvm_base_publisher_initialize(&text) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(kvm, &text) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_console(kvm) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_create(kvm_session_console(kvm), LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_OK);
    shared_integration_test_publish(kvm, &text, LIB_FALSE);
    kvm_types_input_event select = { .type = KVM_TYPES_EVENT_HOTKEY, .origin = shared_integration_test_origin,
        .data.hotkey.identifier = KVM_TYPES_TOGGLE_INTERFACE };
    lib_test_assert(kvm_session_handle_hotkey(kvm, &select, &handled) == LIB_STATUS_OK && handled);
    lib_test_assert(*kvm_session_get_selection(kvm) == KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(lib_console_broker_destroy(broker) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_destroy_console(kvm) == LIB_STATUS_OK && shared_integration_test_retired == 1);
    lib_test_assert(kvm_session_bind_publisher(kvm, LIB_NULL) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&text);

    lib_test_assert(kvm_base_publisher_initialize(&graphics) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(kvm, &graphics) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_window(kvm, "Standalone KVM", LIB_FALSE) == LIB_STATUS_OK);
    lib_window_test_desktop_locate();
    lib_window_rect initial = lib_window_test_desktop_rect(LIB_FALSE);
    shared_integration_test_publish(kvm, &graphics, LIB_TRUE);
    lib_test_assert(shared_integration_test_origin.identity != select.origin.identity);
    lib_test_assert(lib_window_test_desktop_double_clicks());
    kvm_types_window_viewport viewport;
    lib_test_assert(!kvm_session_take_viewport(kvm, shared_integration_test_origin.identity, &viewport));
    kvm_types_input_event fullscreen = { .type = KVM_TYPES_EVENT_HOTKEY, .origin = shared_integration_test_origin,
        .data.hotkey.identifier = KVM_TYPES_TOGGLE_FULLSCREEN };
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    shared_integration_test_barrier(kvm, KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(lib_window_test_desktop_captured() && lib_window_test_desktop_popup());
    lib_test_assert(!kvm_session_take_viewport(kvm, select.origin.identity, &viewport));
    lib_test_assert(kvm_session_take_viewport(kvm, shared_integration_test_origin.identity, &viewport));
    lib_test_assert(viewport.width && viewport.height && viewport.revision);
    lib_test_assert(!kvm_session_take_viewport(kvm, shared_integration_test_origin.identity, &viewport));
    lib_u32 revision = viewport.revision;
    lib_test_assert(kvm_session_set_frozen(kvm, LIB_TRUE) == LIB_STATUS_OK);
    shared_integration_test_barrier(kvm, KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(!kvm_session_take_viewport(kvm, shared_integration_test_origin.identity, &viewport));
    lib_test_assert(kvm_session_set_frozen(kvm, LIB_FALSE) == LIB_STATUS_OK);
    shared_integration_test_barrier(kvm, KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(kvm_session_take_viewport(kvm, shared_integration_test_origin.identity, &viewport) && viewport.revision > revision);
    lib_window_test_desktop_middle_click();
    lib_test_assert(kvm_session_release_window_mouse(kvm) == LIB_STATUS_OK);
    shared_integration_test_barrier(kvm, KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(lib_window_test_desktop_released() && shared_integration_test_middle);
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    shared_integration_test_barrier(kvm, KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(!lib_window_test_desktop_popup());
    lib_test_assert(!kvm_session_take_viewport(kvm, shared_integration_test_origin.identity, &viewport));
    lib_window_test_desktop_close();
    lib_test_assert(kvm_session_destroy(kvm) == LIB_STATUS_OK);
    lib_test_assert(!lib_window_test_desktop_alive() && shared_integration_test_closed == 1 && shared_integration_test_retired == 2);

    options.display = KVM_TYPES_SESSION_WINDOW;
    options.window.full_screen = LIB_TRUE;
    options.window.content_policy = KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
    lib_test_assert(kvm_session_create(&options, &kvm) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(kvm) == KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(kvm_session_bind_publisher(kvm, &graphics) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_window(kvm, "Fullscreen KVM", LIB_FALSE) == LIB_STATUS_OK);
    shared_integration_test_publish(kvm, &graphics, LIB_TRUE);
    lib_window_test_desktop_locate();
    lib_test_assert(lib_window_test_desktop_captured() && shared_integration_test_origin.identity != fullscreen.origin.identity);
    lib_test_assert(lib_window_test_desktop_popup());
    lib_test_assert(kvm_session_take_viewport(kvm, shared_integration_test_origin.identity, &viewport));
    lib_test_assert(viewport.revision == 1u);
    lib_window_rect client = lib_window_test_desktop_rect(LIB_TRUE);
    lib_test_assert(viewport.width == (lib_u32)(client.right - client.left));
    lib_test_assert(viewport.height == (lib_u32)(client.bottom - client.top));
    fullscreen.origin = shared_integration_test_origin;
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    shared_integration_test_barrier(kvm, KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(!lib_window_test_desktop_popup());
    lib_window_rect restored = lib_window_test_desktop_rect(LIB_FALSE);
    lib_test_assert(restored.left == initial.left && restored.top == initial.top);
    lib_test_assert(restored.right == initial.right && restored.bottom == initial.bottom);
    lib_test_assert(kvm_session_destroy(kvm) == LIB_STATUS_OK && shared_integration_test_retired == 3);
    kvm_base_publisher_dispose(&graphics);
    lib_base_sync_event_destroy(shared_integration_test_ack);
    return 0;
}
