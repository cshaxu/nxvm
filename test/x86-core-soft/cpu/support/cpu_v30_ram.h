#ifndef TEST_CPU_V30_RAM_H
#define TEST_CPU_V30_RAM_H

#include "lib/types/memory_interface.h"

/* The oracle needs equality, not lexicographic order. Reduce all bits of
 * the full 20-bit image without a branch per byte. Fixed-width copies work
 * even for unaligned images and avoid aliasing through word pointers. */
static inline lib_bool v30_ram_differs(const lib_u8 *actual, const lib_u8 *expected)
{
    lib_size difference = 0u;
    for (lib_size offset = 0u; offset < 0x100000u; offset += sizeof(difference)) {
        lib_size left, right;
        lib_memory_copy(&left, actual + offset, sizeof(left));
        lib_memory_copy(&right, expected + offset, sizeof(right));
        difference |= left ^ right;
    }
    return difference != 0u;
}

#endif
