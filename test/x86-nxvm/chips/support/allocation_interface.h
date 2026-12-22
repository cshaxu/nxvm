#ifndef X86_NXVM_TEST_CHIPS_ALLOCATION_H
#define X86_NXVM_TEST_CHIPS_ALLOCATION_H

#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

static lib_bool fail_allocation;
static lib_u32 attempts, live_allocations;

static void *chip_test_allocate(lib_size count, lib_size size)
{
    ++attempts;
    if (fail_allocation) return LIB_NULL;
    void *memory = lib_allocate_zero(count, size);
    if (memory != LIB_NULL) ++live_allocations;
    return memory;
}

static void chip_test_release(void *memory)
{
    if (memory != LIB_NULL) {
        lib_test_assert(live_allocations != 0u);
        --live_allocations;
    }
    lib_release(memory);
}

#endif
