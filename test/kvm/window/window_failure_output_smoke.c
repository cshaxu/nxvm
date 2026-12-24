#include "lib/types/test_interface.h"
#include "kvm/window/window_interface.h"
int main(void)
{
    kvm_window *window = (kvm_window *)1;
    lib_test_assert(kvm_window_create(LIB_NULL, LIB_NULL, "valid", LIB_FALSE, &window) == LIB_STATUS_INVALID_ARGUMENT &&
        window == LIB_NULL);
    kvm_window_options options = {0};
    kvm_base_component_delivery callbacks = {0};
    window = (kvm_window *)1;
    lib_test_assert(kvm_window_create(&options, &callbacks, LIB_NULL, LIB_FALSE, &window) == LIB_STATUS_INVALID_ARGUMENT &&
        window == LIB_NULL);
    window = (kvm_window *)1;
    lib_test_assert(kvm_window_create(&options, &callbacks, "valid", LIB_FALSE, &window) == LIB_STATUS_INVALID_ARGUMENT &&
        window == LIB_NULL);
    return 0;
}
