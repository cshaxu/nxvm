#include "../../lib/window/desktop_interface.h"
#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"
#include "kvm/base/publisher_interface.h"
#include "lib/types/test_interface.h"

static base_sync_event *ack;
static kvm_input_origin origin;
static lib_u32 retired, closed, middle;

static lib_bool receive(void *context, const kvm_input_event *event)
{
    (void)context;
    if (event->type == KVM_EVENT_ACK) {
        lib_test_assert(event->data.ack.status == LIB_STATUS_OK);
        origin = event->origin;
        /* Capture must be sampled on the Window thread. */
        lib_test_window_sample_capture();
        return base_sync_event_signal(ack) == LIB_STATUS_OK;
    }
    if (event->type == KVM_EVENT_SOURCE_RETIRED) {
        lib_test_assert(event->origin.source == (retired ? KVM_INPUT_WINDOW : KVM_INPUT_CONSOLE));
        ++retired;
    }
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
    lib_test_assert(origin.identity);
    lib_test_assert(origin.source == (target == KVM_SESSION_WINDOW ? KVM_INPUT_WINDOW : KVM_INPUT_CONSOLE));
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
    kvm_frame_publication publication = {
        .sequence = frame->sequence, .graphics = graphics, .console_current = !graphics
    };
    lib_test_assert(kvm_session_publish_frame(kvm, publication) == LIB_STATUS_OK);
    barrier(kvm, *kvm_session_get_selection(kvm));
}

int main(void)
{
    kvm_session_options options = { .delivery = { .input_sink = receive, .failure_sink = failure } };
    kvm_session *kvm;
    console_broker *broker;
    kvm_publisher text, graphics;
    lib_bool handled;
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &ack) == LIB_STATUS_OK);
    lib_test_window_console(LIB_TRUE);
    lib_test_assert(kvm_session_create(&options, &kvm) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(kvm) == KVM_SESSION_CONSOLE);
    lib_test_assert(kvm_publisher_initialize(&text) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_bind_publisher(kvm, &text) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_console(kvm) == LIB_STATUS_OK);
    lib_test_assert(console_broker_create(kvm_session_console(kvm), LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_OK);
    publish(kvm, &text, LIB_FALSE);
    kvm_input_event select = { .type = KVM_EVENT_HOTKEY, .origin = origin,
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
    lib_test_window_locate();
    lib_test_assert(origin.identity != select.origin.identity);
    lib_test_assert(lib_test_window_double_clicks());
    kvm_window_viewport viewport;
    lib_test_assert(!kvm_session_take_viewport(kvm, origin.identity, &viewport));
    kvm_input_event fullscreen = { .type = KVM_EVENT_HOTKEY, .origin = origin,
        .data.hotkey.identifier = KVM_TOGGLE_FULLSCREEN };
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(lib_test_window_captured() && lib_test_window_popup());
    lib_test_assert(!kvm_session_take_viewport(kvm, select.origin.identity, &viewport));
    lib_test_assert(kvm_session_take_viewport(kvm, origin.identity, &viewport));
    lib_test_assert(viewport.width && viewport.height && viewport.revision);
    lib_test_assert(!kvm_session_take_viewport(kvm, origin.identity, &viewport));
    lib_u32 revision = viewport.revision;
    lib_test_assert(kvm_session_set_frozen(kvm, LIB_TRUE) == LIB_STATUS_OK);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(!kvm_session_take_viewport(kvm, origin.identity, &viewport));
    lib_test_assert(kvm_session_set_frozen(kvm, LIB_FALSE) == LIB_STATUS_OK);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(kvm_session_take_viewport(kvm, origin.identity, &viewport) && viewport.revision > revision);
    lib_test_window_middle_click();
    lib_test_assert(kvm_session_release_window_mouse(kvm) == LIB_STATUS_OK);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(lib_test_window_released() && middle);
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(!lib_test_window_popup());
    lib_test_assert(!kvm_session_take_viewport(kvm, origin.identity, &viewport));
    lib_test_window_close();
    lib_test_assert(kvm_session_destroy(kvm) == LIB_STATUS_OK);
    lib_test_assert(!lib_test_window_alive() && closed == 1 && retired == 2);

    options.display = KVM_SESSION_WINDOW;
    options.full_screen = LIB_TRUE;
    lib_test_assert(kvm_session_create(&options, &kvm) == LIB_STATUS_OK);
    lib_test_assert(*kvm_session_get_selection(kvm) == KVM_SESSION_WINDOW);
    lib_test_assert(kvm_session_bind_publisher(kvm, &graphics) == LIB_STATUS_OK);
    lib_test_assert(kvm_session_create_window(kvm, "Fullscreen KVM", LIB_FALSE) == LIB_STATUS_OK);
    publish(kvm, &graphics, LIB_TRUE);
    lib_test_window_locate();
    lib_test_assert(lib_test_window_captured() && origin.identity != fullscreen.origin.identity);
    lib_test_assert(lib_test_window_popup());
    fullscreen.origin = origin;
    lib_test_assert(kvm_session_handle_hotkey(kvm, &fullscreen, &handled) == LIB_STATUS_OK && handled);
    barrier(kvm, KVM_SESSION_WINDOW);
    lib_test_assert(!lib_test_window_popup());
    lib_test_assert(kvm_session_destroy(kvm) == LIB_STATUS_OK && retired == 3);
    kvm_publisher_dispose(&graphics);
    base_sync_event_destroy(ack);
    lib_test_window_console(LIB_FALSE);
    return 0;
}
