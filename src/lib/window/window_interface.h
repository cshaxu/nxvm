#ifndef LIB_WINDOW_INTERFACE_H
#define LIB_WINDOW_INTERFACE_H

#include "lib/base/input_adapter_interface.h"

typedef struct lib_window lib_window;
typedef struct lib_window_rect { lib_i32 left, top, right, bottom; } lib_window_rect;
typedef enum lib_window_edge {
    LIB_WINDOW_EDGE_LEFT, LIB_WINDOW_EDGE_RIGHT, LIB_WINDOW_EDGE_TOP,
    LIB_WINDOW_EDGE_BOTTOM, LIB_WINDOW_EDGE_TOPLEFT, LIB_WINDOW_EDGE_TOPRIGHT,
    LIB_WINDOW_EDGE_BOTTOMLEFT, LIB_WINDOW_EDGE_BOTTOMRIGHT,
    LIB_WINDOW_EDGE_UNKNOWN
} lib_window_edge;
typedef enum lib_window_snap {
    LIB_WINDOW_SNAP_NONE, LIB_WINDOW_SNAP_TOP, LIB_WINDOW_SNAP_SIDE
} lib_window_snap;
typedef struct lib_window_metrics {
    lib_i32 client_width, client_height;
    lib_u32 width, height;
    lib_bool sizing;
} lib_window_metrics;
typedef struct lib_window_paint {
    lib_window_rect display;
    lib_window_rect invert[2];
    lib_u32 count;
} lib_window_paint;

typedef enum lib_window_signal {
    LIB_WINDOW_WAKE, LIB_WINDOW_TIMER, LIB_WINDOW_FLUSH_MOTION,
    LIB_WINDOW_RESIZE, LIB_WINDOW_DPI_CHANGED, LIB_WINDOW_ORIGIN_CHANGED,
    LIB_WINDOW_CAPTURE_LOST, LIB_WINDOW_FOCUS_LOST, LIB_WINDOW_CLOSE,
    LIB_WINDOW_SHOWN /* Once after initial placement, show and focus handling. */
} lib_window_signal;

/* Required callbacks, synchronous on the owner thread. The table and context
 * must outlive join. A wake may arrive inside a native move or menu loop. */
typedef struct lib_window_callbacks {
    lib_bool (*running)(void *context);
    /* On success, specify whether to request focus after showing the window. */
    lib_status (*prepare)(void *context, lib_bool *out_activate);
    void (*failure)(void *context, lib_status status);
    void (*retire)(void *context, lib_status status);
    void (*signal)(void *context, lib_window_signal signal);
    lib_base_keyboard_result (*key)(void *context, const lib_base_keyboard_record *record);
    void (*button)(void *context, lib_bool captured, lib_u32 button,
        lib_bool pressed, lib_bool double_click);
    void (*wheel)(void *context, lib_bool captured, lib_i32 x, lib_i32 y);
    void (*pointer_motion)(void *context, lib_bool absolute, lib_i32 x, lib_i32 y);
    lib_bool (*paint)(void *context, lib_window_paint *out_paint);
    /* Initial geometry depends only on the work area, so no instance context is needed.
     * Always set the extent. False selects the system default position. */
    lib_bool (*initial_bounds)(const lib_window_rect *work, lib_window_rect *out_bounds);
    lib_bool (*zoom)(void *context, lib_bool natural);
    /* UNSUPPORTED delegates to the host. Bounds may be absent on malformed input. */
    lib_status (*sizing)(void *context, lib_window_edge edge, lib_window_rect *bounds);
    void (*end_move)(void *context, lib_bool sizing);
} lib_window_callbacks;

/* Start binds *out_window before the first callback and clears it on failure.
 * Join consumes the instance even on resource cleanup failure. */
lib_status lib_window_start(const lib_window_callbacks *callbacks, void *context,
    lib_window **out_window);
lib_status lib_window_join(lib_window *window);
/* A final wake after native retirement and before join is a successful no-op. */
lib_status lib_window_notify(void *window);
lib_bool lib_window_post_motion(lib_window *window);
lib_status lib_window_capture(lib_window *window);
lib_status lib_window_release(lib_window *window);
lib_bool lib_window_focus(lib_window *window);
lib_u32 lib_window_ticks(void);
lib_bool lib_window_timer(lib_window *window, lib_u32 interval);
#define LIB_WINDOW_TITLE_CAPACITY 128u
lib_bool lib_window_title(lib_window *window, const char *title);
lib_bool lib_window_set_fullscreen(lib_window *window, lib_bool enabled);
lib_bool lib_window_viewport(lib_window *window, lib_u32 *out_width,
    lib_u32 *out_height, lib_u32 *out_dpi);
lib_window_metrics lib_window_get_metrics(const lib_window *window);
void lib_window_measure(lib_window *window);
lib_bool lib_window_get_snap(lib_window *window, lib_window_snap *out_snap);
void lib_window_restore(lib_window *window);
lib_bool lib_window_bounds(lib_window *window, lib_window_rect *out_client,
    lib_i32 *out_border_width, lib_i32 *out_border_height);
/* Maximum client size for a standard decorated window before creation. */
lib_bool lib_window_default_client_size(lib_i32 *out_width, lib_i32 *out_height);
lib_bool lib_window_work_area(lib_window *window, lib_window_rect *out_work);
lib_status lib_window_place(lib_window *window, lib_i32 width,
    lib_i32 height, const lib_window_rect *origin);
lib_bool lib_window_border(lib_window *window, lib_i32 width, lib_i32 height,
    lib_i32 *out_width, lib_i32 *out_height);
void lib_window_begin_sizing(lib_window *window, const lib_window_rect *display);
/* On success, writes only left and top in client coordinates. */
lib_bool lib_window_origin(const lib_window *window, lib_window_rect *out_origin);
lib_bool lib_window_damage(lib_window *window, const lib_window_rect *rect);
lib_bool lib_window_surface(lib_window *window, lib_u32 width, lib_u32 height,
    lib_bool *out_resized);
lib_u32 *lib_window_pixels(lib_window *window, lib_u32 width, lib_u32 height,
    lib_bool **out_valid);
#define LIB_WINDOW_MASK_WIDTH 512u
/* Clipped black ink on white, one fixed-width strip per raster request. */
const lib_u32 *lib_window_raster(lib_window *window,
    const lib_u32 *scalars, const lib_u32 *edges, lib_u32 count, lib_u32 height);

#endif
