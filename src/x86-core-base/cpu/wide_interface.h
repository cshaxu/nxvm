#ifndef X86_CORE_BASE_CPU_WIDE_INTERFACE_H
#define X86_CORE_BASE_CPU_WIDE_INTERFACE_H

#include "x86-core-base/cpu/data_interface.h"

typedef struct x86_core_base_cpu_alu_product {
    lib_u64 value;
    lib_bool overflow;
} x86_core_base_cpu_alu_product;

typedef struct x86_core_base_cpu_alu_division {
    lib_u32 quotient;
    lib_u32 remainder;
    lib_bool valid;
} x86_core_base_cpu_alu_division;

static inline x86_core_base_cpu_alu_product x86_core_base_cpu_alu_multiply(lib_u32 a, lib_u32 b,
    lib_u8 bits, lib_bool is_signed)
{
    if (is_signed) {
        const lib_i64 product = x86_core_base_cpu_data_signed(a, bits) * x86_core_base_cpu_data_signed(b, bits);
        const lib_i64 limit = (lib_i64)1 << (bits - 1u);
        const lib_u64 mask = ~(lib_u64)0 >> (64u - 2u * bits);
        return (x86_core_base_cpu_alu_product){(lib_u64)product & mask, product < -limit || product >= limit};
    }
    const lib_u64 product = (lib_u64)a * b;
    return (x86_core_base_cpu_alu_product){product, product > x86_core_base_cpu_alu_mask(bits)};
}

/* Unsigned magnitudes also handle the most-negative dividend divided by
 * -1 without host overflow. A valid remainder has the dividend's sign. */
static inline x86_core_base_cpu_alu_division x86_core_base_cpu_alu_divide(lib_u64 dividend, lib_u32 divisor,
    lib_u8 bits, lib_bool is_signed)
{
    if (!divisor) return (x86_core_base_cpu_alu_division){0};
    const lib_u32 mask = x86_core_base_cpu_alu_mask(bits);
    const lib_bool negative = is_signed && (dividend >> (2u * bits - 1u));
    const lib_bool reverse = is_signed && (divisor >> (bits - 1u));
    const lib_bool minus = negative != reverse;
    if (negative) dividend = (0u - dividend) & (~(lib_u64)0 >> (64u - 2u * bits));
    if (reverse) divisor = (0u - divisor) & mask;
    const lib_u64 quotient = dividend / divisor;
    const lib_u32 limit = is_signed ? (mask >> 1u) + (lib_u32)minus : mask;
    if (quotient > limit) return (x86_core_base_cpu_alu_division){0};
    const lib_u32 remainder = (lib_u32)(dividend % divisor);
    return (x86_core_base_cpu_alu_division){
        minus ? (0u - (lib_u32)quotient) & mask : (lib_u32)quotient,
        negative ? (0u - remainder) & mask : remainder, LIB_TRUE};
}

#endif
