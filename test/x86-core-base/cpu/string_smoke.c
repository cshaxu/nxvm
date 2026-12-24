#include "lib/types/test_interface.h"
#include "x86-core-base/cpu/string_interface.h"

int main(void)
{
    for (lib_u8 bits = 16u; bits <= 32u; bits *= 2u) {
        const lib_u32 last = bits == 16u ? 65535u : 0xffffffffu;
        for (lib_u8 bytes = 1u; bytes <= 4u; bytes *= 2u) {
            lib_test_assert(x86_core_base_cpu_string_index(last, bytes, bits, LIB_FALSE) == bytes - 1u);
            lib_test_assert(x86_core_base_cpu_string_index(0u, bytes, bits, LIB_TRUE) == last - bytes + 1u);
        }
        lib_test_assert(x86_core_base_cpu_string_remaining(1u, bits) == 0u);
        lib_test_assert(x86_core_base_cpu_string_remaining(last, bits) == last - 1u);
    }
    for (lib_u32 flags = 0; flags < 256; ++flags) {
        const lib_bool zero = flags / 64u % 2u;
        lib_test_assert(x86_core_base_cpu_string_match(flags, LIB_TRUE) == zero);
        lib_test_assert(x86_core_base_cpu_string_match(flags, LIB_FALSE) == !zero);
        lib_test_assert(x86_core_base_cpu_string_repeat(1u, zero) == zero);
        lib_test_assert(!x86_core_base_cpu_string_repeat(0u, zero));
    }
    return 0;
}
