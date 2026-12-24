#include "lib/types/test_interface.h"
#include "x86-core-base/cpu/control_interface.h"

static void x86_core_base_test_cpu_predicates(lib_u32 n)
{
    const lib_bool c = (n & 1u) != 0u, p = (n & 2u) != 0u;
    const lib_bool z = (n & 4u) != 0u, s = (n & 8u) != 0u, o = (n & 16u) != 0u;
    const lib_u32 flags = c | (p << 2u) | (z << 6u) | (s << 7u) | (o << 11u);
    const lib_bool expected[] = {o, !o, c, !c, z, !z, c || z, !c && !z,
        s, !s, p, !p, s != o, s == o, z || s != o, !z && s == o};
    for (lib_u8 i = 0; i < 16; ++i) {
        lib_test_assert(x86_core_base_cpu_control_condition(flags, 0x70u + i) == expected[i]);
        lib_test_assert(x86_core_base_cpu_control_condition(flags | 0x612u, 0x90u + i) == expected[i]);
    }
}

int main(void)
{
    for (lib_u32 n = 0; n < 32; ++n) x86_core_base_test_cpu_predicates(n);
    lib_test_assert(x86_core_base_cpu_control_relative(1u, 0x80u, 8u, 16u) == 0xff81u);
    lib_test_assert(x86_core_base_cpu_control_relative(0xffffu, 1u, 16u, 16u) == 0u);
    lib_test_assert(x86_core_base_cpu_control_relative(0u, 0x8000u, 16u, 32u) == 0xffff8000u);
    lib_test_assert(x86_core_base_cpu_control_relative(0xffffffffu, 1u, 32u, 32u) == 0u);
    lib_test_assert(x86_core_base_cpu_control_loop(0x10000u, 16u, 0u, 0xe3u).taken);
    lib_test_assert(!x86_core_base_cpu_control_loop(0x10000u, 32u, 0u, 0xe3u).taken);
    lib_test_assert(x86_core_base_cpu_control_loop(0u, 16u, 0u, 0xe2u).count == 65535u);
    lib_test_assert(x86_core_base_cpu_control_loop(0u, 32u, 0u, 0xe2u).count == 0xffffffffu);
    lib_test_assert(!x86_core_base_cpu_control_loop(1u, 16u, 0u, 0xe2u).taken);
    lib_test_assert(!x86_core_base_cpu_control_loop(2u, 32u, 64u, 0xe0u).taken);
    lib_test_assert(x86_core_base_cpu_control_loop(2u, 32u, 64u, 0xe1u).taken);
    return 0;
}
