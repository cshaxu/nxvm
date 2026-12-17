#ifndef RUNOS_TEST_MEASURE_H
#define RUNOS_TEST_MEASURE_H

#include "lib/types/types_interface.h"
#include "lib/types/test.h"
#include "lib/types/win32/clock.h"

static lib_u64 process_time_100ns(void)
{
    FILETIME created, exited, kernel, user;
    lib_test_assert(GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user));
    return (((lib_u64)kernel.dwHighDateTime << 32) | kernel.dwLowDateTime) +
        (((lib_u64)user.dwHighDateTime << 32) | user.dwLowDateTime);
}

#endif
