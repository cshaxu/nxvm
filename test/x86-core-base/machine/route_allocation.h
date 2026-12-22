#ifndef X86_CORE_BASE_TEST_ROUTE_ALLOCATION_H
#define X86_CORE_BASE_TEST_ROUTE_ALLOCATION_H

#include "lib/types/memory_interface.h"

static lib_size route_fail_at;
static lib_size route_attempts;

static void route_fail_on(lib_size attempt)
{
    route_attempts = 0u;
    route_fail_at = attempt;
}

static void *route_allocate_zero(lib_size count, lib_size bytes)
{
    if (++route_attempts == route_fail_at) return LIB_NULL;
    return lib_allocate_zero(count, bytes);
}

#endif
