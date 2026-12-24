#ifndef KVM_TYPES_EVENT_INTERFACE_H
#define KVM_TYPES_EVENT_INTERFACE_H

#include "lib/types/input_interface.h"

#define KVM_TYPES_TOGGLE_INTERFACE "toggle-interface"
#define KVM_TYPES_TOGGLE_FULLSCREEN "toggle-fullscreen"
#define KVM_TYPES_RELEASE_MOUSE "release-window-mouse"

/* Product-neutral input emitted by the presentation library. Keys and PC
 * set-1 scan identities follow types/input_interface.h, not native OS encodings.
 * A character without a physical key has key == 0. See lib_key_event. */
typedef enum kvm_types_event_type {
    KVM_TYPES_EVENT_KEY,
    KVM_TYPES_EVENT_MOUSE,
    KVM_TYPES_EVENT_HOTKEY,
    KVM_TYPES_EVENT_WINDOW_CLOSE,
    /* This source can no longer observe balanced host releases. It carries no
     * guest input; the receiving session releases only keys it recorded from
     * this source. */
    KVM_TYPES_EVENT_INPUT_RESET,
    /* A raw component is permanently retiring. This is its final asynchronous
     * lifetime fact; the application clears pressed state by origin.identity. */
    KVM_TYPES_EVENT_SOURCE_RETIRED,
    KVM_TYPES_EVENT_ACK,
    KVM_TYPES_EVENT_WINDOW_VIEWPORT_CHANGED
} kvm_types_event_type;

typedef enum kvm_types_input_source {
    KVM_TYPES_INPUT_SYNTHETIC = 0,
    KVM_TYPES_INPUT_CONSOLE,
    KVM_TYPES_INPUT_WINDOW
} kvm_types_input_source;

/* Zero denotes product input. A leaf identity is monotonic and nonzero. */
typedef struct kvm_types_input_origin {
    lib_u64 identity;
    kvm_types_input_source source;
} kvm_types_input_origin;

typedef enum kvm_types_session_selection {
    KVM_TYPES_SESSION_CONSOLE,
    KVM_TYPES_SESSION_WINDOW
} kvm_types_session_selection;

/* Shared values for the Window control and change notification contract.
 * No native handles or snapshot payloads travel in the event queue. */
typedef enum kvm_types_window_content_policy {
    KVM_TYPES_WINDOW_CONTENT_SCALE = 0,
    KVM_TYPES_WINDOW_CONTENT_ADAPTIVE
} kvm_types_window_content_policy;

typedef struct kvm_types_window_viewport {
    lib_u32 width, height;
    lib_u32 dpi; /* Coordinate DPI, zero if unavailable. Never scale twice. */
    lib_u64 revision; /* Monotonic within this Window lifetime. */
} kvm_types_window_viewport;

#define KVM_TYPES_HOTKEY_IDENTIFIER_CAPACITY 64u

typedef struct kvm_types_input_event {
    kvm_types_input_origin origin;
    kvm_types_event_type type;
    union {
        struct {
            lib_status status;
        } ack;
        lib_key_event key;
        struct {
            lib_i32 delta_x;
            lib_i32 delta_y;
            lib_i32 absolute_x;
            lib_i32 absolute_y;
            /* 120 units per detent, positive right/up. */
            lib_i32 wheel_x;
            lib_i32 wheel_y;
            lib_u32 buttons;
            lib_bool relative;
            /* Relative motion may also carry zero-based buffer cells in
             * absolute_x/y. Synthetic releases have no cell, even at (0,0). */
            lib_bool cell_valid;
            lib_bool double_click; /* Second press only. buttons is the full held mask. */
        } mouse;
        struct {
            lib_u8 identifier[KVM_TYPES_HOTKEY_IDENTIFIER_CAPACITY];
        } hotkey;
    } data;
} kvm_types_input_event;

typedef lib_bool (*kvm_types_input_sink)(void *context, const kvm_types_input_event *event);

#endif
