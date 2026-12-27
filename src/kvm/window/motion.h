#ifndef KVM_WINDOW_MOTION_H
#define KVM_WINDOW_MOTION_H
#include "lib/types/scalar_interface.h"
typedef struct kvm_window_motion {
    lib_i32 x, y;
    lib_bool valid;
    lib_i64 remainder_x, remainder_y;
    lib_i32 client_width, client_height;
    lib_u32 content_width, content_height;
} kvm_window_motion;
struct kvm_window_state;
void kvm_window_reset_motion(struct kvm_window_state *state);
lib_bool kvm_window_motion_move(struct kvm_window_state *state, lib_bool absolute,
    lib_i32 x, lib_i32 y, lib_i32 client_width, lib_i32 client_height,
    lib_u32 content_width, lib_u32 content_height, lib_i32 *out_dx, lib_i32 *out_dy);
#endif
