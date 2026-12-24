#ifndef KVM_WINDOW_WORKER_H
#define KVM_WINDOW_WORKER_H

#include "kvm/window/window.h"
#include "lib/types/atomic_interface.h"

#define KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS 250u

static inline lib_bool kvm_window_running(const kvm_window_state *state)
{
    return state->component && lib_atomic_i32_load_explicit(&state->component->base.stopping,
        LIB_MEMORY_ORDER_ACQUIRE) == 0;
}

/* Frozen content still admits the registered hotkeys through the matcher. */
static inline lib_bool kvm_window_accepts_content(const kvm_window_state *state)
{
    return kvm_window_running(state) && !state->mode.frozen;
}

void kvm_window_initialize(kvm_window_state *state, kvm_window *component);
lib_status kvm_window_worker_prepare(void *opaque, lib_bool *out_activate);
extern const lib_window_callbacks kvm_window_events;
lib_base_keyboard_result kvm_window_key(void *opaque, const lib_base_keyboard_record *record);
lib_bool kvm_window_consume_mailboxes(kvm_window_state *state);
lib_bool kvm_window_emit_normalized(void *opaque, const kvm_types_input_event *event);
void kvm_window_request_close(kvm_window_state *state);
void kvm_window_report_viewport(kvm_window_state *state);
lib_bool kvm_window_reset_input(kvm_window_state *state);
void kvm_window_consume_frame(kvm_window_state *state);
void kvm_window_emit_mouse(kvm_window_state *state, lib_i32 dx, lib_i32 dy,
    lib_i32 wheel_x, lib_i32 wheel_y, lib_bool double_click);
void kvm_window_flush_mouse(kvm_window_state *state);
lib_bool kvm_window_queue_mouse(kvm_window_state *state, lib_i32 dx, lib_i32 dy);
void kvm_window_drop_capture(kvm_window_state *state);
void kvm_window_lose_focus(kvm_window_state *state);
void kvm_window_button(void *opaque, lib_bool captured,
    lib_u32 button, lib_bool pressed, lib_bool double_click);
void kvm_window_wheel(void *opaque, lib_bool captured, lib_i32 x, lib_i32 y);
lib_bool kvm_window_cursor_visible(const kvm_window_state *state);
void kvm_window_reset_blink(kvm_window_state *state);
lib_bool kvm_window_tick_cursor(kvm_window_state *state, lib_u32 now);

#endif
