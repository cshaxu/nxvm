#ifndef KVM_WINDOW_RENDER_H
#define KVM_WINDOW_RENDER_H
#include "kvm/window/geometry.h"
/* Private helpers consume a validated, immutable published frame. Validation
 * belongs to the publication boundary, not each repaint of the held frame. */
lib_bool kvm_window_frame_size(const kvm_types_window_frame *frame, lib_u32 *out_width, lib_u32 *out_height);

lib_bool kvm_window_same_text_image(const kvm_types_text_frame *a, const kvm_types_text_frame *b);

/* The caller supplies a live surface matching the checked frame size.
 * False means unchanged pixels if valid, otherwise a native raster failure. */
lib_bool kvm_window_render_frame(const kvm_types_window_frame *frame, lib_u32 *pixels,
    lib_u32 width, lib_u32 height, lib_bool *valid,
    lib_window *window, lib_window_rect *out_changed);
#endif
