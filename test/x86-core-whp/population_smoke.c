#include "lib/types/test_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include "x86-core-whp/population.h"

int main(void)
{
    x86_core_whp_population state = {.cursor = LIB_UINT64_MAX};
    state.resume_string = LIB_TRUE;
    lib_test_assert(!x86_core_whp_population_due(&state, 0u));
    lib_test_assert(x86_core_whp_population_due(&state, 0u));
    state.due = 2u;
    state.resume_string = LIB_TRUE;
    lib_test_assert(!x86_core_whp_population_due(&state, 1u));
    lib_test_assert(!x86_core_whp_population_due(&state, 1u));
    lib_test_assert(x86_core_whp_population_due(&state, 2u));
    state.due = 0u;

    const lib_u64 frequency = 10000000u;
    const lib_u64 window = frequency / 32u;
    x86_core_whp_population_sample(&state, window, frequency, window);
    lib_test_assert(!state.pressure && !state.refresh);
    x86_core_whp_population_sample(&state, 2u * window, frequency, 2u * window);
    lib_test_assert(state.pressure && !state.refresh);
    x86_core_whp_population_sample(&state, 3u * window, frequency, 0u);
    lib_test_assert(!state.pressure && state.cursor == LIB_UINT64_MAX);
    x86_core_whp_population_sample(&state, 4u * window, frequency, window);
    x86_core_whp_population_sample(&state, 5u * window, frequency, 2u * window);
    lib_test_assert(state.refresh && state.cursor == 0u);
    state.cursor = 4096u;
    x86_core_whp_population_sample(&state, 6u * window, frequency, 3u * window);
    lib_test_assert(state.cursor == 4096u && state.due == 0u);
    x86_core_whp_population_sample(&state, 7u * window, frequency, 3u * window);
    lib_test_assert(state.due == LIB_UINT64_MAX);

    const lib_u32 page = 4096u;
    const lib_u32 span = 2u * 1024u * 1024u;
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(span,
        (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, LIB_NULL, LIB_NULL);
    lib_test_assert(map);
    const x86_core_base_region ram = x86_core_base_machine_memory_map_storage(map);
    x86_core_base_region region = ram;
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, 0u, 7u) == 0u);
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, 0u, 8u) == page);
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, page, 23u) == 2u * page);
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, 0u, LIB_UINT32_MAX) == 512u * 1024u);
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, span - page, 1000u) == page);
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, span, 1000u) == 0u);

    region.writable = LIB_FALSE;
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, 0u, 1000u) == 0u);
    region = ram;
    region.parity_map = map;
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, 0u, 1000u) == 0u);
    region = ram;
    /* A dirty-tracked loan remains ineligible even on a host without tracking. */
    region.track_dirty = LIB_TRUE;
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, 0u, 1000u) == 0u);
    region = ram;
    region.bytes -= page;
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, 0u, 1000u) == 0u);
    region = ram;
    region.bytes += page;
    lib_test_assert(x86_core_whp_population_slice(&ram, &region, 0u, 1000u) == 0u);
    x86_core_base_machine_memory_map_destroy(map);

    /* Synthetic addresses only. No 4 GiB allocation or memory access. */
    const lib_u64 limit = (lib_u64)LIB_UINT32_MAX + 1u;
    const x86_core_base_region large = {0u, limit, page, LIB_TRUE, LIB_NULL, LIB_FALSE};
    region = (x86_core_base_region){0xa0000u, span, large.backing, LIB_TRUE, LIB_NULL, LIB_FALSE};
    lib_test_assert(x86_core_whp_population_slice(&large, &region, region.address, 1000u) == 0u);
    region.address = (lib_u32)(limit - span);
    region.backing = large.backing + region.address;
    lib_test_assert(x86_core_whp_population_slice(&large, &region, limit - page, 1000u) == page);
    lib_test_assert(x86_core_whp_population_slice(&large, &region, limit, 1000u) == 0u);
    return 0;
}
