#include "lib/types/test_interface.h"
#include "x86-core-base/cpu/data_interface.h"

int main(void)
{
    for (lib_u32 i = 0; i < 65536u; ++i) {
        const lib_u32 v = 0xa55a0000u | i;
        const lib_u32 low = i % 256u;
        lib_test_assert(x86_core_base_cpu_data_field(v, 8u, 8u) == i / 256u);
        lib_test_assert(x86_core_base_cpu_data_field(v, 0u, 16u) == i);
        lib_test_assert(x86_core_base_cpu_data_signed(v, 8u) == (lib_i32)low - (low >= 128u ? 256 : 0));
        lib_test_assert(x86_core_base_cpu_data_signed(v, 16u) == (lib_i32)i - (i >= 32768u ? 65536 : 0));
        lib_test_assert(x86_core_base_cpu_data_high_sign(v, 16u) == (i >= 32768u ? 65535u : 0u));
        lib_test_assert(x86_core_base_cpu_data_sahf(v, (lib_u8)(i / 256u)) ==
            ((v & 0xffffff2au) | ((i / 256u) & 0xd5u)));
        lib_test_assert(x86_core_base_cpu_data_lahf(v) == (low | 2u));
        lib_test_assert(x86_core_base_cpu_data_salc(v) == (i % 2u ? 255u : 0u));
    }
    lib_test_assert(x86_core_base_cpu_data_signed(0x80000000u, 32u) == -2147483647 - 1);
    lib_test_assert(x86_core_base_cpu_data_high_sign(0x80000000u, 32u) == 0xffffffffu);
    lib_test_assert(x86_core_base_cpu_data_high_sign(0x7fffffffu, 32u) == 0u);
    lib_test_assert(x86_core_base_cpu_data_swap32(0x12345678u) == 0x78563412u);
    return 0;
}
