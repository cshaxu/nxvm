#ifndef X86_CORE_SOFT_TEST_MACHINE_SUPPORT_DETERMINISTIC_TIME_H
#define X86_CORE_SOFT_TEST_MACHINE_SUPPORT_DETERMINISTIC_TIME_H

#include "x86-core-soft/machine/machine.h"

/* Test-only. Physical time always comes from execution or a device deadline. */
static inline lib_status x86_core_soft_test_machine_support_advance_time(x86_core_base_machine_context *machine,
    lib_u64 source_ticks)
{
    if (machine == LIB_NULL || machine->retirement_time_contract ==
        X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL ||
        !x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        (machine->lifecycle != X86_CORE_BASE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_BASE_MACHINE_PAUSED)) {
        return LIB_STATUS_INVALID_STATE;
    }
    return x86_core_base_machine_publish_elapsed_ticks(machine, source_ticks,
        X86_CORE_BASE_MACHINE_TIME_PUBLICATION_DETERMINISTIC_ADVANCE);
}

#endif
