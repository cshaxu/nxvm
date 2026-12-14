#include "x86-core-base/executor_interface.h"

lib_bool x86_core_region_valid(const x86_core_region *region)
{
    return region != LIB_NULL && region->bytes != 0u &&
        (region->backing != 0u || !region->writable) &&
        (region->parity_map == LIB_NULL || region->writable) &&
        ((region->address | region->bytes | region->backing) & 0xfffu) == 0u &&
        region->bytes - 1u <= LIB_UINT32_MAX - region->address &&
        region->bytes - 1u <= LIB_UPTR_MAX - region->backing;
}

lib_bool x86_core_plan_valid(const x86_core_plan *plan)
{
    lib_u64 end = 0u;
    if (plan == LIB_NULL || plan->regions == LIB_NULL || plan->count == 0u)
        return LIB_FALSE;
    if ((plan->ports.transfer == LIB_NULL) != (plan->ports.complete == LIB_NULL))
        return LIB_FALSE;
    if ((plan->devices.interrupt_pending == LIB_NULL) !=
        (plan->devices.acknowledge_interrupt == LIB_NULL)) return LIB_FALSE;
    for (lib_size index = 0u; index < plan->count; ++index) {
        const x86_core_region *region = &plan->regions[index];
        if (region->address < end || region->backing == 0u ||
            !x86_core_region_valid(region))
            return LIB_FALSE;
        end = region->address + region->bytes;
    }
    return LIB_TRUE;
}
