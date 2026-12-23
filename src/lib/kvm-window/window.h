#ifndef KVM_WINDOW_H
#define KVM_WINDOW_H

#include "lib/kvm-window/window_interface.h"
#include "lib/kvm-base/worker_interface.h"

/* Ordinary control kinds are private to this consumer. STOP remains the
 * shared transport marker; the FIFO does not interpret these payloads. */
enum {
    KVM_WINDOW_CONTROL_SET_TITLE = 1u,
    KVM_WINDOW_CONTROL_SET_FROZEN,
    KVM_WINDOW_CONTROL_RELEASE_MOUSE,
    KVM_WINDOW_CONTROL_SET_FULLSCREEN,
    KVM_WINDOW_CONTROL_REQUEST_ACK
};

_Static_assert(KVM_WINDOW_TITLE_CAPACITY <= KVM_COMPONENT_CONTROL_PAYLOAD_CAPACITY,
    "Window title must fit the copied control payload");

typedef struct kvm_window_mode {
    lib_bool fullscreen;
    lib_bool frozen;
} kvm_window_mode;

/* A manual release lasts until the next transition into active fullscreen. */
static inline lib_bool kvm_window_should_capture(kvm_window_mode before, kvm_window_mode after)
{
    return after.fullscreen && !after.frozen && (!before.fullscreen || before.frozen);
}

struct kvm_window {
    kvm_component base;
    char initial_title[KVM_WINDOW_TITLE_CAPACITY];
    lib_bool initial_frozen;
    lib_bool keep_mouse_capture_on_unfocus;
    kvm_window_content_policy content_policy;
    void *worker_state;
};

static inline lib_bool kvm_window_adaptive(const kvm_window *window, kvm_window_mode mode)
{
    return mode.fullscreen || window->content_policy == KVM_WINDOW_CONTENT_ADAPTIVE;
}

static inline lib_bool kvm_window_keep_capture_on_unfocus(const kvm_window *window, kvm_window_mode mode)
{
    return mode.fullscreen || window->keep_mouse_capture_on_unfocus;
}

lib_status kvm_window_worker_start(kvm_window *window);
lib_status kvm_window_worker_join(kvm_window *window);

#endif
