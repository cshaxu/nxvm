#ifndef KVM_WINDOW_WORKER_H
#define KVM_WINDOW_WORKER_H

#include "lib/kvm-window/window.h"
#include "lib/kvm-window/geometry.h"
#include "lib/kvm-base/input_interface.h"
#include "lib/types/atomic_interface.h"

#define KVM_WINDOW_CURSOR_BLINK_INTERVAL_MS 250u

/* First member of the platform context. Only viewport delivery crosses threads,
 * under the platform lock. */
typedef struct kvm_window_state {
    kvm_window *component;
    kvm_window_viewport viewport;
    lib_bool viewport_pending;
    lib_u32 scale_pixels;
    lib_u32 scale_source;
    base_keyboard_decoder keyboard_normalizer;
    lib_bool left_button;
    lib_bool right_button;
    lib_i64 pending_mouse_dx;
    lib_i64 pending_mouse_dy;
    lib_u32 pending_mouse_buttons;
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

lib_bool kvm_window_scaled_size(lib_u32 *width, lib_u32 *height, lib_u32 pixels, lib_u32 source);
void kvm_window_remember_scale(kvm_window_state *state, lib_i32 pixels,
    lib_u32 source, lib_bool initial);
void kvm_window_center_display(kvm_window_rect *display, lib_i32 width, lib_i32 height);
lib_bool kvm_window_consume_mailboxes(kvm_window_state *state);
lib_bool kvm_window_emit_normalized(void *opaque, const kvm_input_event *event);
void kvm_window_request_close(kvm_window_state *state);
void kvm_window_report_viewport(kvm_window_state *state);
lib_bool kvm_window_reset_input(kvm_window_state *state);
void kvm_window_consume_frame(kvm_window_state *state);
void kvm_window_emit_mouse(kvm_window_state *state, lib_i32 dx, lib_i32 dy, lib_u32 buttons);
void kvm_window_flush_mouse(kvm_window_state *state);
lib_bool kvm_window_queue_mouse(kvm_window_state *state, lib_i32 dx, lib_i32 dy);
void kvm_window_drop_capture(kvm_window_state *state);
void kvm_window_lose_focus(kvm_window_state *state);
void kvm_window_button(kvm_window_state *state, lib_bool captured, lib_bool *button, lib_bool pressed);
lib_bool kvm_window_cursor_visible(const kvm_window_state *state);
void kvm_window_reset_blink(kvm_window_state *state);
lib_bool kvm_window_tick_cursor(kvm_window_state *state, lib_u32 now);

/* Selected native provider. */
lib_bool kvm_window_platform_title(kvm_window_state *state, const char *title);
lib_bool kvm_window_platform_fullscreen(kvm_window_state *state);
void kvm_window_platform_capture(kvm_window_state *state);
void kvm_window_platform_release(kvm_window_state *state);
lib_u32 kvm_window_platform_ticks(void);
lib_bool kvm_window_platform_focus(kvm_window_state *state);
lib_bool kvm_window_platform_refresh(kvm_window_state *state);
lib_bool kvm_window_platform_viewport(kvm_window_state *state, kvm_window_viewport *out);
void kvm_window_platform_lock_viewport(kvm_window_state *state);
void kvm_window_platform_unlock_viewport(kvm_window_state *state);
lib_bool kvm_window_platform_cursor(kvm_window_state *state, kvm_window_rect *cursor);
lib_bool kvm_window_platform_damage(kvm_window_state *state, const kvm_window_rect *cursor);
lib_bool kvm_window_platform_present(kvm_window_state *state, const kvm_window_frame *incoming);
lib_bool kvm_window_platform_timer(kvm_window_state *state);

#endif
