#ifndef X86_CORE_BASE_CPU_ALU_INTERFACE_H
#define X86_CORE_BASE_CPU_ALU_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Unsigned operands already narrowed to 8, 16 or 32 bits. Borrow and
 * carry inputs are single bits. Each operation returns its defined bits
 * only. The caller owns preserved bits and undefined-bit policy. */
enum {
    X86_CORE_BASE_CPU_ALU_CF = 1u, X86_CORE_BASE_CPU_ALU_PF = 4u, X86_CORE_BASE_CPU_ALU_AF = 16u,
    X86_CORE_BASE_CPU_ALU_ZF = 64u, X86_CORE_BASE_CPU_ALU_SF = 128u, X86_CORE_BASE_CPU_ALU_OF = 2048u,
    X86_CORE_BASE_CPU_ALU_SZP = X86_CORE_BASE_CPU_ALU_SF | X86_CORE_BASE_CPU_ALU_ZF | X86_CORE_BASE_CPU_ALU_PF,
    X86_CORE_BASE_CPU_ALU_LOGIC = X86_CORE_BASE_CPU_ALU_SZP | X86_CORE_BASE_CPU_ALU_OF | X86_CORE_BASE_CPU_ALU_CF,
    X86_CORE_BASE_CPU_ALU_ALL = X86_CORE_BASE_CPU_ALU_LOGIC | X86_CORE_BASE_CPU_ALU_AF,
    X86_CORE_BASE_CPU_ALU_STEP = X86_CORE_BASE_CPU_ALU_ALL ^ X86_CORE_BASE_CPU_ALU_CF
};

typedef struct x86_core_base_cpu_alu_result {
    lib_u32 value;
    lib_u32 flags;
} x86_core_base_cpu_alu_result;

static inline lib_u32 x86_core_base_cpu_alu_mask(lib_u8 bits)
{
    return LIB_UINT32_MAX >> (32u - bits);
}

static inline lib_u32 x86_core_base_cpu_alu_szp(lib_u32 value, lib_u8 bits)
{
    const lib_u32 folded = (value ^ (value >> 4u)) & 15u;
    return (((0x9669u >> folded) & 1u) << 2u) |
        (value ? 0u : X86_CORE_BASE_CPU_ALU_ZF) | ((value >> (bits - 8u)) & X86_CORE_BASE_CPU_ALU_SF);
}

static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_arithmetic(lib_u32 a, lib_u32 b,
    lib_u32 carry, lib_u8 bits, lib_bool subtract)
{
    const lib_u32 mask = x86_core_base_cpu_alu_mask(bits);
    const lib_u32 rhs = subtract ? (mask ^ b) : b;
    const lib_u64 wide = (lib_u64)a + rhs + (subtract ? 1u - carry : carry);
    const lib_u32 value = (lib_u32)wide & mask;
    const lib_u32 overflow = (a ^ value) & (rhs ^ value);
    const lib_u32 flags = x86_core_base_cpu_alu_szp(value, bits) |
        ((a ^ b ^ value) & X86_CORE_BASE_CPU_ALU_AF) |
        ((overflow >> (bits - 1u)) << 11u) |
        ((lib_u32)(wide >> bits) ^ (lib_u32)subtract);
    return (x86_core_base_cpu_alu_result){value, flags};
}

/* INC and DEC leave carry untouched. */
static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_step(lib_u32 value, lib_u8 bits, lib_bool decrement)
{
    x86_core_base_cpu_alu_result out = x86_core_base_cpu_alu_arithmetic(value, 1u, 0u, bits, decrement);
    out.flags &= X86_CORE_BASE_CPU_ALU_STEP;
    return out;
}

static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_and(lib_u32 a, lib_u32 b, lib_u8 bits)
{
    return (x86_core_base_cpu_alu_result){a & b, x86_core_base_cpu_alu_szp(a & b, bits)};
}

static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_or(lib_u32 a, lib_u32 b, lib_u8 bits)
{
    return (x86_core_base_cpu_alu_result){a | b, x86_core_base_cpu_alu_szp(a | b, bits)};
}

static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_xor(lib_u32 a, lib_u32 b, lib_u8 bits)
{
    return (x86_core_base_cpu_alu_result){a ^ b, x86_core_base_cpu_alu_szp(a ^ b, bits)};
}

static inline lib_u32 x86_core_base_cpu_alu_not(lib_u32 value, lib_u8 bits)
{
    return value ^ x86_core_base_cpu_alu_mask(bits);
}

#endif
