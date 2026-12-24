#define _POSIX_C_SOURCE 200809L

#include "lib/base/clock_interface.h"
#include "lib/types/os_clock_interface.h"

lib_status lib_base_clock_monotonic_counter(lib_u64 *out_units,
    lib_u64 *out_units_per_second)
{
    lib_linux_timespec value;

    if (lib_linux_clock_gettime(LIB_LINUX_CLOCK_MONOTONIC, &value) != 0 || value.tv_sec < 0 ||
        value.tv_nsec < 0) return LIB_STATUS_IO_ERROR;
    *out_units = (lib_u64)value.tv_sec * 1000000000u + (lib_u64)value.tv_nsec;
    *out_units_per_second = 1000000000u;
    return LIB_STATUS_OK;
}
