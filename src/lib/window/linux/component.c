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
