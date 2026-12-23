#ifndef KVM_WINDOW_PRESENTATION_H
#define KVM_WINDOW_PRESENTATION_H

#include "kvm/window/worker.h"

typedef struct kvm_window_paint {
    kvm_window_rect display;
    kvm_window_rect cursor[2];
    lib_u32 count;
} kvm_window_paint;

/* Also supplies input bounds when no frame can be painted yet. */
lib_bool kvm_window_display_rect(const kvm_window_state *state, kvm_window_rect *display);
lib_bool kvm_window_display_cursor(const kvm_window_state *state, kvm_window_rect *cursor);
void kvm_window_advance_cursor_blink(kvm_window_state *state);
lib_bool kvm_window_prepare_paint(const kvm_window_state *state, kvm_window_paint *paint);
lib_bool kvm_window_present(kvm_window_state *state, const kvm_window_frame *incoming,
    const kvm_window_frame *displayed);

lib_bool kvm_window_platform_origin(const kvm_window_state *state, kvm_window_rect *display);
lib_bool kvm_window_platform_surface(kvm_window_state *state, lib_u32 width, lib_u32 height,
    lib_bool *resized);
lib_u32 *kvm_window_platform_pixels(kvm_window_state *state, lib_u32 width, lib_u32 height,
    lib_bool **valid);

#endif
