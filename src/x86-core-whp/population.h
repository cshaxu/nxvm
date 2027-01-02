#ifndef X86_CORE_WHP_POPULATION_H
#define X86_CORE_WHP_POPULATION_H

#include "x86-core-base/executor_interface.h"

/* On the measured 2 GiB pass, 30 of 32 overruns were shorter grants
 * than this floor. They accounted for less than 2% of the bytes. */
#define X86_CORE_WHP_POPULATION_MIN_US 256u

typedef struct x86_core_whp_population {
    lib_u64 cursor;
    lib_u64 due;
    lib_u64 sample;
    lib_u64 nested;
    lib_bool pressure;
    lib_bool refresh;
    lib_bool resume_string;
} x86_core_whp_population;

/* A page boundary can return to WHP in the middle of one REP.
 * Defer only the next optional hint. The VP still takes normal faults. */
static inline lib_bool x86_core_whp_population_due(x86_core_whp_population *state, lib_u64 now)
{
    const lib_bool resume = state->resume_string;
    state->resume_string = LIB_FALSE;
    return !resume && now >= state->due;
}

/* Permit a single follow-up pass after two busy samples. Stop on the
 * first cold sample. VP counters are cumulative in 100 ns units. */
static inline void x86_core_whp_population_sample(x86_core_whp_population *state,
    lib_u64 now, lib_u64 frequency, lib_u64 nested)
{
    const lib_u64 elapsed = now - state->sample;
    const lib_bool hot = state->sample && elapsed <= frequency && nested >= state->nested &&
        nested - state->nested >= elapsed * (10000000u / 8u) / frequency;
    state->sample = now;
    state->nested = nested;
    if (state->refresh && !hot) state->due = LIB_UINT64_MAX;
    if (!state->refresh && hot && state->pressure) {
        state->refresh = LIB_TRUE;
        state->cursor = 0u;
    }
    state->pressure = hot;
}

/* The measured upper estimate was 32 ms per 128 MiB, about 1 us per
 * page. Reserve seven eighths for the VP and cap even long grants. */
static inline lib_u32 x86_core_whp_population_slice(const x86_core_base_region *ram,
    const x86_core_base_region *region, lib_u64 cursor, lib_u32 budget_us)
{
    const lib_u64 end = region->address + region->bytes;
    if (!region->writable || region->track_dirty || region->parity_map ||
        region->bytes < 2u * 1024u * 1024u || end > ram->bytes || cursor >= end ||
        region->backing != ram->backing + region->address) return 0u;
    const lib_u32 pages = budget_us / 8u;
    const lib_u32 bytes = (pages < 128u ? pages : 128u) * 4096u;
    return end - cursor < bytes ? (lib_u32)(end - cursor) : bytes;
}

#endif
