#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_RAM_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_RAM_H

#include "lib/types/memory_interface.h"

/* The oracle needs equality, not lexicographic order. Reduce all bits of
 * the full 20-bit image without a branch per byte. Fixed-width copies work
 * even for unaligned images and avoid aliasing through word pointers. */
static inline lib_bool x86_core_soft_test_cpu_support_v30_ram_differs(
    const lib_u8 *actual, const lib_u8 *expected, const lib_u8 *model)
{
    lib_size difference = 0u;
    for (lib_size offset = 0u; offset < 0x100000u; offset += sizeof(difference)) {
        lib_size left, right;
        lib_memory_copy(&left, actual + offset, sizeof(left));
        lib_memory_copy(&right, expected + offset, sizeof(right));
        difference |= left ^ right;
        /* Successful stack cases carry both a bus replay and an independent
         * CPU model. Read the actual image once for both full comparisons. */
        if (model != LIB_NULL) {
            lib_size word;
            lib_memory_copy(&word, model + offset, sizeof(word));
            difference |= left ^ word;
        }
    }
    return difference != 0u;
}

#endif
