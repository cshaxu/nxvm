#include "kvm/session/session_interface.h"
#include "kvm/base/publisher_interface.h"
#include "kvm/console/console_interface.h"
#include "kvm/window/window_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"

struct kvm_session {
    kvm_window *window;
    kvm_console *console;
    kvm_session_options options;
    kvm_publisher *publisher;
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
    kvm_window_options options = { 0 };
    lib_status status;
    if (kvm->window != LIB_NULL) return LIB_STATUS_OK;
    options.component = kvm->options.window_input;
    options.initial_title = title;
    options.initial_frozen = frozen;
    options.keep_mouse_capture_on_unfocus = kvm->options.keep_mouse_capture_on_unfocus;
    options.content_policy = kvm->options.content_policy;
    status = kvm_window_create(&options, &kvm->window);
    if (status != LIB_STATUS_OK) return status;
    kvm->window_delivered_frame_sequence = 0u;
    return kvm->options.full_screen ? kvm_window_set_fullscreen(kvm->window, LIB_TRUE) : LIB_STATUS_OK;
}

lib_status kvm_session_create_console(kvm_session *kvm)
{
    if (kvm->console != LIB_NULL) return LIB_STATUS_OK;
    lib_status status = kvm_console_create(&kvm->options.console_input, &kvm->console);
    if (status == LIB_STATUS_OK) kvm->console_delivered_frame_sequence = 0u;
    return status;
}

const kvm_session_selection *kvm_session_get_selection(const kvm_session *kvm)
{
    return &kvm->options.display;
}

lib_status kvm_session_handle_hotkey(kvm_session *kvm,
    const kvm_input_event *event, lib_bool *out_handled)
{
    const char *id = (const char *)event->data.hotkey.identifier;
    *out_handled = LIB_TRUE;
    if (lib_text_compare(id, KVM_TOGGLE_INTERFACE) == 0) {
        kvm->options.display = kvm->options.display == KVM_SESSION_CONSOLE ?
            KVM_SESSION_WINDOW : KVM_SESSION_CONSOLE;
    } else if (lib_text_compare(id, KVM_TOGGLE_FULLSCREEN) == 0) {
        if (kvm->window && event->source_identity == kvm_window_source_identity(kvm->window)) {
            lib_bool requested = !kvm->options.full_screen;
            lib_status status = kvm_window_set_fullscreen(kvm->window, requested);
            if (status == LIB_STATUS_OK) kvm->options.full_screen = requested;
            return status;
        }
    } else if (lib_text_compare(id, KVM_RELEASE_MOUSE) == 0) {
        return kvm_session_release_window_mouse(kvm);
    } else {
        *out_handled = LIB_FALSE;
    }
    return LIB_STATUS_OK;
}

lib_status kvm_session_destroy_window(kvm_session *kvm)
{
    lib_status status = kvm_window_destroy(kvm->window);
    kvm->window = LIB_NULL;
    return status;
}

lib_status kvm_session_destroy_console(kvm_session *kvm)
{
    lib_status status = kvm_console_destroy(kvm->console);
    kvm->console = LIB_NULL;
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

lib_status kvm_session_request_ack(kvm_session *kvm, kvm_session_selection target)
{
    if (target == KVM_SESSION_WINDOW && kvm->window) return kvm_window_request_ack(kvm->window);
    if (target == KVM_SESSION_CONSOLE && kvm->console) return kvm_console_request_ack(kvm->console);
    return LIB_STATUS_INVALID_STATE;
}

lib_status kvm_session_bind_publisher(kvm_session *kvm, kvm_publisher *publisher)
{
    if (kvm->window || kvm->console) return LIB_STATUS_INVALID_STATE;
    kvm->publisher = publisher;
    return LIB_STATUS_OK;
}

lib_status kvm_session_publish_frame(kvm_session *kvm, lib_u32 sequence,
    lib_bool window, lib_bool console)
{
    lib_status status;
    if (!kvm->publisher) return LIB_STATUS_INVALID_ARGUMENT;
    if (console && kvm->console && kvm->console_delivered_frame_sequence != sequence) {
        status = kvm_console_publish_frame(kvm->console, kvm->publisher->console_frames);
        if (status != LIB_STATUS_OK) return status;
        kvm->console_delivered_frame_sequence = sequence;
    }
    if (window && kvm->window && kvm->window_delivered_frame_sequence != sequence) {
        status = kvm_window_publish_frame(kvm->window, kvm->publisher->frames);
        if (status != LIB_STATUS_OK) return status;
        kvm->window_delivered_frame_sequence = sequence;
    }
    return LIB_STATUS_OK;
}

lib_bool kvm_session_take_viewport(kvm_session *kvm, lib_u64 source_identity,
    kvm_window_viewport *out_viewport)
{
    return kvm_window_take_viewport(kvm->window, source_identity, out_viewport);
}

lib_status kvm_session_release_window_mouse(kvm_session *kvm)
{
    return kvm->window ? kvm_window_release_mouse(kvm->window) : LIB_STATUS_OK;
}
