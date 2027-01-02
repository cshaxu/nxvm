#include "kvm/window/window.h"
#include "probe_interface.h"
#include "lib/types/test_interface.h"

/* Drive the real leaf and mailbox synchronously without a desktop. */
kvm_window_test_probe_state kvm_window_test_probe;
static kvm_window *kvm_window_test_active;

static lib_status kvm_window_test_notify(void *context)
{
    kvm_window *window = context;
    if (window->base.mailboxes.closed) return LIB_STATUS_OK;
    kvm_base_component_control control;
    if (!kvm_base_component_take_control(&window->base, &control)) {
        ++kvm_window_test_probe.frames;
    } else if (control.kind == KVM_WINDOW_CONTROL_SET_FROZEN) {
        if (control.payload[0]) ++kvm_window_test_probe.freezes;
        else ++kvm_window_test_probe.unfreezes;
    } else if (control.kind == KVM_WINDOW_CONTROL_SET_FULLSCREEN) {
        ++kvm_window_test_probe.toggles;
        kvm_window_test_probe.fullscreen = control.payload[0];
    }
    return LIB_STATUS_OK;
}

static lib_status kvm_window_test_join(kvm_base_component *component)
{
    lib_test_assert(component == &kvm_window_test_active->base);
    if (kvm_window_test_probe.emit_on_start) kvm_base_component_retire(component, LIB_STATUS_OK);
    kvm_window_test_active = LIB_NULL;
    ++kvm_window_test_probe.joined;
    return kvm_window_test_probe.join_status;
}

lib_status kvm_window_start(kvm_window *window)
{
    lib_test_assert(!kvm_window_test_active);
    window->base.join_worker = kvm_window_test_join;
    kvm_window_test_probe.identity = kvm_window_source_identity(window);
    kvm_window_test_probe.fullscreen = window->worker.mode.fullscreen;
    kvm_window_test_probe.initial_frozen = window->worker.mode.frozen;
    kvm_window_test_probe.keep_mouse_capture_on_unfocus = window->keep_mouse_capture_on_unfocus;
    kvm_window_test_probe.content_policy = window->content_policy;
    kvm_window_test_probe.key = window->base.hotkey_matcher.registry.entries[0].key;
    kvm_window_test_probe.delivery = window->base.delivery;
    if (kvm_window_test_probe.emit_on_start) {
        kvm_types_input_event input = { .type = KVM_TYPES_EVENT_KEY, .origin = window->base.origin };
        lib_test_assert(window->base.delivery.input_sink(window->base.delivery.input_context, &input));
    }
    if (kvm_window_test_probe.start_status) return kvm_window_test_probe.start_status;
    kvm_window_test_active = window;
    kvm_window_test_viewport((kvm_types_window_viewport){ .revision = 5u });
    return kvm_base_component_mailboxes_select_notify(&window->base.mailboxes,
        kvm_window_test_notify, window);
}

void kvm_window_test_block(lib_bool blocked)
{
    kvm_window_test_active->base.mailboxes.closed = blocked;
}

void kvm_window_test_close_queue(void)
{
    kvm_base_component_mailboxes_close(&kvm_window_test_active->base.mailboxes);
}

void kvm_window_test_fill_queue(void)
{
    kvm_base_component_control control = { .kind = KVM_BASE_COMPONENT_CONTROL_REQUEST_ACK };
    for (lib_u32 i = 0; i < KVM_BASE_COMPONENT_CONTROL_CAPACITY; ++i)
        lib_test_assert(kvm_base_component_mailboxes_enqueue_control(
            &kvm_window_test_active->base.mailboxes, &control) == LIB_STATUS_OK);
}

void kvm_window_test_viewport(kvm_types_window_viewport viewport)
{
    kvm_window_test_active->viewport = viewport;
    kvm_window_test_active->viewport_pending = LIB_TRUE;
}
