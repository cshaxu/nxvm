#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/clock_interface.h"

static const x86_core_base_machine_clock_ratio x86_core_base_machine_clock_identity = {
    1u, 1u, 0u
};

lib_i32 x86_core_base_machine_clock_ratio_is_valid(const x86_core_base_machine_clock_ratio *ratio)
{
    if (ratio == LIB_NULL) return 0;
    if (ratio->numerator == 0u && ratio->denominator == 0u &&
        ratio->reset_phase == 0u) return 1;
    return ratio->numerator != 0u && ratio->denominator != 0u &&
        ratio->reset_phase < ratio->denominator;
}

lib_status x86_core_base_machine_clock_domain_initialize(x86_core_base_machine_clock_domain *domain,
    const x86_core_base_machine_clock_ratio *ratio)
{
    const x86_core_base_machine_clock_ratio *resolved = ratio;

    if (domain == LIB_NULL || !x86_core_base_machine_clock_ratio_is_valid(ratio)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (ratio->numerator == 0u) resolved = &x86_core_base_machine_clock_identity;
    domain->numerator = resolved->numerator;
    domain->denominator = resolved->denominator;
    domain->reset_phase = resolved->reset_phase;
    x86_core_base_machine_clock_domain_reset(domain);
    return LIB_STATUS_OK;
}

void x86_core_base_machine_clock_domain_reset(x86_core_base_machine_clock_domain *domain)
{
    if (domain == LIB_NULL) return;
    domain->phase = domain->reset_phase;
}

lib_u64 x86_core_base_machine_clock_domain_advance(x86_core_base_machine_clock_domain *domain,
    lib_u64 elapsed_ticks)
{
    lib_u64 ticks;
    lib_u64 remainder;
    lib_u64 converted;

    if (domain == LIB_NULL || domain->denominator == 0u) return 0u;
    /* Equal numerator/denominator is an exact identity domain, including a
     * nonzero frozen phase. Avoiding the general division path preserves the
     * same delivered ticks and phase for the overwhelmingly common 1:1
     * controller clocks. */
    if (domain->numerator == domain->denominator) {
        return elapsed_ticks;
    }
    if (elapsed_ticks <= LIB_UINT32_MAX) {
        const lib_u64 scaled = elapsed_ticks * domain->numerator + domain->phase;

        if (scaled < (lib_u64)domain->denominator * 2u) {
            const lib_bool carry = scaled >= domain->denominator;

            domain->phase = (lib_u32)(carry ? scaled - domain->denominator : scaled);
            return carry;
        }
        if (scaled <= LIB_UINT32_MAX) {
            converted = (lib_u32)scaled / domain->denominator;
            domain->phase = (lib_u32)scaled % domain->denominator;
            return converted;
        }
        ticks = 0u;
        remainder = scaled;
    } else {
        ticks = (elapsed_ticks / domain->denominator) * domain->numerator;
        remainder = (elapsed_ticks % domain->denominator) * domain->numerator +
            domain->phase;
    }
    converted = ticks + remainder / domain->denominator;
    domain->phase = (lib_u32)(remainder % domain->denominator);
    return converted;
}

lib_status x86_core_base_machine_clock_domain_source_ticks_until(
    const x86_core_base_machine_clock_domain *domain, lib_u64 delivered_ticks,
    lib_u64 *out_source_ticks)
{
    lib_u64 required;

    if (domain == LIB_NULL || out_source_ticks == LIB_NULL ||
        delivered_ticks == 0u || domain->numerator == 0u ||
        domain->denominator == 0u ||
        (delivered_ticks > LIB_UINT32_MAX &&
         delivered_ticks > LIB_UINT64_MAX / domain->denominator)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    /* Preserve validation above, including overflow, before the exact identity. */
    if (domain->numerator == domain->denominator && domain->phase < domain->denominator) {
        *out_source_ticks = delivered_ticks;
        return LIB_STATUS_OK;
    }
    required = delivered_ticks * domain->denominator;
    if (required <= domain->phase) {
        *out_source_ticks = 1u;
        return LIB_STATUS_OK;
    }
    required -= domain->phase;
    if (required <= LIB_UINT32_MAX)
        *out_source_ticks = ((lib_u32)required - 1u) / domain->numerator + 1u;
    else
        *out_source_ticks = (required - 1u) / domain->numerator + 1u;
    return LIB_STATUS_OK;
}

x86_core_base_machine_time_observation x86_core_base_machine_clock_observe(
    x86_core_base_machine_time_axis axis, lib_u64 elapsed,
    x86_core_base_machine_attachment_deadline_observation deadline)
{
    x86_core_base_machine_time_observation observation = {
        .elapsed_ticks = elapsed,
        .progress_disposition = X86_CORE_BASE_MACHINE_TIME_PROGRESS_IDLE};
    if (axis.kind == X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL ||
        axis.kind == X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL) {
        observation.pacing_ticks_per_second = axis.ticks_per_second;
        observation.pacing_time_available = LIB_TRUE;
    }
    if (axis.kind == X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL) {
        observation.physical_ticks_per_second = axis.ticks_per_second;
        observation.physical_time_available = LIB_TRUE;
    }
    if (deadline.immediate_due) {
        observation.progress_disposition = X86_CORE_BASE_MACHINE_TIME_PROGRESS_IMMEDIATE;
        return observation;
    }
    if (deadline.l1_compatibility) {
        /* An unsourced owner may change before an unrelated deadline. */
        observation.progress_disposition = X86_CORE_BASE_MACHINE_TIME_PROGRESS_L1_COMPATIBILITY;
        return observation;
    }
    if (deadline.source_ticks != 0u) {
        observation.progress_disposition = X86_CORE_BASE_MACHINE_TIME_PROGRESS_DEADLINE;
        if (!deadline.fast_advance_blocked &&
            deadline.source_ticks <= LIB_UINT64_MAX - elapsed) {
            observation.next_deadline_tick = elapsed + deadline.source_ticks;
            observation.next_deadline_valid = LIB_TRUE;
        }
    }
    return observation;
}
