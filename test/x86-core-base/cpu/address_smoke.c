#include "lib/types/test_interface.h"
#include "x86-core-base/cpu/address_interface.h"

int main(void)
{
    lib_test_assert(x86_core_base_cpu_address_add(0xffffu, 1u, 16u) == 0u);
    lib_test_assert(x86_core_base_cpu_address_add(1u, 0u - 2u, 16u) == 65535u);
    lib_test_assert(x86_core_base_cpu_address_add(0u, 0u - 4u, 32u) == 0xfffffffcu);
    for (lib_u8 scale = 0; scale < 4u; ++scale) {
        lib_test_assert(x86_core_base_cpu_address_indexed(128u, 3u, scale, 0xffffff80u) == (3u << scale));
        lib_test_assert(x86_core_base_cpu_address_indexed(0xffffffffu, 0u, scale, 127u) == 126u);
    }
    for (lib_i32 i = -32768; i < 32768; ++i) {
        for (lib_u8 bits = 16; bits <= 32; bits *= 2u) {
            const lib_u32 index = (lib_u32)i;
            const lib_i32 element = i / bits - (i % bits < 0);
            lib_test_assert(x86_core_base_cpu_address_bit_delta(index, bits) == (lib_u32)(element * (bits / 8)));
            lib_test_assert(x86_core_base_cpu_address_bit_mask(index, bits) == (1u << (i - element * bits)));
        }
    }
    lib_test_assert(x86_core_base_cpu_address_bit_delta(0x80000000u, 32u) == 0xf0000000u);
    lib_test_assert(x86_core_base_cpu_address_directory(0x12345fffu, 0u) == 0x12345000u);
    lib_test_assert(x86_core_base_cpu_address_directory(0x12345000u, 0xffffffffu) == 0x12345ffcu);
    lib_test_assert(x86_core_base_cpu_address_table(0xfffu, 0x003fffffu) == 4092u);
    lib_test_assert(x86_core_base_cpu_address_table(0xfffu, 0x00400000u) == 0u);
    lib_test_assert(x86_core_base_cpu_address_offset(0x1000u) == 0u);
    lib_test_assert(x86_core_base_cpu_address_physical(0x00555063u, 0x2fffu, 4095u) == 0x00555fffu);
    lib_test_assert(x86_core_base_cpu_address_physical(0x008000e3u, 0x123456u, 0x3fffffu) == 0x00923456u);
    return 0;
}
