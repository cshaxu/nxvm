#include "lib/types/test_interface.h"
#include "x86-core-base/cpu/decode_interface.h"

int main(void)
{
    for (lib_u32 m = 0u; m < 256u; ++m) {
        for (lib_u32 s = 0u; s < 256u; ++s) {
            lib_u8 code[] = {(lib_u8)m, (lib_u8)s};
            x86_core_base_cpu_decode_operand op;
            const lib_bool sib = m < 192u && (m & 7u) == 4u;
            lib_test_assert(x86_core_base_cpu_decode_operand_header(code, 1u, 4u, LIB_FALSE, &op) == !sib);
            lib_test_assert(x86_core_base_cpu_decode_operand_header(code, 2u, 4u, LIB_FALSE, &op));
            lib_test_assert(op.length == 1u + sib && op.modrm == m);
            if (m >= 192u) continue;
            lib_u32 base = (sib ? s : m) & 7u;
            const lib_bool absolute = m < 64u && base == 5u;
            lib_test_assert(op.ea.base == (absolute ? X86_CORE_BASE_CPU_DECODE_NONE : base));
            lib_test_assert(op.ea.displacement == (absolute || m >= 128u ? 4u : m >= 64u));
            const lib_u32 index = (s >> 3u) & 7u;
            lib_test_assert(op.ea.index == (sib && index != 4u ? index : X86_CORE_BASE_CPU_DECODE_NONE));
            lib_test_assert(op.ea.scale == (sib ? s >> 6u : 0u));
        }
    }
    for (lib_u8 group = 0u; group < 8u; ++group) {
        const lib_u8 modrm = (lib_u8)(0xc0u | (group << 3u));
        lib_test_assert(x86_core_base_cpu_decode_immediate_bytes(0xf6u, 0u, modrm,
            4u, 2u) == (group < 2u ? 1u : 0u));
        lib_test_assert(x86_core_base_cpu_decode_immediate_bytes(0xf7u, 0u, modrm,
            4u, 2u) == (group < 2u ? 4u : 0u));
    }
    x86_core_base_cpu_decode_ea bp = x86_core_base_cpu_decode_address(0x42u, 0u, 2u);
    lib_test_assert(bp.base == 5u && bp.index == 6u);
    lib_test_assert(x86_core_base_cpu_decode_offset(bp, 1u, 1u, 0xfdu, 2u) == 65535u);
    lib_test_assert(x86_core_base_cpu_decode_address(6u, 0u, 2u).base == X86_CORE_BASE_CPU_DECODE_NONE);
    static const lib_u8 full[] = {0x26,0x66,0x0f,0xa4,0x44,0x8d,0xfc,0x07};
    x86_core_base_cpu_decode_instruction d;
    for (lib_u32 n = 0; n <= sizeof(full); ++n) {
        const lib_bool ok = x86_core_base_cpu_decode_head(&d, full, n, LIB_TRUE, LIB_TRUE, LIB_FALSE, LIB_TRUE) &&
            x86_core_base_cpu_decode_body(&d, full, n, LIB_FALSE, LIB_FALSE, LIB_FALSE, 0u);
        lib_test_assert(ok == (n == sizeof(full)));
    }
    lib_test_assert(d.extended && d.segment == 0x26u && d.wide == 2u && d.address == 4u);
    lib_test_assert(d.length == 8u && d.immediate_at == 7u && d.displacement_at == 6u);
    lib_test_assert(d.operand.ea.base == 5u && d.operand.ea.index == 1u);
    static const lib_u8 long_form[16] = {
        0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0xeb,0
    };
    lib_test_assert(x86_core_base_cpu_decode_head(&d, long_form, 16u, LIB_TRUE, LIB_TRUE, LIB_FALSE, LIB_TRUE));
    lib_test_assert(!x86_core_base_cpu_decode_body(&d, long_form, 16u, LIB_FALSE, LIB_FALSE, LIB_FALSE, 0u));
    return 0;
}
