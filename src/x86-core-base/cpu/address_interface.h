#ifndef X86_CORE_BASE_CPU_ADDRESS_INTERFACE_H
#define X86_CORE_BASE_CPU_ADDRESS_INTERFACE_H

#include "x86-core-base/cpu/data_interface.h"

/* Offsets are unsigned modulo the selected address or stack width.
 * Segment selection, limit checks and memory access are caller effects. */
static inline lib_u32 x86_core_base_cpu_address_add(lib_u32 base, lib_u32 delta, lib_u8 bits)
{
    return (base + delta) & x86_core_base_cpu_alu_mask(bits);
}

static inline lib_u32 x86_core_base_cpu_address_indexed(lib_u32 base, lib_u32 index,
    lib_u8 scale, lib_u32 displacement)
{
    return base + (index << scale) + displacement;
}

/* Sign-extend before clearing low bits to round negative bit indices
 * down to the containing word. The displacement wraps at 32 bits. */
static inline lib_u32 x86_core_base_cpu_address_bit_delta(lib_u32 index, lib_u8 bits)
{
    const lib_i64 aligned = x86_core_base_cpu_data_signed(index, bits) - (index & (bits - 1u));
    return (lib_u32)(aligned / 8);
}

static inline lib_u32 x86_core_base_cpu_address_bit_mask(lib_u32 index, lib_u8 bits)
{
    return 1u << (index & (bits - 1u));
}

static inline lib_u32 x86_core_base_cpu_address_directory(lib_u32 root, lib_u32 linear)
{
    return (root & ~4095u) | ((linear >> 22u) * 4u);
}

static inline lib_u32 x86_core_base_cpu_address_table(lib_u32 entry, lib_u32 linear)
{
    return (entry & ~4095u) | (((linear >> 12u) & 1023u) * 4u);
}

static inline lib_u32 x86_core_base_cpu_address_offset(lib_u32 linear)
{
    return linear & 4095u;
}

static inline lib_u32 x86_core_base_cpu_address_physical(lib_u32 entry, lib_u32 linear, lib_u32 mask)
{
    return (entry & ~mask) | (linear & mask);
}

#endif
