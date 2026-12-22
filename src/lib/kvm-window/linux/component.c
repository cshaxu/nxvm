#include "lib/kvm-window/window.h"

/* The public Window contract is platform-neutral. Linux native window
 * integration is deliberately deferred; callers receive an explicit status
 * instead of a second fallback implementation. */
lib_status kvm_window_worker_start(kvm_window *window)
{
    (void)window;
    return LIB_STATUS_UNSUPPORTED;
}

lib_bool kvm_window_take_viewport(kvm_window *window, lib_u64 source_identity,
    kvm_window_viewport *out_viewport)
{
    (void)window;
    (void)source_identity;
    (void)out_viewport;
    return LIB_FALSE;
}

lib_status kvm_window_worker_join(kvm_window *window)
{
    (void)window;
    return LIB_STATUS_OK;
}
