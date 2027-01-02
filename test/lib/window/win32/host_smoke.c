#include "lib/types/test_interface.h"
#include "../capture_interface.h"

static void lib_window_win32_test_signal(void *context, lib_window_signal signal)
{
    (void)context;
    lib_test_assert(signal == LIB_WINDOW_CAPTURE_LOST);
}

int main(int argc, char **argv)
{
    lib_i32 width, height;
    lib_test_assert(lib_window_default_client_size(&width, &height));
    lib_test_assert(width == 784 && height == 561);
    /* The substitute worker only waits for stop. Capture release is synchronous. */
    const lib_window_callbacks callbacks = { .signal = lib_window_win32_test_signal };
    lib_window *window = LIB_NULL;
    if (argc == 2) {
        lib_window_test_probe_lifetime((lib_u32)(argv[1][0] - '0'));
        if (lib_window_start(&callbacks, LIB_NULL, &window) == LIB_STATUS_OK)
            (void)lib_window_join(window);
        return 90;
    }
    lib_test_assert(lib_window_start(&callbacks, LIB_NULL, &window) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!window && lib_window_test_host.closed_handles == 3u);
    lib_window_test_probe_lifetime(5u);
    lib_test_assert(lib_window_start(&callbacks, LIB_NULL, &window) == LIB_STATUS_OK);
    lib_test_assert(lib_window_join(window) == LIB_STATUS_IO_ERROR && lib_window_test_host.closed_handles == 6u);
    lib_window *sentinel = lib_window_test_probe_attach(&callbacks, LIB_NULL);
    /* Ready, stop and thread failures close only the preceding handles. */
    for (lib_u32 fault = 6u; fault <= 8u; ++fault) {
        lib_u32 closed = lib_window_test_host.closed_handles;
        window = sentinel;
        lib_window_test_probe_lifetime(fault);
        lib_test_assert(lib_window_start(&callbacks, LIB_NULL, &window) == LIB_STATUS_IO_ERROR);
        lib_test_assert(!window && lib_window_test_host.closed_handles == closed + fault - 6u);
    }
    window = sentinel;
    lib_window_test_probe_lifetime(9u);
    lib_test_assert(lib_window_start(&callbacks, LIB_NULL, &window) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(!window && lib_window_test_host.closed_handles == 9u);
    lib_window_test_probe_lifetime(0);
    lib_window_test_probe_host();
    return 0;
}
