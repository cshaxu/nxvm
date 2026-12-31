#ifndef X86_CORE_BASE_MACHINE_CLOCK_PRIVATE_H
#define X86_CORE_BASE_MACHINE_CLOCK_PRIVATE_H

#include "x86-core-base/machine/clock_interface.h"

static inline x86_core_base_machine_clock_domain x86_core_base_machine_clock_from_valid_ratio(
    const x86_core_base_machine_clock_ratio *ratio)
{
    if (ratio->numerator == 0u)
        return (x86_core_base_machine_clock_domain){1u, 1u, 0u, 0u};
    return (x86_core_base_machine_clock_domain){ratio->numerator, ratio->denominator,
        ratio->reset_phase, ratio->reset_phase};
}

#endif
