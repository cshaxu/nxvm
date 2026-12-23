#ifndef KVM_WINDOW_WORKER_H
#define KVM_WINDOW_WORKER_H

#include "kvm/window/window.h"
#include "kvm/window/layout.h"
#include "kvm/window/motion.h"
#include "kvm/base/input_interface.h"
#include "lib/types/atomic_interface.h"

#define KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS 250u

/* First member of the native context, confined to its worker. */
typedef struct kvm_window_state {
    kvm_window *component;
    kvm_window_layout layout;
    lib_u32 scale_pixels;
    lib_u32 scale_source;
    base_keyboard_decoder keyboard_normalizer;
    kvm_window_motion motion;
    lib_u32 mouse_buttons;
    lib_i64 pending_mouse_dx;
    lib_i64 pending_mouse_dy;
    lib_bool mouse_delivery_posted;
    const kvm_window_frame *frame;
    kvm_window_mode mode;
    lib_bool cursor_blink_visible;
    lib_u32 cursor_blink_due;
} kvm_window_state;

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
lib_status kvm_window_worker_prepare(kvm_window_state *state);
lib_status kvm_window_worker_finish(kvm_window_state *state);
base_keyboard_result kvm_window_key(kvm_window_state *state, const base_keyboard_record *record);
lib_bool kvm_window_consume_mailboxes(kvm_window_state *state);
lib_bool kvm_window_emit_normalized(void *opaque, const kvm_input_event *event);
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
void kvm_window_button(kvm_window_state *state, lib_bool captured,
    lib_u32 button, lib_bool pressed, lib_bool double_click);
void kvm_window_wheel(kvm_window_state *state, lib_bool captured, lib_i32 x, lib_i32 y);
lib_bool kvm_window_cursor_visible(const kvm_window_state *state);
void kvm_window_reset_blink(kvm_window_state *state);
lib_bool kvm_window_tick_cursor(kvm_window_state *state, lib_u32 now);

/* Selected native provider. */
lib_status kvm_window_platform_notify(void *context);
lib_status kvm_window_platform_destroy(kvm_window_state *state);
lib_bool kvm_window_platform_title(kvm_window_state *state, const char *title);
lib_bool kvm_window_platform_set_fullscreen(kvm_window_state *state, lib_bool fullscreen);
lib_status kvm_window_platform_capture(kvm_window_state *state);
void kvm_window_platform_release(kvm_window_state *state);
lib_u32 kvm_window_platform_ticks(void);
lib_bool kvm_window_platform_focus(kvm_window_state *state);
lib_bool kvm_window_platform_viewport(kvm_window_state *state, kvm_window_viewport *out);
lib_bool kvm_window_platform_damage(kvm_window_state *state, const kvm_window_rect *cursor);
lib_bool kvm_window_platform_timer(kvm_window_state *state, lib_u32 interval);

#endif
