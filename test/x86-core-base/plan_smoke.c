#include "lib/types/test_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"

int main(void)
{
    x86_core_base_region page = {0xfffff000u, 4096u, 8192u, LIB_FALSE, LIB_NULL, LIB_FALSE};
    x86_core_base_plan plan = {0};
    lib_test_assert(!x86_core_base_plan_valid(&plan));
    plan.memory = x86_core_base_machine_memory_map_create(8192u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    lib_test_assert(plan.memory != LIB_NULL);
    lib_test_assert(!x86_core_base_plan_valid(&plan));
    plan.ticks_per_second = 25000000u;

    lib_test_assert(x86_core_base_plan_valid(&plan));
    plan.cs_base = 0xffff0000u;
    plan.ip = 0xfff0u;
    lib_test_assert(x86_core_base_plan_valid(&plan));
    plan.cs_base = 0xffff0010u;
    lib_test_assert(!x86_core_base_plan_valid(&plan));
    lib_test_assert(x86_core_base_machine_memory_map_revision(plan.memory) == 0u);
    x86_core_base_machine_memory_freeze_mappings(plan.memory);
    lib_test_assert(x86_core_base_machine_memory_map_revision(plan.memory) != 0u);
    const x86_core_base_region range = x86_core_base_machine_memory_map_next(plan.memory, 0u);
    lib_test_assert(range.bytes == 8192u && range.writable &&
        x86_core_base_machine_memory_map_next(plan.memory, range.bytes).bytes == 0u);
    lib_test_assert(x86_core_base_region_valid(&page));
    page.track_dirty = LIB_TRUE;
    lib_test_assert(!x86_core_base_region_valid(&page));
    page.writable = LIB_TRUE;
    lib_test_assert(x86_core_base_region_valid(&page));
    page.parity_map = plan.memory;
    lib_test_assert(!x86_core_base_region_valid(&page));
    page.parity_map = LIB_NULL;
    page.writable = LIB_FALSE;
    page.track_dirty = LIB_FALSE;
    page.bytes = 8192u;
    lib_test_assert(!x86_core_base_region_valid(&page));
    page.bytes = 4096u;
    ++page.backing;
    lib_test_assert(!x86_core_base_region_valid(&page));
    page.backing = 0u;
    lib_test_assert(x86_core_base_region_valid(&page));
    page.writable = LIB_TRUE;
    lib_test_assert(!x86_core_base_region_valid(&page));
    x86_core_base_machine_memory_map_destroy(plan.memory);
    return 0;
}
