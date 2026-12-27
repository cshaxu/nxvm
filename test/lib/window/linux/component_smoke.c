#include "lib/types/test_interface.h"
#include "lib/window/linux/component.c"

int main(void)
{
    lib_window_callbacks callbacks = {0};
    lib_window *window = (lib_window *)&callbacks;
    lib_test_assert(lib_window_start(&callbacks, &callbacks, &window) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(window == LIB_NULL);
    lib_test_assert(lib_window_join(window) == LIB_STATUS_OK);
    return 0;
}
