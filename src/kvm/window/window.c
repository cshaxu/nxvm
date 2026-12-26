#include "lib/types/memory_interface.h"
#include "kvm/window/window.h"
#include "lib/base/text_interface.h"

static lib_status kvm_window_component_stop(kvm_base_component *base)
{ return lib_window_join(((kvm_window *)base)->worker.window); }

static void kvm_window_component_dispose(kvm_base_component *base)
{
    kvm_window *window = (kvm_window *)base;
    kvm_base_component_mailboxes_destroy(&window->base.mailboxes);
    lib_release(window);
}

/* Copy size includes the terminator. Zero means an invalid title. */
static lib_size kvm_window_title_bytes(const char *title)
{
    if (title == LIB_NULL) return 0u;
    const char *end = lib_memory_find(title, '\0', KVM_WINDOW_TITLE_CAPACITY);
    if (!end) return 0u;
    lib_size length = (lib_size)(end - title);
    return lib_base_text_utf8_valid_bytes(title, length) ? length + 1u : 0u;
}

static lib_status kvm_window_command(kvm_window *window, lib_u32 kind, lib_u8 value)
{
    const kvm_base_component_control control = { .kind = kind, .payload = { value } };
    return kvm_base_component_enqueue_control((kvm_base_component *)window, &control);
}

lib_status kvm_window_create(const kvm_window_options *options,
    const kvm_base_component_delivery *delivery, const char *initial_title, lib_bool initial_frozen, kvm_window **out_window)
{
    kvm_window *window;
    lib_status status;

    if (out_window == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_window = LIB_NULL;
    lib_size bytes = kvm_window_title_bytes(initial_title);
    if (!options || !bytes || (options->content_policy != KVM_TYPES_WINDOW_CONTENT_SCALE &&
            options->content_policy != KVM_TYPES_WINDOW_CONTENT_ADAPTIVE) ||
        !delivery || !delivery->input_sink || !delivery->failure_sink)
        return LIB_STATUS_INVALID_ARGUMENT;
    window = lib_allocate_zero(1u, sizeof(*window));
    if (window == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_memory_copy(window->initial_title, initial_title, bytes);
    window->worker.mode.frozen = initial_frozen != LIB_FALSE;
    window->worker.mode.fullscreen = options->full_screen != LIB_FALSE;
    window->keep_mouse_capture_on_unfocus = options->keep_mouse_capture_on_unfocus;
    window->content_policy = options->content_policy;
    status = kvm_base_component_initialize(&window->base, &options->component, delivery, KVM_TYPES_INPUT_WINDOW,
        kvm_window_component_stop, kvm_window_component_dispose);
    if (status == LIB_STATUS_OK) status = kvm_window_start(window);
    if (status != LIB_STATUS_OK) {
        kvm_window_component_dispose(&window->base);
        return status;
    }
    *out_window = window;
    return LIB_STATUS_OK;
}

lib_status kvm_window_publish_frame(kvm_window *window, kvm_base_frame_exchange *frames)
{
    return kvm_base_component_publish_frame((kvm_base_component *)window, frames);
}

lib_status kvm_window_destroy(kvm_window *window)
{
    return kvm_base_component_destroy((kvm_base_component *)window);
}

lib_status kvm_window_set_title(kvm_window *window, const char *title)
{
    lib_size bytes = kvm_window_title_bytes(title);
    if (!bytes) return LIB_STATUS_INVALID_ARGUMENT;
    kvm_base_component_control control = { .kind = KVM_WINDOW_CONTROL_SET_TITLE };
    lib_memory_copy(control.payload, title, bytes);
    return kvm_base_component_enqueue_control((kvm_base_component *)window, &control);
}

lib_status kvm_window_set_frozen(kvm_window *window, lib_bool frozen)
{
    return kvm_window_command(window, KVM_WINDOW_CONTROL_SET_FROZEN, frozen != 0);
}

lib_status kvm_window_release_mouse(kvm_window *window)
{
    return kvm_window_command(window, KVM_WINDOW_CONTROL_RELEASE_MOUSE, 0u);
}

lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source_identity,
    kvm_types_window_viewport *out_viewport)
{
    if (!window || !out_viewport || window->base.origin.identity != source_identity)
        return LIB_FALSE;
    lib_base_sync_mutex_lock(window->base.mailboxes.control_lock);
    lib_bool pending = window->viewport_pending;
    if (pending) {
        *out_viewport = window->viewport;
        window->viewport_pending = LIB_FALSE;
    }
    lib_base_sync_mutex_unlock(window->base.mailboxes.control_lock);
    return pending;
}

lib_u64 kvm_window_source_identity(const kvm_window *window)
{
    return window->base.origin.identity;
}

lib_status kvm_window_set_fullscreen(kvm_window *window, lib_bool fullscreen)
{
    return kvm_window_command(window, KVM_WINDOW_CONTROL_SET_FULLSCREEN, fullscreen != 0);
}

lib_status kvm_window_request_ack(kvm_window *window)
{
    return kvm_base_component_request_ack((kvm_base_component *)window);
}
