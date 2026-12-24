#ifndef KVM_WINDOW_LAYOUT_H
#define KVM_WINDOW_LAYOUT_H

#include "kvm/window/geometry.h"

typedef struct kvm_window_state kvm_window_state;

typedef struct kvm_window_layout {
    lib_u32 client_surface_width;
    lib_u32 client_surface_height;
    lib_bool correcting_aspect;
    lib_window_snap snap;
} kvm_window_layout;

#define KVM_WINDOW_DEFAULT_WIDTH 680
#define KVM_WINDOW_DEFAULT_HEIGHT 560

lib_bool kvm_window_constrains_sizing(const kvm_window_state *state);
void kvm_window_size_changed(kvm_window_state *state);
void kvm_window_end_move(void *opaque, lib_bool sizing);
lib_bool kvm_window_zoom(void *opaque, lib_bool natural);
void kvm_window_resize_client(kvm_window_state *state, lib_bool automatic);
lib_status kvm_window_enforce_aspect(kvm_window_state *state, lib_u32 width,
    lib_u32 height, lib_window_snap previous);

#endif
