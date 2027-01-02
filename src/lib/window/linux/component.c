#include "lib/window/window_interface.h"

/* The public Window contract is platform-neutral. Linux native window
 * integration is deliberately deferred; callers receive an explicit status
 * instead of a second fallback implementation. */
lib_status lib_window_start(const lib_window_callbacks *callbacks, void *context,
    lib_window **out_window)
{
    (void)callbacks;
    (void)context;
    *out_window = LIB_NULL;
    return LIB_STATUS_UNSUPPORTED;
}

lib_status lib_window_join(lib_window *window)
{
    (void)window;
    return LIB_STATUS_OK;
}

/* Keep every host service linkable without pretending a native window
 * exists. Callers cannot obtain an instance until start is supported. */
lib_status lib_window_notify(void *window)
{ (void)window; return LIB_STATUS_UNSUPPORTED; }

lib_bool lib_window_post_motion(lib_window *window)
{ (void)window; return LIB_FALSE; }

lib_status lib_window_capture(lib_window *window)
{ (void)window; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_window_release(lib_window *window)
{ (void)window; return LIB_STATUS_UNSUPPORTED; }

lib_bool lib_window_focus(lib_window *window)
{ (void)window; return LIB_FALSE; }

lib_u32 lib_window_ticks(void)
{ return 0u; }

lib_bool lib_window_timer(lib_window *window, lib_u32 interval)
{ (void)window; (void)interval; return LIB_FALSE; }

lib_bool lib_window_title(lib_window *window, const char *title)
{ (void)window; (void)title; return LIB_FALSE; }

lib_bool lib_window_set_fullscreen(lib_window *window, lib_bool enabled)
{ (void)window; (void)enabled; return LIB_FALSE; }

lib_bool lib_window_viewport(lib_window *window, lib_u32 *out_width,
    lib_u32 *out_height, lib_u32 *out_dpi)
{ (void)window; (void)out_width; (void)out_height; (void)out_dpi; return LIB_FALSE; }

lib_window_metrics lib_window_get_metrics(const lib_window *window)
{ (void)window; return (lib_window_metrics){0}; }

void lib_window_measure(lib_window *window)
{ (void)window; }

lib_bool lib_window_get_snap(lib_window *window, lib_window_snap *out_snap)
{ (void)window; (void)out_snap; return LIB_FALSE; }

void lib_window_restore(lib_window *window)
{ (void)window; }

lib_bool lib_window_bounds(lib_window *window, lib_window_rect *out_client,
    lib_i32 *out_border_width, lib_i32 *out_border_height)
{
    (void)window; (void)out_client; (void)out_border_width; (void)out_border_height;
    return LIB_FALSE;
}

lib_bool lib_window_default_client_size(lib_i32 *out_width, lib_i32 *out_height)
{ (void)out_width; (void)out_height; return LIB_FALSE; }

lib_bool lib_window_work_area(lib_window *window, lib_window_rect *out_work)
{ (void)window; (void)out_work; return LIB_FALSE; }

lib_status lib_window_place(lib_window *window, lib_i32 width,
    lib_i32 height, const lib_window_rect *origin)
{ (void)window; (void)width; (void)height; (void)origin; return LIB_STATUS_UNSUPPORTED; }

lib_bool lib_window_border(lib_window *window, lib_i32 width, lib_i32 height,
    lib_i32 *out_width, lib_i32 *out_height)
{ (void)window; (void)width; (void)height; (void)out_width; (void)out_height; return LIB_FALSE; }

void lib_window_begin_sizing(lib_window *window, const lib_window_rect *display)
{ (void)window; (void)display; }

lib_bool lib_window_origin(const lib_window *window, lib_window_rect *out_origin)
{ (void)window; (void)out_origin; return LIB_FALSE; }

lib_bool lib_window_damage(lib_window *window, const lib_window_rect *rect)
{ (void)window; (void)rect; return LIB_FALSE; }

lib_bool lib_window_surface(lib_window *window, lib_u32 width, lib_u32 height,
    lib_bool *out_resized)
{ (void)window; (void)width; (void)height; (void)out_resized; return LIB_FALSE; }

lib_u32 *lib_window_pixels(lib_window *window, lib_u32 width, lib_u32 height,
    lib_bool **out_valid)
{ (void)window; (void)width; (void)height; (void)out_valid; return LIB_NULL; }

const lib_u32 *lib_window_raster(lib_window *window,
    const lib_u32 *scalars, const lib_u32 *edges, lib_u32 count, lib_u32 height)
{ (void)window; (void)scalars; (void)edges; (void)count; (void)height; return LIB_NULL; }
