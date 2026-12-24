#ifndef LIB_WINDOW_TEST_CAPTURE_INTERFACE_H
#define LIB_WINDOW_TEST_CAPTURE_INTERFACE_H

#include "lib/window/window_interface.h"

typedef struct lib_window_test_point { lib_i32 x, y; } lib_window_test_point;
typedef struct lib_window_test_host_state {
    lib_window_rect client, clipped, sized, invalidated, previous_invalidated;
    lib_window_test_point origin, desktop;
    lib_bool clip_to_desktop;
    lib_bool sizing_messages, native_zoomed, native_arranged, arranged_available,
        native_minimized, notify_during_size, fail_margin;
    lib_i32 minimum_client_width, release_ok, clip_ok, resize_ok, title_ok, client_ok,
        timer_ok, paint_x, paint_y, reenter_title, raw_read_ok;
    lib_u32 closed_handles, default_messages, releases, clips, focus_requests, foreground_requests,
        ticks, timer_starts, timer_stops, margins, invalidations, full_invalidations, raw_reads;
    lib_u32 surface_bits[64];
    lib_u8 painted[128];
    void (*on_title)(void *state);
} lib_window_test_host_state;

extern lib_window_test_host_state lib_window_test_host;
typedef enum lib_window_test_coordinates { LIB_WINDOW_TEST_RELATIVE, LIB_WINDOW_TEST_ABSOLUTE, LIB_WINDOW_TEST_DESKTOP } lib_window_test_coordinates;

void lib_window_test_probe_resize(void);
void lib_window_test_probe_user_resize(void);
void lib_window_test_probe_cleanup(void);
lib_window *lib_window_test_probe_attach(const lib_window_callbacks *callbacks, void *state);
void lib_window_test_probe_lifetime(lib_u32 fault);
void lib_window_test_probe_title(void);
void lib_window_test_probe_measure(lib_i32 width, lib_i32 height);
void lib_window_test_probe_frame(lib_u32 width, lib_u32 height);
void lib_window_test_probe_surface(lib_bool split);
void lib_window_test_probe_reenter(lib_bool enable);
lib_bool lib_window_test_probe_valid(void);
void lib_window_test_probe_invalidate(void);
lib_bool lib_window_test_probe_paint(void);
lib_bool lib_window_test_probe_consuming(void);
lib_bool lib_window_test_probe_no_border(void);
lib_bool lib_window_test_probe_border(void);
lib_bool lib_window_test_probe_hidden(void);
lib_bool lib_window_test_probe_captured(void);
lib_u32 lib_window_test_probe_owner(void);
void lib_window_test_probe_set_owner(lib_u32 id);
void lib_window_test_probe_force_capture(void);
lib_bool lib_window_test_probe_bound(void);
lib_bool lib_window_test_probe_refresh(void);
void lib_window_test_probe_limits(void);
lib_bool lib_window_test_probe_size(lib_u32 edge, lib_window_rect *bounds);
void lib_window_test_probe_packet(lib_u32 device, lib_window_test_coordinates kind, lib_i32 x, lib_i32 y);
void lib_window_test_probe_legacy(void);
void lib_window_test_probe_timer(void);
void lib_window_test_probe_wake(void);
void lib_window_test_probe_move(void);
void lib_window_test_probe_zoom(void);
void lib_window_test_probe_maximize(void);
void lib_window_test_probe_drag(lib_bool start);
void lib_window_test_probe_loss(void);
void lib_window_test_probe_unfocus(lib_bool app);
void lib_window_test_probe_wheel(lib_bool horizontal, lib_i32 delta);
void lib_window_test_probe_button(lib_size i, lib_u32 action);
void lib_window_test_probe_short_record(void);
void lib_window_test_probe_registration(void);

#endif
