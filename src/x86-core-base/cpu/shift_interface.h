#ifndef X86_CORE_BASE_CPU_SHIFT_INTERFACE_H
#define X86_CORE_BASE_CPU_SHIFT_INTERFACE_H

#include "x86-core-base/cpu/alu_interface.h"

/* Width and effective count come from the caller. Undefined flags and
 * the count-zero no-op stay with the historical model. */
typedef enum {
    X86_CORE_BASE_CPU_ALU_LEFT, X86_CORE_BASE_CPU_ALU_RIGHT, X86_CORE_BASE_CPU_ALU_ARITHMETIC
} x86_core_base_cpu_alu_direction;

static inline lib_u32 x86_core_base_cpu_alu_shift_flags(lib_u32 carry, lib_bool overflow)
{
    return carry | (overflow ? X86_CORE_BASE_CPU_ALU_OF : 0u);
}

/* A rotate through carry extends the ring by one bit. */
static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_rotate(lib_u32 value, lib_u8 bits,
    lib_u8 count, lib_bool right, lib_bool extended, lib_u32 carry)
{
    const lib_u8 width = bits + (extended ? 1u : 0u);
    const lib_u8 distance = count % width;
    lib_u64 ring = value;
    if (extended) ring |= (lib_u64)carry << bits;
    if (distance) {
        const lib_u8 left = right ? width - distance : distance;
        ring = (ring << left) | (ring >> (width - left));
    }
    value = (lib_u32)ring & x86_core_base_cpu_alu_mask(bits);
    const lib_u32 high = value >> (bits - 1u);
    const lib_u32 next = extended ? (lib_u32)(ring >> bits) & 1u :
        (right ? high : value & 1u);
    const lib_u32 other = right ? (value >> (bits - 2u)) & 1u : next;
    return (x86_core_base_cpu_alu_result){value, x86_core_base_cpu_alu_shift_flags(next, high != other)};
}

/* Nonzero counts up to 255. Never shift a host word by its width. */
static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_shift(lib_u32 value, lib_u8 bits,
    lib_u8 count, x86_core_base_cpu_alu_direction kind)
{
    const lib_u32 mask = x86_core_base_cpu_alu_mask(bits);
    const lib_bool sign = (value >> (bits - 1u)) != 0u;
    lib_u32 carry;
    lib_bool overflow;
    if (kind == X86_CORE_BASE_CPU_ALU_LEFT) {
        carry = count <= bits ? (value >> (bits - count)) & 1u : 0u;
        value = count < bits ? (value << count) & mask : 0u;
        overflow = (value >> (bits - 1u)) != carry;
    } else {
        const lib_bool fill = kind == X86_CORE_BASE_CPU_ALU_ARITHMETIC && sign;
        carry = count <= bits ? (value >> (count - 1u)) & 1u : (lib_u32)fill;
        value = count < bits ? value >> count : 0u;
        if (fill) value |= count < bits ? mask ^ (mask >> count) : mask;
        overflow = kind == X86_CORE_BASE_CPU_ALU_RIGHT && sign;
    }
    return (x86_core_base_cpu_alu_result){value, x86_core_base_cpu_alu_szp(value, bits) |
        x86_core_base_cpu_alu_shift_flags(carry, overflow)};
}

/* Double shifts admit 1..bits, with a count of 32 already masked out. */
static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_double_shift(lib_u32 dest, lib_u32 src,
    lib_u8 bits, lib_u8 count, lib_bool right)
{
    const lib_u32 carry = (dest >> (right ? count - 1u : (lib_u32)bits - count)) & 1u;
    const lib_u32 value = (right ?
        (dest >> count) | (src << (bits - count)) :
        (dest << count) | (src >> (bits - count))) & x86_core_base_cpu_alu_mask(bits);
    return (x86_core_base_cpu_alu_result){value, x86_core_base_cpu_alu_szp(value, bits) |
        x86_core_base_cpu_alu_shift_flags(carry, ((value ^ dest) >> (bits - 1u)) != 0u)};
}

/* The caller handles the zero-input no-write case. */
static inline lib_u32 x86_core_base_cpu_alu_scan(lib_u32 value, lib_bool forward)
{
    lib_u32 index = 0u;
    if (forward) value &= 0u - value;
    if (value >> 16u) {
        value >>= 16u;
        index += 16u;
    }
    if (value >> 8u) {
        value >>= 8u;
        index += 8u;
    }
    if (value >> 4u) {
        value >>= 4u;
        index += 4u;
    }
    if (value >> 2u) {
        value >>= 2u;
        index += 2u;
    }
    return index + (value >> 1u);
}

typedef enum {
    X86_CORE_BASE_CPU_ALU_TEST_BIT, X86_CORE_BASE_CPU_ALU_COMPLEMENT_BIT, X86_CORE_BASE_CPU_ALU_RESET_BIT, X86_CORE_BASE_CPU_ALU_SET_BIT
} x86_core_base_cpu_alu_bit_action;

static inline x86_core_base_cpu_alu_result x86_core_base_cpu_alu_bit(lib_u32 value, lib_u32 mask,
    x86_core_base_cpu_alu_bit_action action)
{
    const lib_u32 carry = (value & mask) != 0u;
    switch (action) {
    case X86_CORE_BASE_CPU_ALU_COMPLEMENT_BIT: value ^= mask; break;
    case X86_CORE_BASE_CPU_ALU_RESET_BIT: value &= ~mask; break;
    case X86_CORE_BASE_CPU_ALU_SET_BIT: value |= mask; break;
    case X86_CORE_BASE_CPU_ALU_TEST_BIT: break;
    }
    return (x86_core_base_cpu_alu_result){value, carry};
}

#endif
