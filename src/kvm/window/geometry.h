#ifndef KVM_WINDOW_GEOMETRY_H
#define KVM_WINDOW_GEOMETRY_H
#include "kvm/base/window_frame_interface.h"
#include "lib/window/window_interface.h"

void kvm_window_constrain_sizing(lib_window_rect *outer, lib_window_edge edge,
    lib_i32 frame_width, lib_i32 frame_height, lib_u32 source_width, lib_u32 source_height);
void kvm_window_map_dirty_rect(const lib_window_rect *source, const lib_window_rect *display,
    lib_u32 source_width, lib_u32 source_height, lib_window_rect *out_target);
lib_bool kvm_window_fit_outer_rect(const lib_window_rect *work_area, lib_i32 desired_width, lib_i32 desired_height,
    lib_window_rect *out_fitted);
lib_bool kvm_window_fit_client_size(const lib_window_rect *work_area, lib_i32 decoration_width,
    lib_i32 decoration_height, lib_i32 desired_width, lib_i32 desired_height, lib_i32 *out_width, lib_i32 *out_height);
/* Fit within bounds with upward pixel rounding; refitting the result is stable. */
lib_bool kvm_window_fit_aspect_size(lib_i32 available_width, lib_i32 available_height, lib_u32 source_width,
    lib_u32 source_height, lib_i32 *out_width, lib_i32 *out_height);
/* Frame is a validated immutable publication, as for the private renderer. */
lib_u32 kvm_window_cursor_rects(const kvm_types_window_frame *frame, const lib_window_rect *display,
    lib_window_rect out_cursors[2]);
/* Bounding damage only; never paint this rectangle as a split cursor. */
lib_bool kvm_window_cursor_rect(const kvm_types_window_frame *frame, const lib_window_rect *display,
    lib_window_rect *out_cursor);
#endif
