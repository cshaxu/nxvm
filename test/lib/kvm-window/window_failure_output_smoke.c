#include "lib/types/test_interface.h"
#include "lib/kvm-window/window_interface.h"
int main(void)
{
    kvm_window *window = (kvm_window *)1;
    lib_test_assert(kvm_window_create(LIB_NULL, &window) == LIB_STATUS_INVALID_ARGUMENT &&
        window == LIB_NULL);
    kvm_window_options options = {0};
    window = (kvm_window *)1;
    lib_test_assert(kvm_window_create(&options, &window) == LIB_STATUS_INVALID_ARGUMENT &&
        window == LIB_NULL);
    options.initial_title = "valid";
    window = (kvm_window *)1;
    lib_test_assert(kvm_window_create(&options, &window) == LIB_STATUS_INVALID_ARGUMENT &&
        window == LIB_NULL);
    return 0;
}
