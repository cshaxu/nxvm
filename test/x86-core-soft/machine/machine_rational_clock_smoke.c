#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/clock_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "support/memory_alias_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS 4u

typedef struct x86_core_soft_test_machine_rational_clock_probe {
    lib_u64 ticks[X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS];
    lib_u32 count;
} x86_core_soft_test_machine_rational_clock_probe;

static void x86_core_soft_test_machine_rational_clock_probe_reset(void *opaque)
{
    x86_core_soft_test_machine_rational_clock_probe *probe = (x86_core_soft_test_machine_rational_clock_probe *)opaque;

    if (probe != LIB_NULL) lib_memory_set(probe, 0, sizeof(*probe));
}

static void x86_core_soft_test_machine_rational_clock_probe_advance(void *opaque,
    lib_u64 elapsed_ticks)
{
    x86_core_soft_test_machine_rational_clock_probe *probe = (x86_core_soft_test_machine_rational_clock_probe *)opaque;

    if (probe != LIB_NULL && probe->count < X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS) {
        probe->ticks[probe->count++] = elapsed_ticks;
    }
}

static const x86_core_base_machine_execution_provider x86_core_soft_test_machine_rational_clock_provider = {
    x86_core_soft_test_machine_rational_clock_probe_reset,
    x86_core_soft_test_machine_rational_clock_probe_advance
};

static lib_i32 x86_core_soft_test_machine_rational_clock_prepare(x86_core_base_machine_context **out_machine,
    x86_core_soft_test_machine_rational_clock_probe *probe,
    const x86_core_base_machine_execution_provider *provider)
{
    const lib_u8 program[X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS] = {
        0x90u, 0x90u, 0x90u, 0x90u
    };
    x86_core_base_machine_executor_config config = { .memory_bytes = 16u * 1024u * 1024u };

    config.ticks_per_instruction = 1u;
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286;
    config.provider_clock.numerator = 3u;
    config.provider_clock.denominator = 2u;
    config.provider_clock.reset_phase = 1u;
    if (x86_core_base_machine_neutral_create(&config, out_machine) != LIB_STATUS_OK ||
        x86_core_soft_test_machine_support_fixture_register_reset_mapping(*out_machine, 0xfffffff0u,
            0x000ffff0u, sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_execution_provider(*out_machine, provider,
            probe) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(*out_machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(*out_machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(*out_machine, 0xfffffff0u, program,
            sizeof(program)) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(*out_machine);
        *out_machine = LIB_NULL;
        return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_machine_rational_clock_restart(x86_core_base_machine_context *machine)
{
    const lib_u8 program[X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS] = {
        0x90u, 0x90u, 0x90u, 0x90u
    };

    return x86_core_base_machine_reset(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0xfffffff0u, program,
            sizeof(program)) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_rational_clock_run(x86_core_base_machine_context *machine, lib_u32 quantum)
{
    x86_core_base_machine_run_budget budget = { quantum, 0u };
    x86_core_base_machine_run_result result;
    lib_u32 remaining = X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS;

    while (remaining != 0u) {
        if (x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            result.executed != quantum) return 0;
        remaining -= quantum;
    }
    return 1;
}

lib_i32 main(void)
{
    x86_core_base_machine_clock_domain domain;
    x86_core_base_machine_clock_ratio ratio = { 3u, 2u, 1u };
    x86_core_base_machine_clock_ratio narrow_boundary = { LIB_UINT32_MAX, 2u, 0u };
    x86_core_base_machine_clock_ratio invalid_phase = { 1u, 2u, 2u };
    x86_core_base_machine_clock_ratio invalid_zero = { 1u, 0u, 0u };
    x86_core_base_machine_clock_ratio identity = { 0u, 0u, 0u };
    x86_core_soft_test_machine_rational_clock_probe single = { { 0u }, 0u };
    x86_core_soft_test_machine_rational_clock_probe reset = { { 0u }, 0u };
    x86_core_soft_test_machine_rational_clock_probe split = { { 0u }, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = 0;

    failed |= x86_core_base_machine_clock_domain_initialize(&domain, &ratio) !=
        LIB_STATUS_OK;
    failed |= x86_core_base_machine_clock_domain_advance(&domain, 1u) != 2u;
    failed |= x86_core_base_machine_clock_domain_advance(&domain, 1u) != 1u;
    failed |= x86_core_base_machine_clock_domain_advance(&domain, 2u) != 3u;
    x86_core_base_machine_clock_domain_reset(&domain);
    failed |= x86_core_base_machine_clock_domain_advance(&domain, 1u) != 2u;
    failed |= x86_core_base_machine_clock_domain_initialize(&domain, &identity) !=
        LIB_STATUS_OK || x86_core_base_machine_clock_domain_advance(&domain, 5u) != 5u;
    /* The second tick crosses the narrow limit solely from the saved phase. */
    failed |= x86_core_base_machine_clock_domain_initialize(&domain, &narrow_boundary) !=
        LIB_STATUS_OK;
    failed |= x86_core_base_machine_clock_domain_advance(&domain, 1u) != LIB_UINT32_MAX / 2u ||
        domain.phase != 1u;
    failed |= x86_core_base_machine_clock_domain_advance(&domain, 1u) != LIB_UINT32_MAX / 2u + 1u ||
        domain.phase != 0u;
    failed |= x86_core_base_machine_clock_domain_initialize(&domain, &invalid_phase) !=
        LIB_STATUS_INVALID_ARGUMENT;
    failed |= x86_core_base_machine_clock_domain_initialize(&domain, &invalid_zero) !=
        LIB_STATUS_INVALID_ARGUMENT;

    if (!failed && x86_core_soft_test_machine_rational_clock_prepare(&machine, &single, &x86_core_soft_test_machine_rational_clock_provider)) {
        failed |= !x86_core_soft_test_machine_rational_clock_run(machine, X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS);
        reset = single;
        failed |= !x86_core_soft_test_machine_rational_clock_restart(machine);
        failed |= !x86_core_soft_test_machine_rational_clock_run(machine, 2u);
        x86_core_base_machine_destroy(machine);
        machine = LIB_NULL;
    } else {
        failed = 1;
    }
    if (!failed && x86_core_soft_test_machine_rational_clock_prepare(&machine, &split, &x86_core_soft_test_machine_rational_clock_provider)) {
        failed |= !x86_core_soft_test_machine_rational_clock_run(machine, 1u);
        x86_core_base_machine_destroy(machine);
        machine = LIB_NULL;
    } else {
        failed = 1;
    }
    failed |= single.count != X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS ||
        reset.count != X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS ||
        split.count != X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS ||
        single.ticks[0] != 5u || single.ticks[1] != 4u ||
        single.ticks[2] != 5u || single.ticks[3] != 4u ||
        lib_memory_compare(reset.ticks, single.ticks, sizeof(single.ticks)) != 0 ||
        lib_memory_compare(reset.ticks, split.ticks, sizeof(single.ticks)) != 0;

    /* A reset-only provider has no clock consumer and cannot be late-bound. */
    const x86_core_base_machine_execution_provider reset_only = {
        x86_core_soft_test_machine_rational_clock_probe_reset, LIB_NULL};
    if (!failed && x86_core_soft_test_machine_rational_clock_prepare(&machine, &split, &reset_only)) {
        failed |= !x86_core_soft_test_machine_rational_clock_run(machine, X86_CORE_SOFT_TEST_MACHINE_RATIONAL_CLOCK_STEPS) ||
            split.count != 0u ||
            x86_core_base_machine_bind_execution_provider(machine,
                &x86_core_soft_test_machine_rational_clock_provider, &split) != LIB_STATUS_INVALID_STATE ||
            !x86_core_soft_test_machine_rational_clock_restart(machine) || !x86_core_soft_test_machine_rational_clock_run(machine, 1u) ||
            split.count != 0u;
    } else failed = 1;
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("RATIONAL-CLOCK:OK\n");
    return 0;
}
