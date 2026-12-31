#include "x86-core-base/machine/clock_interface.h"

static lib_i32 x86_core_base_test_machine_rational_clock_deadline_contract(void)
{
    static const struct { x86_core_base_machine_clock_ratio ratio; lib_u64 delivered, source; } cases[] = {
        {{3u, 2u, 1u}, 1u, 1u}, {{3u, 2u, 1u}, 2u, 1u},
        {{3u, 2u, 1u}, 3u, 2u}, {{1u, 3u, 2u}, 1u, 1u},
        {{1u, 3u, 2u}, 2u, 4u}, {{0u, 0u, 0u}, 5u, 5u},
        {{2u, 1u, 0u}, LIB_UINT32_MAX - 1u, 2147483647u},
        {{2u, 1u, 0u}, LIB_UINT32_MAX, 2147483648ull},
        {{2u, 1u, 0u}, (lib_u64)LIB_UINT32_MAX + 1u, 2147483648ull},
        {{3u, 5u, 4u}, 858993460u, 1431655766u},
        {{LIB_UINT32_MAX, LIB_UINT32_MAX, 0u}, LIB_UINT32_MAX, LIB_UINT32_MAX},
        {{LIB_UINT32_MAX, LIB_UINT32_MAX, 0u}, (lib_u64)LIB_UINT32_MAX + 1u,
            (lib_u64)LIB_UINT32_MAX + 1u},
        {{LIB_UINT32_MAX, LIB_UINT32_MAX, 0u}, (lib_u64)LIB_UINT32_MAX + 2u,
            (lib_u64)LIB_UINT32_MAX + 2u},
        {{7u, 7u, 6u}, 1u, 1u}, {{7u, 7u, 6u}, LIB_UINT32_MAX, LIB_UINT32_MAX},
        {{1u, 1u, 0u}, LIB_UINT64_MAX, LIB_UINT64_MAX}
    };
    x86_core_base_machine_clock_domain domain = {0};
    lib_u64 source = 99u;
    if (x86_core_base_machine_clock_ratio_is_valid(LIB_NULL) ||
        x86_core_base_machine_clock_domain_source_ticks_until(LIB_NULL, 1u, &source) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_clock_domain_source_ticks_until(&domain, 1u, &source) != LIB_STATUS_INVALID_ARGUMENT ||
        source != 99u) return 1;
    for (lib_size i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        if (!x86_core_base_machine_clock_ratio_is_valid(&cases[i].ratio) ||
            x86_core_base_machine_clock_domain_initialize(&domain, &cases[i].ratio) != LIB_STATUS_OK ||
            x86_core_base_machine_clock_domain_source_ticks_until(&domain, cases[i].delivered, &source) != LIB_STATUS_OK ||
            source != cases[i].source || domain.phase != domain.reset_phase ||
            x86_core_base_machine_clock_domain_source_ticks_until(&domain, 1u, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT) return 1;
    }
    if (x86_core_base_machine_clock_domain_initialize(&domain, &cases[0].ratio) != LIB_STATUS_OK) return 1;
    source = 99u;
    if (x86_core_base_machine_clock_domain_source_ticks_until(&domain, LIB_UINT64_MAX, &source) !=
        LIB_STATUS_INVALID_ARGUMENT || source != 99u) return 1;
    {
        const x86_core_base_machine_clock_ratio maximum = {LIB_UINT32_MAX, LIB_UINT32_MAX, 0u};
        if (x86_core_base_machine_clock_domain_initialize(&domain, &maximum) != LIB_STATUS_OK ||
            x86_core_base_machine_clock_domain_source_ticks_until(&domain,
                (lib_u64)LIB_UINT32_MAX + 3u, &source) != LIB_STATUS_INVALID_ARGUMENT ||
            source != 99u) return 1;
    }
    return 0;
}

static lib_i32 x86_core_base_test_machine_rational_clock_selected_horizon(void)
{
    static const struct {
        x86_core_base_machine_clock_ratio ratio;
        lib_u64 ticks;
        lib_u32 phase;
    } cases[] = {
        {{1u, 1u, 0u}, LIB_UINT64_MAX, 0u},
        {{1u, 2u, 0u}, 9223372036854775807ull, 1u},
        {{1u, 4u, 0u}, 4611686018427387903ull, 3u},
        {{596591u, 4000000u, 0u}, 2751290373419613776ull, 3544465u},
        {{715909u, 9600000u, 0u}, 1375644802402638686ull, 1543035u},
        {{256u, 125000u, 0u}, 37778931862957161ull, 88440u},
        {{64u, 15625u, 0u}, 75557863725914323ull, 6485u},
        {{315u, 1408u, 0u}, 4126934931263145425ull, 325u}
    };
    for (lib_size i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        x86_core_base_machine_clock_domain whole, split;
        lib_u64 first, last;
        if (x86_core_base_machine_clock_domain_initialize(&whole, &cases[i].ratio) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_clock_domain_initialize(&split, &cases[i].ratio) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_clock_domain_advance(&whole, LIB_UINT64_MAX) !=
                cases[i].ticks) return 1;
        first = x86_core_base_machine_clock_domain_advance(&split, LIB_UINT64_MAX - 1u);
        last = x86_core_base_machine_clock_domain_advance(&split, 1u);
        if (first > LIB_UINT64_MAX - last || first + last != cases[i].ticks ||
            whole.phase != cases[i].phase || split.phase != cases[i].phase) return 1;
    }
    return 0;
}

static lib_i32 x86_core_base_test_machine_clock_observation(void)
{
    const x86_core_base_machine_time_axis axis = {
        X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 20000000u};
    x86_core_base_machine_attachment_deadline_observation deadline = {.source_ticks = 3u};
    x86_core_base_machine_time_observation time =
        x86_core_base_machine_clock_observe(axis, LIB_UINT64_MAX - 3u, deadline);
    if (!time.next_deadline_valid || time.next_deadline_tick != LIB_UINT64_MAX ||
        !time.pacing_time_available || time.pacing_ticks_per_second != axis.ticks_per_second ||
        time.physical_time_available) return 1;
    time = x86_core_base_machine_clock_observe(axis, LIB_UINT64_MAX - 2u, deadline);
    if (time.next_deadline_valid) return 1;
    deadline.l1_compatibility = LIB_TRUE;
    deadline.immediate_due = LIB_TRUE;
    time = x86_core_base_machine_clock_observe(axis, 0u, deadline);
    return time.progress_disposition != X86_CORE_BASE_MACHINE_TIME_PROGRESS_IMMEDIATE ||
        time.next_deadline_valid;
}

lib_i32 main(void)
{
    return x86_core_base_test_machine_clock_observation() ||
        x86_core_base_test_machine_rational_clock_deadline_contract() ||
        x86_core_base_test_machine_rational_clock_selected_horizon();
}
