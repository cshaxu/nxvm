#ifndef X86_CORE_BASE_TEST_MACHINE_ROUTE_ALLOCATION_H
#define X86_CORE_BASE_TEST_MACHINE_ROUTE_ALLOCATION_H

#include "lib/types/memory_interface.h"

static lib_size x86_core_base_test_machine_route_fail_at;
static lib_size x86_core_base_test_machine_route_attempts;

static void x86_core_base_test_machine_route_fail_on(lib_size attempt)
{
    x86_core_base_test_machine_route_attempts = 0u;
    x86_core_base_test_machine_route_fail_at = attempt;
}

static void *x86_core_base_test_machine_route_allocate_zero(lib_size count, lib_size bytes)
{
    if (++x86_core_base_test_machine_route_attempts == x86_core_base_test_machine_route_fail_at) return LIB_NULL;
    return lib_allocate_zero(count, bytes);
}

#endif
