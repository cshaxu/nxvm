#ifndef KVM_WINDOW_RENDER_H
#define KVM_WINDOW_RENDER_H
#include "kvm/window/geometry.h"
/* Private helpers consume a validated, immutable published frame. Validation
 * belongs to the publication boundary, not each repaint of the held frame. */
lib_bool kvm_window_frame_size(const kvm_window_frame *frame, lib_u32 *width, lib_u32 *height);

lib_bool kvm_window_same_text_image(const kvm_text_frame *a, const kvm_text_frame *b);

struct kvm_window_state;
#define KVM_WINDOW_MASK_WIDTH 512u
/* Clipped black ink on white, one fixed-width strip per raster request. */
const lib_u32 *kvm_window_platform_raster(struct kvm_window_state *state,
    const lib_u32 *scalars, const lib_u32 *edges, lib_u32 count, lib_u32 height);

/* The caller supplies a live surface matching the checked frame size.
 * False means unchanged pixels if valid, otherwise a native raster failure. */
lib_bool kvm_window_render_frame(const kvm_window_frame *frame, lib_u32 *pixels,
    lib_u32 width, lib_u32 height, lib_bool *valid,
    kvm_window_rect *changed, struct kvm_window_state *state);
#endif
