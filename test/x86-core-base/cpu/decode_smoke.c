#include "lib/types/test_interface.h"
#include "x86-core-base/cpu/decode_interface.h"

int main(void)
{
    for (lib_u32 m = 0u; m < 256u; ++m) {
        for (lib_u32 s = 0u; s < 256u; ++s) {
            lib_u8 code[] = {(lib_u8)m, (lib_u8)s};
            x86_decode_operand op;
            const lib_bool sib = m < 192u && (m & 7u) == 4u;
            lib_test_assert(x86_decode_operand_header(code, 1u, 4u, LIB_FALSE, &op) == !sib);
            lib_test_assert(x86_decode_operand_header(code, 2u, 4u, LIB_FALSE, &op));
            lib_test_assert(op.length == 1u + sib && op.modrm == m);
            if (m >= 192u) continue;
            lib_u32 base = (sib ? s : m) & 7u;
            const lib_bool absolute = m < 64u && base == 5u;
            lib_test_assert(op.ea.base == (absolute ? X86_DECODE_NONE : base));
            lib_test_assert(op.ea.displacement == (absolute || m >= 128u ? 4u : m >= 64u));
            const lib_u32 index = (s >> 3u) & 7u;
            lib_test_assert(op.ea.index == (sib && index != 4u ? index : X86_DECODE_NONE));
            lib_test_assert(op.ea.scale == (sib ? s >> 6u : 0u));
        }
    }
    x86_decode_ea bp = x86_decode_address(0x42u, 0u, 2u);
    lib_test_assert(bp.base == 5u && bp.index == 6u);
    lib_test_assert(x86_decode_offset(bp, 1u, 1u, 0xfdu, 2u) == 65535u);
    lib_test_assert(x86_decode_address(6u, 0u, 2u).base == X86_DECODE_NONE);
    return 0;
}
