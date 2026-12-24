#ifndef X86_CORE_BASE_CPU_STRING_INTERFACE_H
#define X86_CORE_BASE_CPU_STRING_INTERFACE_H

#include "x86-core-base/cpu/address_interface.h"

/* Pure progression for one successful element. The caller decides
 * which indices exist and when to expose them to the guest. */
static inline lib_u32 x86_core_base_cpu_string_index(lib_u32 index, lib_u8 bytes,
    lib_u8 bits, lib_bool backward)
{
    return x86_core_base_cpu_address_add(index, backward ? 0u - bytes : bytes, bits);
}

static inline lib_u32 x86_core_base_cpu_string_remaining(lib_u32 count, lib_u8 bits)
{
    return x86_core_base_cpu_address_add(count, LIB_UINT32_MAX, bits);
}

static inline lib_bool x86_core_base_cpu_string_match(lib_u32 flags, lib_bool equal)
{
    return ((flags & X86_CORE_BASE_CPU_ALU_ZF) != 0u) == equal;
}

static inline lib_bool x86_core_base_cpu_string_repeat(lib_u32 remaining, lib_bool condition)
{
    return remaining != 0u && condition;
}

#endif
