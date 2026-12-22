#ifndef KVM_WINDOW_INTERFACE_H
#define KVM_WINDOW_INTERFACE_H

#include "lib/kvm-base/component_interface.h"
#include "lib/kvm-base/event_interface.h"
#include "lib/kvm-base/frame_exchange_interface.h"
#include "lib/kvm-window/frame_interface.h"

#define KVM_WINDOW_TITLE_CAPACITY 128u

typedef struct kvm_window kvm_window;

/* Policy changes share the control FIFO. Fixed is the default. Adaptive
 * preserves native client bounds across frame changes. */
lib_status kvm_window_set_content_policy(kvm_window *window,
    kvm_window_content_policy policy);
/* Single consumer on the owner thread. On WINDOW_VIEWPORT_CHANGED, pass
 * the event's source_identity. Take consumes the latest settled size once.
 * Drag and minimize defer new reports but preserve pending bounds.
 * Freeze and fixed policy withdraw them. A stale source consumes nothing. */
lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source_identity,
    kvm_window_viewport *out_viewport);

typedef struct kvm_window_options {
    kvm_component_options component;
    /* NUL-terminated UTF-8, capacity in bytes including NUL. Malformed or
     * oversized titles return INVALID_ARGUMENT before creation/enqueue.
     * Copied during creation. The application owns both initial product
     * identity and later title changes; kvm-window never supplies one. */
    const char *initial_title;
    /* Frozen forbids capture and host cursor blink. It does not own a capture;
     * an unfrozen Window still waits for a client-area click to acquire one. */
    lib_bool initial_frozen;
    /* Zero releases on focus loss. Retention never overrides native capture loss. */
    lib_bool keep_mouse_capture_on_unfocus;
} kvm_window_options;

/* Capture is exclusive: a conflicting input owner or denied host activation
 * leaves the Window uncaptured, without taking another owner's input binding.
 * Lib coordinates its Window instances; ordinary callers need no native
 * input registration. Capture/release I/O failures use the component failure sink.
 * On failure *out_window remains NULL. A live worker that cannot be joined is
 * an internal fatal failure: the process exits without returning a half object. */
lib_status kvm_window_create(kvm_window **out_window,
    const kvm_window_options *options);
/* Notify after committing a validated Window frame. Use a four-slot exchange
 * of kvm_window_frame_storage slots. Its payload pointers remain slot-owned and
 * immutable until retirement. The exchange is fixed for this Window lifetime
 * and outlives the destroy call, including a cleanup-error return.
 * Notification never copies a frame or creates another pending owner. */
lib_status kvm_window_publish_frame(kvm_window *window, kvm_frame_exchange *frames);
/* Same checked destruction contract as kvm_component_destroy. */
lib_status kvm_window_destroy(kvm_window *window);
/* Same UTF-8/capacity contract as initial_title; accepted native failures
 * report through the existing component failure sink. */
lib_status kvm_window_set_title(kvm_window *window, const char *title);
/* Freeze atomically prevents future capture, stops the Window-local cursor
 * blink, and releases any current capture in FIFO order. */
lib_status kvm_window_freeze(kvm_window *window);
/* Unfreeze permits a later client-area click to capture. It never captures
 * the mouse itself and resumes the Window-local cursor blink. The actual
 * frozen-to-unfrozen transition requests activation once; repeated unfreeze
 * does not request focus again. Activation remains subject to host policy. */
lib_status kvm_window_unfreeze(kvm_window *window);
lib_status kvm_window_release_mouse(kvm_window *window);
/* Enqueue a FIFO acknowledgement. After prior controls and consumption of
 * the latest pending frame, the input sink receives KVM_EVENT_WINDOW_ACK.
 * This does not wait for paint. Frames may coalesce. Match requests in
 * order and stop waiting on failure or retirement. */
lib_status kvm_window_request_ack(kvm_window *window);

#endif
