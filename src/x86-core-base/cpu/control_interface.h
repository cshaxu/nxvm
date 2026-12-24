#ifndef X86_CORE_BASE_CPU_CONTROL_INTERFACE_H
#define X86_CORE_BASE_CPU_CONTROL_INTERFACE_H

#include "x86-core-base/cpu/address_interface.h"

/* The low nibble is shared by short and near Jcc and SETcc.
 * Adjacent condition codes invert the same predicate. */
static inline lib_bool x86_core_base_cpu_control_condition(lib_u32 flags, lib_u8 code)
{
    const lib_bool less = ((flags & X86_CORE_BASE_CPU_ALU_SF) != 0u) != ((flags & X86_CORE_BASE_CPU_ALU_OF) != 0u);
    lib_bool value;
    switch ((code >> 1u) & 7u) {
    case 0u: value = (flags & X86_CORE_BASE_CPU_ALU_OF) != 0u; break;
    case 1u: value = (flags & X86_CORE_BASE_CPU_ALU_CF) != 0u; break;
    case 2u: value = (flags & X86_CORE_BASE_CPU_ALU_ZF) != 0u; break;
    case 3u: value = (flags & (X86_CORE_BASE_CPU_ALU_CF | X86_CORE_BASE_CPU_ALU_ZF)) != 0u; break;
    case 4u: value = (flags & X86_CORE_BASE_CPU_ALU_SF) != 0u; break;
    case 5u: value = (flags & X86_CORE_BASE_CPU_ALU_PF) != 0u; break;
    case 6u: value = less; break;
    default: value = (flags & X86_CORE_BASE_CPU_ALU_ZF) != 0u || less; break;
    }
    return value ^ (code & 1u);
}

static inline lib_u32 x86_core_base_cpu_control_relative(lib_u32 next, lib_u32 displacement,
    lib_u8 displacement_bits, lib_u8 ip_bits)
{
    return x86_core_base_cpu_address_add(next, (lib_u32)x86_core_base_cpu_data_signed(displacement, displacement_bits), ip_bits);
}

typedef struct x86_core_base_cpu_control_loop_result {
    lib_u32 count;
    lib_bool taken;
} x86_core_base_cpu_control_loop_result;

/* E0..E3. The count width is independent of the near target width. */
static inline x86_core_base_cpu_control_loop_result x86_core_base_cpu_control_loop(lib_u32 count,
    lib_u8 bits, lib_u32 flags, lib_u8 opcode)
{
    if (opcode == 0xe3u) {
        count &= x86_core_base_cpu_alu_mask(bits);
        return (x86_core_base_cpu_control_loop_result){count, count == 0u};
    }
    count = x86_core_base_cpu_address_add(count, LIB_UINT32_MAX, bits);
    const lib_bool zero = (flags & X86_CORE_BASE_CPU_ALU_ZF) != 0u;
    return (x86_core_base_cpu_control_loop_result){count,
        count != 0u && (opcode == 0xe2u || (opcode == 0xe1u) == zero)};
}

#endif
