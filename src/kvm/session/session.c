#include "kvm/session/session_interface.h"
#include "kvm/base/publisher_interface.h"
#include "kvm/console/console_interface.h"
#include "kvm/window/window_interface.h"
#include "lib/types/memory_interface.h"

struct kvm_session {
    kvm_window *window;
    kvm_console *console;
    kvm_session_options options;
    kvm_base_publisher *publisher;
    lib_u32 window_delivered_frame_sequence;
    lib_u32 console_delivered_frame_sequence;
};

lib_status kvm_session_create(const kvm_session_options *options, kvm_session **out_kvm)
{
    kvm_session *kvm = lib_allocate_zero(1u, sizeof(*kvm));
    *out_kvm = kvm;
    if (!kvm) return LIB_STATUS_NO_MEMORY;
    kvm->options = *options;
    return LIB_STATUS_OK;
}

lib_status kvm_session_create_window(kvm_session *kvm, const char *title, lib_bool frozen)
{
    if (kvm->window != LIB_NULL) return LIB_STATUS_OK;
    lib_status status = kvm_window_create(&kvm->options.window, &kvm->options.delivery,
        title, frozen, &kvm->window);
    if (status != LIB_STATUS_OK) return status;
    return kvm->options.full_screen ? kvm_window_set_fullscreen(kvm->window, LIB_TRUE) : LIB_STATUS_OK;
}

lib_status kvm_session_create_console(kvm_session *kvm)
{
    if (kvm->console != LIB_NULL) return LIB_STATUS_OK;
    return kvm_console_create(&kvm->options.console, &kvm->options.delivery, &kvm->console);
}

const kvm_types_session_selection *kvm_session_get_selection(const kvm_session *kvm)
{
    return &kvm->options.display;
}

lib_status kvm_session_handle_hotkey(kvm_session *kvm,
    const kvm_types_input_event *event, lib_bool *out_handled)
{
    kvm_session_action action = kvm_session_classify_hotkey(event->data.hotkey.identifier);
    *out_handled = action != KVM_SESSION_ACTION_UNHANDLED;
    switch (action) {
    case KVM_SESSION_ACTION_INTERFACE:
        kvm->options.display = kvm->options.display == KVM_TYPES_SESSION_CONSOLE ?
            KVM_TYPES_SESSION_WINDOW : KVM_TYPES_SESSION_CONSOLE;
        break;
    case KVM_SESSION_ACTION_FULLSCREEN:
        if (kvm->window && event->origin.identity == kvm_window_source_identity(kvm->window)) {
            lib_bool requested = !kvm->options.full_screen;
            lib_status status = kvm_window_set_fullscreen(kvm->window, requested);
            if (status != LIB_STATUS_OK) return status;
            kvm->options.full_screen = requested;
            /* A graphics-only Window must survive intervening text frames
             * until the user explicitly switches interfaces. */
            kvm->options.display = KVM_TYPES_SESSION_WINDOW;
        }
        break;
    case KVM_SESSION_ACTION_RELEASE_MOUSE:
        return kvm_session_release_window_mouse(kvm);
    case KVM_SESSION_ACTION_UNHANDLED:
        break;
    }
    return LIB_STATUS_OK;
}

lib_status kvm_session_destroy_window(kvm_session *kvm)
{
    lib_status status = kvm_window_destroy(kvm->window);
    kvm->window = LIB_NULL;
    kvm->window_delivered_frame_sequence = 0u;
    return status;
}

lib_status kvm_session_destroy_console(kvm_session *kvm)
{
    lib_status status = kvm_console_destroy(kvm->console);
    kvm->console = LIB_NULL;
    kvm->console_delivered_frame_sequence = 0u;
    return status;
}

lib_status kvm_session_destroy(kvm_session *kvm)
{
    if (!kvm) return LIB_STATUS_OK;
    lib_status window = kvm_session_destroy_window(kvm);
    lib_status console = kvm_session_destroy_console(kvm);
    lib_release(kvm);
    return window != LIB_STATUS_OK ? window : console;
}

lib_console *kvm_session_console(kvm_session *kvm)
{
    return kvm_console_get_console(kvm->console);
}

lib_status kvm_session_set_title(kvm_session *kvm, const char *title)
{
    return kvm->window ? kvm_window_set_title(kvm->window, title) : LIB_STATUS_OK;
}

lib_status kvm_session_set_frozen(kvm_session *kvm, lib_bool frozen)
{
    return kvm->window ? kvm_window_set_frozen(kvm->window, frozen) : LIB_STATUS_OK;
}

lib_status kvm_session_request_ack(kvm_session *kvm, kvm_types_session_selection target)
{
    if (target == KVM_TYPES_SESSION_WINDOW && kvm->window) return kvm_window_request_ack(kvm->window);
    if (target == KVM_TYPES_SESSION_CONSOLE && kvm->console) return kvm_console_request_ack(kvm->console);
    return LIB_STATUS_INVALID_STATE;
}

lib_status kvm_session_bind_publisher(kvm_session *kvm, kvm_base_publisher *publisher)
{
    if (kvm->window || kvm->console) return LIB_STATUS_INVALID_STATE;
    kvm->publisher = publisher;
    return LIB_STATUS_OK;
}

lib_status kvm_session_publish_frame(kvm_session *kvm, kvm_session_frame_publication frame)
{
    lib_status status;
    if (!kvm->publisher) return LIB_STATUS_INVALID_ARGUMENT;
    kvm_session_route route = kvm_session_route_for(kvm->options.display,
        KVM_SESSION_ACTIVE, LIB_TRUE, frame.graphics);
    if (frame.console_current && kvm->console) {
        lib_u32 sequence = kvm_base_publisher_console_sequence(kvm->publisher);
        if (sequence && kvm->console_delivered_frame_sequence != sequence) {
            status = kvm_console_publish_frame(kvm->console, kvm->publisher->console_frames);
            if (status != LIB_STATUS_OK) return status;
            kvm->console_delivered_frame_sequence = sequence;
        }
    }
    if (route.window_enabled && kvm->window &&
        kvm->window_delivered_frame_sequence != frame.sequence) {
        status = kvm_window_publish_frame(kvm->window, kvm->publisher->frames);
        if (status != LIB_STATUS_OK) return status;
        kvm->window_delivered_frame_sequence = frame.sequence;
    }
    return LIB_STATUS_OK;
}

lib_bool kvm_session_take_viewport(kvm_session *kvm, lib_u64 source_identity,
    kvm_types_window_viewport *out_viewport)
{
    return kvm_window_take_viewport(kvm->window, source_identity, out_viewport);
}

lib_status kvm_session_release_window_mouse(kvm_session *kvm)
{
    return kvm->window ? kvm_window_release_mouse(kvm->window) : LIB_STATUS_OK;
}
