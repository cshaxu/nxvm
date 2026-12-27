#ifndef KVM_WINDOW_PRESENTATION_H
#define KVM_WINDOW_PRESENTATION_H

#include "kvm/window/worker.h"

/* Also supplies input bounds when no frame can be painted yet. */
lib_bool kvm_window_display_rect(const kvm_window_state *state, lib_window_rect *out_display);
lib_bool kvm_window_display_cursor(const kvm_window_state *state, lib_window_rect *out_cursor);
void kvm_window_advance_cursor_blink(kvm_window_state *state);
lib_bool kvm_window_prepare_paint(void *opaque, lib_window_paint *out_paint);
lib_bool kvm_window_present(kvm_window_state *state, const kvm_types_window_frame *incoming,
    const kvm_types_window_frame *displayed);

#endif
