#ifndef NXVM_HARDWARE_TEST_CHIPS_SUPPORT_ALLOCATION_INTERFACE_H
#define NXVM_HARDWARE_TEST_CHIPS_SUPPORT_ALLOCATION_INTERFACE_H

#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

static lib_bool nxvm_hardware_test_chips_support_fail_allocation;
static lib_u32 attempts, nxvm_hardware_test_chips_support_live_allocations;

static void *nxvm_hardware_test_chips_support_chip_test_allocate(lib_size count, lib_size size)
{
    ++attempts;
    if (nxvm_hardware_test_chips_support_fail_allocation) return LIB_NULL;
    void *memory = lib_allocate_zero(count, size);
    if (memory != LIB_NULL) ++nxvm_hardware_test_chips_support_live_allocations;
    return memory;
}

static void nxvm_hardware_test_chips_support_chip_test_release(void *memory)
{
    if (memory != LIB_NULL) {
        lib_test_assert(nxvm_hardware_test_chips_support_live_allocations != 0u);
        --nxvm_hardware_test_chips_support_live_allocations;
    }
    lib_release(memory);
}

#endif
