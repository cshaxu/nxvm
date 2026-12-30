#include "x86-core-base/executor_interface.h"

lib_bool x86_core_base_region_valid(const x86_core_base_region *region)
{
    return region != LIB_NULL && region->bytes != 0u &&
        (region->backing != 0u || !region->writable) &&
        (region->parity_map == LIB_NULL || region->writable) &&
        (!region->track_dirty || (region->writable && !region->parity_map)) &&
        ((region->address | region->bytes | region->backing) & 0xfffu) == 0u &&
        region->bytes - 1u <= LIB_UINT32_MAX - region->address &&
        region->bytes - 1u <= LIB_UPTR_MAX - region->backing;
}

lib_bool x86_core_base_plan_valid(const x86_core_base_plan *plan)
{
    if (plan == LIB_NULL || plan->memory == LIB_NULL || plan->ticks_per_second == 0u ||
        plan->cs_base > LIB_UINT32_MAX - plan->ip)
        return LIB_FALSE;
    if ((plan->ports.transfer == LIB_NULL) != (plan->ports.complete == LIB_NULL))
        return LIB_FALSE;
    if ((plan->devices.interrupt_pending == LIB_NULL) !=
        (plan->devices.acknowledge_interrupt == LIB_NULL)) return LIB_FALSE;
    return LIB_TRUE;
}
