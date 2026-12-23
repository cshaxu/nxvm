#ifndef KVM_WINDOW_LAYOUT_H
#define KVM_WINDOW_LAYOUT_H

#include "kvm/window/geometry.h"

typedef struct kvm_window_state kvm_window_state;

typedef enum kvm_window_snap {
    KVM_WINDOW_SNAP_NONE,
    KVM_WINDOW_SNAP_TOP,
    KVM_WINDOW_SNAP_SIDE
} kvm_window_snap;

typedef struct kvm_window_layout {
    lib_u32 client_surface_width;
    lib_u32 client_surface_height;
    lib_bool correcting_aspect;
    kvm_window_snap snap;
} kvm_window_layout;

typedef struct kvm_window_metrics {
    lib_i32 client_width, client_height;
    lib_u32 width, height;
    lib_bool sizing;
} kvm_window_metrics;

#define KVM_WINDOW_DEFAULT_WIDTH 680
#define KVM_WINDOW_DEFAULT_HEIGHT 560

lib_bool kvm_window_constrains_sizing(const kvm_window_state *state);
void kvm_window_size_changed(kvm_window_state *state);
void kvm_window_end_move(kvm_window_state *state, lib_bool sizing);
lib_bool kvm_window_zoom(kvm_window_state *state, lib_bool natural);
void kvm_window_resize_client(kvm_window_state *state, lib_bool automatic);
lib_status kvm_window_enforce_aspect(kvm_window_state *state, lib_u32 width,
    lib_u32 height, kvm_window_snap previous);

kvm_window_metrics kvm_window_platform_metrics(const kvm_window_state *state);
void kvm_window_platform_measure(kvm_window_state *state);
lib_bool kvm_window_platform_snap(kvm_window_state *state, kvm_window_snap *snap);
void kvm_window_platform_restore(kvm_window_state *state);
lib_bool kvm_window_platform_bounds(kvm_window_state *state, kvm_window_rect *client,
    lib_i32 *border_width, lib_i32 *border_height);
lib_bool kvm_window_platform_work_area(kvm_window_state *state, kvm_window_rect *work);
lib_status kvm_window_platform_place(kvm_window_state *state, lib_i32 width,
    lib_i32 height, const kvm_window_rect *origin);
lib_bool kvm_window_platform_border(kvm_window_state *state, lib_i32 width, lib_i32 height,
    lib_i32 *dw, lib_i32 *dh);

#endif
