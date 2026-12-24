#ifndef X86_CORE_BASE_CPU_DATA_INTERFACE_H
#define X86_CORE_BASE_CPU_DATA_INTERFACE_H

#include "x86-core-base/cpu/alu_interface.h"

/* Architectural value fields only. Native register aliases stay local.
 * The selected 1, 8, 16 or 32 bit field fits within a dword. */
static inline lib_u32 x86_core_base_cpu_data_field(lib_u32 value, lib_u8 offset, lib_u8 bits)
{
    return (value >> offset) & x86_core_base_cpu_alu_mask(bits);
}

static inline lib_i64 x86_core_base_cpu_data_signed(lib_u32 value, lib_u8 bits)
{
    const lib_u32 sign = 1u << (bits - 1u);
    return (lib_i64)(x86_core_base_cpu_data_field(value, 0u, bits) ^ sign) - sign;
}

static inline lib_u32 x86_core_base_cpu_data_high_sign(lib_u32 value, lib_u8 bits)
{
    return (0u - x86_core_base_cpu_data_field(value, bits - 1u, 1u)) & x86_core_base_cpu_alu_mask(bits);
}

static inline lib_u32 x86_core_base_cpu_data_swap32(lib_u32 value)
{
    return (value << 24u) | ((value & 0x0000ff00u) << 8u) |
        ((value & 0x00ff0000u) >> 8u) | (value >> 24u);
}

static inline lib_u32 x86_core_base_cpu_data_sahf(lib_u32 flags, lib_u8 ah)
{
    const lib_u32 mask = X86_CORE_BASE_CPU_ALU_SZP | X86_CORE_BASE_CPU_ALU_AF | X86_CORE_BASE_CPU_ALU_CF;
    return (flags & ~mask) | (ah & mask);
}

static inline lib_u8 x86_core_base_cpu_data_lahf(lib_u32 flags)
{
    return (lib_u8)(flags | 2u);
}

static inline lib_u8 x86_core_base_cpu_data_salc(lib_u32 flags)
{
    return (lib_u8)(0u - (flags & X86_CORE_BASE_CPU_ALU_CF));
}

#endif
