#include "lib/types/test_interface.h"
#include "lib/types/scalar_interface.h"

/* Run the Linux owner with a controlled native counter, on either build host. */
#define LIB_TYPES_LINUX_CLOCK_H
typedef struct { lib_i64 tv_sec, tv_nsec; } lib_linux_timespec;
#define LIB_LINUX_CLOCK_MONOTONIC 1
static lib_linux_timespec lib_base_linux_test_value = { 2, 123 };
static lib_i32 lib_base_linux_test_failure;
static lib_u32 lib_base_linux_test_queries;
static lib_i32 lib_base_linux_test_counter(lib_i32 clock, lib_linux_timespec *out)
{
    lib_test_assert(clock == LIB_LINUX_CLOCK_MONOTONIC);
    ++lib_base_linux_test_queries;
    *out = lib_base_linux_test_value;
    return lib_base_linux_test_failure;
}
#define lib_linux_clock_gettime lib_base_linux_test_counter
#include "lib/base/linux/clock.c"
#include "lib/base/clock.c"

int main(void)
{
    lib_u64 units = 999u, frequency = 888u;
    for (lib_u32 stage = 0u; stage < 3u; ++stage) {
        lib_base_linux_test_failure = stage == 0u ? -1 : 0;
        lib_base_linux_test_value = (lib_linux_timespec){ stage == 1u ? -1 : 2, stage == 2u ? -1 : 123 };
        lib_test_assert(lib_base_clock_monotonic_counter(&units, &frequency) == LIB_STATUS_IO_ERROR);
        lib_test_assert(units == 999u && frequency == 888u);
        lib_test_assert(lib_base_clock_milliseconds(&units) == LIB_STATUS_IO_ERROR);
        lib_test_assert(units == 999u && lib_base_linux_test_queries == 2u * (stage + 1u));
    }
    lib_base_linux_test_value = (lib_linux_timespec){ 2, 123 };
    lib_test_assert(lib_base_clock_monotonic_counter(&units, &frequency) == LIB_STATUS_OK);
    lib_test_assert(units == 2000000123u && frequency == 1000000000u);
    lib_test_assert(lib_base_clock_milliseconds(&units) == LIB_STATUS_OK && units == 2000u && lib_base_linux_test_queries == 8u);
    return 0;
}
