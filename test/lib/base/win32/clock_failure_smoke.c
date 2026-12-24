#include "lib/types/test_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_clock_interface.h"
static lib_i32 lib_base_win32_test_counter_ok = 1, lib_base_win32_test_frequency_ok = 1;
static lib_win32_longlong lib_base_win32_test_counter_value = 123, lib_base_win32_test_frequency_value = 1000;
static lib_u32 lib_base_win32_test_query_count;
static lib_win32_bool lib_base_win32_test_fake_counter(lib_win32_counter *out)
{ ++lib_base_win32_test_query_count; out->QuadPart = lib_base_win32_test_counter_value; return lib_base_win32_test_counter_ok; }
static lib_win32_bool lib_base_win32_test_fake_frequency(lib_win32_counter *out)
{ ++lib_base_win32_test_query_count; out->QuadPart = lib_base_win32_test_frequency_value; return lib_base_win32_test_frequency_ok; }
#undef lib_win32_query_performance_counter
#undef lib_win32_query_performance_frequency
#define lib_win32_query_performance_counter lib_base_win32_test_fake_counter
#define lib_win32_query_performance_frequency lib_base_win32_test_fake_frequency
#include "lib/base/win32/clock.c"
#include "lib/base/clock.c"
#define LIB_BASE_WIN32_TEST_CHECK(expression) do { if (!(expression)) return __LINE__; } while (0)

int main(void)
{
    lib_u64 units = 999u, frequency = 888u;
    lib_base_win32_test_counter_ok = 0;
    LIB_BASE_WIN32_TEST_CHECK(lib_base_clock_monotonic_counter(&units, &frequency) == LIB_STATUS_IO_ERROR);
    LIB_BASE_WIN32_TEST_CHECK(units == 999u && frequency == 888u && lib_base_win32_test_query_count == 1u);
    LIB_BASE_WIN32_TEST_CHECK(lib_base_clock_milliseconds(&units) == LIB_STATUS_IO_ERROR);
    LIB_BASE_WIN32_TEST_CHECK(units == 999u && lib_base_win32_test_query_count == 2u);
    lib_base_win32_test_counter_ok = 1; lib_base_win32_test_frequency_ok = 0;
    LIB_BASE_WIN32_TEST_CHECK(lib_base_clock_monotonic_counter(&units, &frequency) == LIB_STATUS_IO_ERROR);
    lib_base_win32_test_frequency_ok = 1; lib_base_win32_test_frequency_value = 0;
    LIB_BASE_WIN32_TEST_CHECK(lib_base_clock_monotonic_counter(&units, &frequency) == LIB_STATUS_IO_ERROR);
    lib_base_win32_test_frequency_value = -1;
    LIB_BASE_WIN32_TEST_CHECK(lib_base_clock_monotonic_counter(&units, &frequency) == LIB_STATUS_IO_ERROR);
    lib_base_win32_test_frequency_value = 1000; lib_base_win32_test_counter_value = -1;
    LIB_BASE_WIN32_TEST_CHECK(lib_base_clock_monotonic_counter(&units, &frequency) == LIB_STATUS_IO_ERROR);
    LIB_BASE_WIN32_TEST_CHECK(units == 999u && frequency == 888u);
    lib_base_win32_test_counter_value = 123;
    LIB_BASE_WIN32_TEST_CHECK(lib_base_clock_monotonic_counter(&units, &frequency) == LIB_STATUS_OK);
    LIB_BASE_WIN32_TEST_CHECK(units == 123u && frequency == 1000u);
    LIB_BASE_WIN32_TEST_CHECK(lib_base_clock_milliseconds(&units) == LIB_STATUS_OK && units == 123u && lib_base_win32_test_query_count == 14u);
    return 0;
}
