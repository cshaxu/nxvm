#include "lib/kvm-console/console.h"

lib_status kvm_console_platform_start(kvm_console *console)
{
    (void)console;
    return LIB_STATUS_UNSUPPORTED;
}

lib_status kvm_console_platform_join(kvm_console *console, lib_bool wait)
{
    (void)console;
    (void)wait;
    return LIB_STATUS_OK;
}
