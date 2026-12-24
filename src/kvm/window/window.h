#ifndef KVM_WINDOW_H
#define KVM_WINDOW_H

#include "kvm/window/window_interface.h"
#include "kvm/base/worker_interface.h"
#include "kvm/window/layout.h"
#include "kvm/window/motion.h"
#include "kvm/base/input_interface.h"

/* Leaf controls share the FIFO with the Base ACK. */
enum {
    KVM_WINDOW_CONTROL_SET_TITLE = 1u,
    KVM_WINDOW_CONTROL_SET_FROZEN,
    KVM_WINDOW_CONTROL_RELEASE_MOUSE,
    KVM_WINDOW_CONTROL_SET_FULLSCREEN
};

_Static_assert(KVM_WINDOW_TITLE_CAPACITY <= LIB_WINDOW_TITLE_CAPACITY &&
    KVM_WINDOW_TITLE_CAPACITY <= KVM_BASE_COMPONENT_CONTROL_PAYLOAD_CAPACITY,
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

/* Only the native window thread mutates the worker state. */
typedef struct kvm_window_state {
    kvm_window *component;
    lib_window *window;
    kvm_window_layout layout;
    lib_u32 scale_pixels;
    lib_u32 scale_source;
    lib_base_keyboard_decoder keyboard_normalizer;
    kvm_window_motion motion;
    lib_u32 mouse_buttons;
    lib_i64 pending_mouse_dx;
    lib_i64 pending_mouse_dy;
    lib_bool mouse_delivery_posted;
    const kvm_types_window_frame *frame;
    kvm_window_mode mode;
    lib_bool cursor_blink_visible;
    lib_u32 cursor_blink_due;
} kvm_window_state;

struct kvm_window {
    kvm_base_component base;
    char initial_title[KVM_WINDOW_TITLE_CAPACITY];
    lib_bool initial_frozen;
    lib_bool keep_mouse_capture_on_unfocus;
    kvm_types_window_content_policy content_policy;
    /* Protected by control_lock. Never notify while holding it. */
    kvm_types_window_viewport viewport;
    lib_bool viewport_pending;
    kvm_window_state worker;
};

static inline lib_bool kvm_window_adaptive(const kvm_window *window, kvm_window_mode mode)
{
    return mode.fullscreen || window->content_policy == KVM_TYPES_WINDOW_CONTENT_ADAPTIVE;
}

static inline lib_bool kvm_window_keep_capture_on_unfocus(const kvm_window *window, kvm_window_mode mode)
{
    return mode.fullscreen || window->keep_mouse_capture_on_unfocus;
}

lib_status kvm_window_start(kvm_window *window);

#endif
