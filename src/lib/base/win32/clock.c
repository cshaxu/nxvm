#include "lib/base/clock_interface.h"
#include "lib/types/os_clock_interface.h"

lib_status lib_base_clock_monotonic_counter(lib_u64 *out_units,
    lib_u64 *out_units_per_second)
{
    lib_win32_counter counter;
    lib_win32_counter frequency;

    if (!lib_win32_query_performance_counter(&counter) ||
        !lib_win32_query_performance_frequency(&frequency) || counter.QuadPart < 0 ||
        frequency.QuadPart <= 0) return LIB_STATUS_IO_ERROR;
    *out_units = (lib_u64)counter.QuadPart;
    *out_units_per_second = (lib_u64)frequency.QuadPart;
    return LIB_STATUS_OK;
}
