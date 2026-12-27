#include "lib/base/clock_interface.h"

lib_status lib_base_clock_milliseconds(lib_u64 *out_milliseconds)
{
    lib_u64 units;
    lib_u64 units_per_second;
    lib_status status;

    status = lib_base_clock_monotonic_counter(&units, &units_per_second);
    if (status != LIB_STATUS_OK) return status;
    if (units_per_second > LIB_UINT64_MAX / 1000u)
        return LIB_STATUS_LIMIT_EXCEEDED;
    const lib_u64 seconds = units / units_per_second;
    const lib_u64 fraction = (units % units_per_second) * 1000u / units_per_second;
    if (seconds > (LIB_UINT64_MAX - fraction) / 1000u)
        return LIB_STATUS_LIMIT_EXCEEDED;
    *out_milliseconds = seconds * 1000u + fraction;
    return LIB_STATUS_OK;
}
