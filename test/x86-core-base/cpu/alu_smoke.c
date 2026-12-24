#include "lib/types/test_interface.h"
#include "x86-core-base/cpu/alu_interface.h"
#include "x86-core-base/cpu/shift_interface.h"
#include "x86-core-base/cpu/wide_interface.h"

/* Independent byte oracles. Use signed range tests for overflow and
 * repeated one-bit steps for the effective count, including 32..255. */
static lib_u32 x86_core_base_test_cpu_szp(lib_u32 value)
{
    lib_u32 parity = 1u;
    for (lib_u32 bit = 0; bit < 8u; ++bit) parity ^= (value >> bit) & 1u;
    return (value & 128u) | (value ? 0u : 64u) | (parity << 2u);
}

static void x86_core_base_test_cpu_check_math(lib_u32 a, lib_u32 b, lib_u32 carry, lib_bool subtract)
{
    const lib_i32 left = a < 128u ? (lib_i32)a : (lib_i32)a - 256;
    const lib_i32 right = b < 128u ? (lib_i32)b : (lib_i32)b - 256;
    const lib_i32 sign = subtract ? -1 : 1;
    const lib_i32 sum = left + sign * (right + (lib_i32)carry);
    const lib_i32 raw = (lib_i32)a + sign * (lib_i32)(b + carry);
    const lib_i32 low = (lib_i32)(a % 16u) + sign * (lib_i32)(b % 16u + carry);
    const lib_u32 value = (lib_u8)raw;
    const lib_u32 flags = x86_core_base_test_cpu_szp(value) | (raw < 0 || raw > 255) |
        (low < 0 || low > 15 ? 16u : 0u) | (sum < -128 || sum > 127 ? 2048u : 0u);
    const x86_core_base_cpu_alu_result out = x86_core_base_cpu_alu_arithmetic(a, b, carry, 8u, subtract);
    lib_test_assert(out.value == value && out.flags == flags);
}

static void x86_core_base_test_cpu_check_shifts(lib_u32 a, lib_u8 count)
{
    lib_u32 left = a, right = a, sign = a, ring = a + 256u;
    for (lib_u32 i = 0; i < count; ++i) {
        left = (left * 2u) % 256u;
        right /= 2u;
        sign = sign / 2u + (sign & 128u);
        ring = ring / 2u + (ring % 2u) * 256u;
    }
    lib_test_assert(x86_core_base_cpu_alu_shift(a, 8u, count, X86_CORE_BASE_CPU_ALU_LEFT).value == left);
    lib_test_assert(x86_core_base_cpu_alu_shift(a, 8u, count, X86_CORE_BASE_CPU_ALU_RIGHT).value == right);
    lib_test_assert(x86_core_base_cpu_alu_shift(a, 8u, count, X86_CORE_BASE_CPU_ALU_ARITHMETIC).value == sign);
    const x86_core_base_cpu_alu_result out = x86_core_base_cpu_alu_rotate(a, 8u, count, LIB_TRUE, LIB_TRUE, 1u);
    lib_test_assert(out.value == ring % 256u && (out.flags & 1u) == ring / 256u);
}

static void x86_core_base_test_cpu_check_byte(lib_u32 a, lib_u32 b)
{
    for (lib_u32 carry = 0; carry <= 1u; ++carry) {
        x86_core_base_test_cpu_check_math(a, b, carry, LIB_FALSE);
        x86_core_base_test_cpu_check_math(a, b, carry, LIB_TRUE);
    }
    const x86_core_base_cpu_alu_result both = x86_core_base_cpu_alu_and(a, b, 8u);
    const x86_core_base_cpu_alu_result either = x86_core_base_cpu_alu_or(a, b, 8u);
    const x86_core_base_cpu_alu_result diff = x86_core_base_cpu_alu_xor(a, b, 8u);
    lib_test_assert(both.value == (a & b) && both.flags == x86_core_base_test_cpu_szp(a & b));
    lib_test_assert(either.value == (a | b) && either.flags == x86_core_base_test_cpu_szp(a | b));
    lib_test_assert(diff.value == (a ^ b) && diff.flags == x86_core_base_test_cpu_szp(a ^ b));
    const x86_core_base_cpu_alu_product product = x86_core_base_cpu_alu_multiply(a, b, 8u, LIB_FALSE);
    lib_test_assert(product.value == a * b && product.overflow == (a * b > 255u));
    if (b) x86_core_base_test_cpu_check_shifts(a, (lib_u8)b);
}

int main(void)
{
    for (lib_u32 a = 0; a <= 255u; ++a) {
        for (lib_u32 b = 0; b <= 255u; ++b) x86_core_base_test_cpu_check_byte(a, b);
    }
    for (lib_u8 bits = 8u; bits <= 32u; bits *= 2u) {
        const lib_u32 sign = 1u << (bits - 1u);
        const lib_u32 mask = sign + (sign - 1u);
        lib_test_assert(x86_core_base_cpu_alu_step(1u, bits, LIB_TRUE).flags == 0x44u);
        lib_test_assert(x86_core_base_cpu_alu_step(sign, bits, LIB_TRUE).flags == (bits == 8u ? 0x810u : 0x814u));
        lib_test_assert(x86_core_base_cpu_alu_step(sign - 1u, bits, LIB_FALSE).value == sign);
        lib_test_assert(x86_core_base_cpu_alu_not(sign, bits) == sign - 1u);
        lib_test_assert(x86_core_base_cpu_alu_multiply(sign, mask, bits, LIB_TRUE).overflow);
        lib_test_assert(!x86_core_base_cpu_alu_divide(1u, 0u, bits, LIB_FALSE).valid);
        lib_test_assert(!x86_core_base_cpu_alu_divide((lib_u64)sign << bits, mask, bits, LIB_TRUE).valid);
        const x86_core_base_cpu_alu_division div = x86_core_base_cpu_alu_divide(((lib_u64)mask << bits) | sign,
            1u, bits, LIB_TRUE);
        lib_test_assert(div.valid && div.quotient == sign && !div.remainder);
        lib_test_assert(x86_core_base_cpu_alu_scan(sign, LIB_TRUE) == bits - 1u);
        lib_test_assert(x86_core_base_cpu_alu_bit(mask, sign, X86_CORE_BASE_CPU_ALU_RESET_BIT).value == sign - 1u);
        if (bits >= 16u)
            lib_test_assert(x86_core_base_cpu_alu_double_shift(sign, sign, bits, 1u, LIB_FALSE).value == 1u);
    }
    return 0;
}
