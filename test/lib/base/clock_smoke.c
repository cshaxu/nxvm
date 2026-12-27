#include "lib/types/test_interface.h"
#include "lib/base/clock_interface.h"
#define LIB_BASE_TEST_CHECK(expression) do { if (!(expression)) return __LINE__; } while (0)

static lib_u64 lib_base_test_units, lib_base_test_frequency;
static lib_u32 lib_base_test_queries;
static lib_status lib_base_test_counter(lib_u64 *out_units, lib_u64 *out_units_per_second)
{
    ++lib_base_test_queries;
    if (!lib_base_test_frequency) return LIB_STATUS_IO_ERROR;
    *out_units = lib_base_test_units;
    *out_units_per_second = lib_base_test_frequency;
    return LIB_STATUS_OK;
}

#define lib_base_clock_monotonic_counter lib_base_test_counter
#define lib_base_clock_milliseconds lib_base_test_milliseconds
#include "lib/base/clock.c"
#undef lib_base_clock_milliseconds
#undef lib_base_clock_monotonic_counter

int main(void)
{
    lib_u64 before, after, frequency, next_frequency, milliseconds;
    LIB_BASE_TEST_CHECK(lib_base_clock_monotonic_counter(&before, &frequency) == LIB_STATUS_OK);
    LIB_BASE_TEST_CHECK(lib_base_clock_monotonic_counter(&after, &next_frequency) == LIB_STATUS_OK);
    LIB_BASE_TEST_CHECK(frequency > 0u && frequency == next_frequency && after >= before);
    LIB_BASE_TEST_CHECK(lib_base_clock_milliseconds(&milliseconds) == LIB_STATUS_OK);
    milliseconds = 999u;
    LIB_BASE_TEST_CHECK(lib_base_test_milliseconds(&milliseconds) == LIB_STATUS_IO_ERROR && milliseconds == 999u);
    lib_base_test_frequency = 1000u;
    lib_base_test_units = 123u;
    LIB_BASE_TEST_CHECK(lib_base_test_milliseconds(&milliseconds) == LIB_STATUS_OK && milliseconds == 123u);
    lib_base_test_frequency = 1000000000u;
    lib_base_test_units = 2000000123u;
    LIB_BASE_TEST_CHECK(lib_base_test_milliseconds(&milliseconds) == LIB_STATUS_OK && milliseconds == 2000u);
    lib_base_test_frequency = 3u;
    lib_base_test_units = 55340232221128654ull;
    LIB_BASE_TEST_CHECK(lib_base_test_milliseconds(&milliseconds) == LIB_STATUS_OK && milliseconds == LIB_UINT64_MAX - 282u);
    ++lib_base_test_units;
    LIB_BASE_TEST_CHECK(lib_base_test_milliseconds(&milliseconds) == LIB_STATUS_LIMIT_EXCEEDED);
    ++lib_base_test_units;
    LIB_BASE_TEST_CHECK(lib_base_test_milliseconds(&milliseconds) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_base_test_frequency = LIB_UINT64_MAX;
    LIB_BASE_TEST_CHECK(lib_base_test_milliseconds(&milliseconds) == LIB_STATUS_LIMIT_EXCEEDED);
    LIB_BASE_TEST_CHECK(milliseconds == LIB_UINT64_MAX - 282u && lib_base_test_queries == 7u);
    return 0;
}
