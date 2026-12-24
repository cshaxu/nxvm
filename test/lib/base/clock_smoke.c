#include "lib/types/test_interface.h"
#include "lib/base/clock_interface.h"
#define LIB_BASE_TEST_CHECK(expression) do { if (!(expression)) return __LINE__; } while (0)
int main(void)
{
    lib_u64 before, after, frequency, next_frequency, milliseconds;
    LIB_BASE_TEST_CHECK(lib_base_clock_monotonic_counter(&before, &frequency) == LIB_STATUS_OK);
    LIB_BASE_TEST_CHECK(lib_base_clock_monotonic_counter(&after, &next_frequency) == LIB_STATUS_OK);
    LIB_BASE_TEST_CHECK(frequency > 0u && frequency == next_frequency && after >= before);
    LIB_BASE_TEST_CHECK(lib_base_clock_milliseconds(&milliseconds) == LIB_STATUS_OK);
    return 0;
}
