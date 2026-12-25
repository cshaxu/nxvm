#include "support/deterministic_time.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-soft/machine/machine.h"

#define X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR 0xfffffff0u
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_PHYSICAL 0x000ffff0u
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_WINDOW_BYTES 16u

typedef struct x86_core_soft_test_machine_timing_port_state {
    x86_core_base_machine_context *machine;
    lib_u32 reads;
    lib_u32 writes;
} x86_core_soft_test_machine_timing_port_state;

static lib_status x86_core_soft_test_machine_timing_port_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_timing_port_state *state = (x86_core_soft_test_machine_timing_port_state *)owner;

    if (state == LIB_NULL || out_value == LIB_NULL || port != 0x00e0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    ++state->reads;
    *out_value = 0x5au;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_timing_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_timing_port_state *state = (x86_core_soft_test_machine_timing_port_state *)owner;

    (void)access_bytes;
    if (state == LIB_NULL || port != 0x00e0u || value > 0xffu) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (state->machine != LIB_NULL &&
        state->machine->lifecycle == X86_CORE_BASE_MACHINE_RUNNING) {
        lib_u64 tick = 0u;
        if (x86_core_base_machine_get_callback_ticks(state->machine, &tick) != LIB_STATUS_OK ||
            tick != state->machine->elapsed_ticks ||
            x86_core_base_machine_get_elapsed_ticks(state->machine, &tick) != LIB_STATUS_INVALID_STATE)
            return LIB_STATUS_INTERNAL_ERROR;
    }
    ++state->writes;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_port_provider x86_core_soft_test_machine_timing_port_provider = {
    x86_core_soft_test_machine_timing_port_read,
    x86_core_soft_test_machine_timing_port_write
};

static lib_status x86_core_soft_test_machine_timing_map_reset(x86_core_base_machine_context *machine)
{
    const x86_core_base_machine_memory_alias_config aliases[] = {
        { X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_PHYSICAL, X86_CORE_SOFT_TEST_MACHINE_TIMING_WINDOW_BYTES },
        { 0x00fffff0u, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_PHYSICAL, X86_CORE_SOFT_TEST_MACHINE_TIMING_WINDOW_BYTES }
    };
    return x86_core_base_machine_install_memory_aliases(machine, aliases,
        sizeof(aliases) / sizeof(aliases[0]), LIB_FALSE);
}

static lib_i32 x86_core_soft_test_machine_timing_prepare(x86_core_base_machine_context **out_machine,
    x86_core_soft_test_machine_timing_port_state *port_state)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286,
        .ticks_per_instruction = 1u,
        .instruction_timing = { 10u, 2u, 7u, 3u, 5u, 4u }
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_soft_test_machine_timing_map_reset(machine) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e0u,
            &x86_core_soft_test_machine_timing_port_provider, port_state) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    port_state->machine = machine;
    *out_machine = machine;
    return 1;
}

static lib_i32 x86_core_soft_test_machine_timing_run(x86_core_base_machine_context *machine, const lib_u8 *program,
    lib_size program_bytes, lib_u64 instructions, lib_u64 *out_ticks)
{
    x86_core_base_machine_run_budget budget = { instructions, 0u };
    x86_core_base_machine_run_result result;

    if (machine == LIB_NULL || program == LIB_NULL || out_ticks == LIB_NULL ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, program,
            program_bytes) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        result.executed != instructions) {
        return 0;
    }
    *out_ticks = result.ticks;
    return 1;
}

static lib_i32 x86_core_soft_test_machine_timing_case(const lib_u8 *program, lib_size program_bytes,
    lib_u64 instructions, lib_u64 expected_ticks)
{
    x86_core_soft_test_machine_timing_port_state port_state = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u64 ticks = 0u;
    lib_i32 failed = !x86_core_soft_test_machine_timing_prepare(&machine, &port_state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_run(machine, program, program_bytes, instructions,
            &ticks) || ticks != expected_ticks;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_test_quantum_and_reset(void)
{
    static const lib_u8 program[] = { 0x90u, 0x26u, 0x90u, 0xa0u, 0x00u, 0x00u };
    x86_core_soft_test_machine_timing_port_state port_state = {0};
    x86_core_base_machine_run_budget one = { 1u, 0u };
    x86_core_base_machine_run_budget all = { 3u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u64 split_ticks = 0u;
    lib_u64 single_ticks = 0u;
    lib_i32 failed = !x86_core_soft_test_machine_timing_prepare(&machine, &port_state);
    lib_u32 index;

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR,
            program, sizeof(program)) != LIB_STATUS_OK;
        for (index = 0u; !failed && index < 3u; ++index) {
            failed |= x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u;
            if (failed) goto done;
            split_ticks += result.ticks;
        }
        failed |= split_ticks != 11u;
        if (failed) goto done;
        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, program,
                sizeof(program)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, all, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET;
        if (failed) goto done;
        single_ticks = result.ticks;
        failed |= single_ticks != split_ticks;
    }
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_test_fault(void)
{
    static const lib_u8 fault[] = { 0x66u, 0x90u };
    /* REAL_UD_TERMINAL_GUEST_LIDT: guest LIDT makes vector 6
     * unavailable; no private CPU cache is borrowed. */
    static const lib_u8 prepare_idtr[] = { 0x0fu, 0x01u, 0x1eu, 0x00u, 0x01u };
    static const lib_u8 idtr[] = { 0x17u, 0u, 0u, 0u, 0u, 0u };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };
    lib_u64 prepared_ticks = 0u;
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_soft_test_machine_timing_port_state port_state = {0};
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_prepare(&machine, &port_state);

    if (!failed) {
        failed |= x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0u, prepare_idtr,
                sizeof(prepare_idtr)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x100u, idtr, sizeof(idtr)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u;
        if (failed) goto done;
        prepared_ticks = result.elapsed_ticks;
        failed |= x86_core_base_machine_debug_write_register(machine,
            X86_CORE_BASE_CPU_DEBUG_EIP, 0u) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0u, fault, sizeof(fault)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            result.detail != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != prepared_ticks ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            !diagnostic.last_delivered_exception.valid ||
            diagnostic.last_delivered_exception.exception_mask !=
                X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN;
    }
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_test_stop(void)
{
    static const lib_u8 nop[] = { 0x90u };
    x86_core_soft_test_machine_timing_port_state port_state = {0};
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_prepare(&machine, &port_state);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, nop,
            sizeof(nop)) != LIB_STATUS_OK ||
            x86_core_base_machine_request_stop(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_REQUESTED || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

typedef struct x86_core_soft_test_machine_timing_qualification_probe {
    x86_core_base_machine_retirement_eligibility_key key;
    lib_u8 captured;
    lib_u32 count;
} x86_core_soft_test_machine_timing_qualification_probe;

static void x86_core_soft_test_machine_timing_qualification_record(void *context,
    const x86_core_base_machine_retirement_observation *observation)
{
    x86_core_soft_test_machine_timing_qualification_probe *probe = (x86_core_soft_test_machine_timing_qualification_probe *)context;

    if (probe != LIB_NULL && observation != LIB_NULL) {
        probe->key = observation->eligibility_key;
        probe->captured = LIB_TRUE;
        ++probe->count;
    }
}

static lib_i32 x86_core_soft_test_machine_timing_capture_qualification(const lib_u8 *program,
    lib_size program_bytes, x86_core_base_machine_retirement_eligibility_key *out_key)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .ticks_per_instruction = 1u,
        .instruction_timing = { 10u, 2u, 7u, 3u, 5u, 4u }
    };
    x86_core_soft_test_machine_timing_qualification_probe probe = {0};
    const x86_core_base_machine_retirement_observation_provider provider = {
        x86_core_soft_test_machine_timing_qualification_record, &probe
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = out_key == LIB_NULL ||
        x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_soft_test_machine_timing_map_reset(machine) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_set_retirement_observation_provider(machine, &provider) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, program,
            program_bytes) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
        !probe.captured;

    if (!failed) *out_key = probe.key;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_test_invalid_qualification(void)
{
    x86_core_base_machine_retirement_eligibility_key entry = { 0 };
    const x86_core_base_machine_retirement_qualification_descriptor missing_entries = {
        LIB_NULL, 1u
    };
    const x86_core_base_machine_retirement_qualification_descriptor empty_entries = {
        &entry, 0u
    };
    const x86_core_base_machine_executor_config missing_config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .retirement_qualification = &missing_entries
    };
    const x86_core_base_machine_executor_config empty_config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .retirement_qualification = &empty_entries
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    const lib_i32 failed = x86_core_base_machine_neutral_create(&missing_config, &machine) != LIB_STATUS_INVALID_ARGUMENT ||
        machine != LIB_NULL ||
        x86_core_base_machine_neutral_create(&empty_config, &machine) != LIB_STATUS_INVALID_ARGUMENT ||
        machine != LIB_NULL;
    x86_core_base_machine_destroy(machine);
    return failed;
}
static lib_i32 x86_core_soft_test_machine_timing_test_physical_contract(void)
{
    static const lib_u8 exact[] = { 0x90u };
    static const lib_u8 jcc[] = { 0x75u, 0xfeu };
    static const lib_u8 classified_unqualified[] = { 0xb8u, 0x34u, 0x12u };
    static const lib_u8 equivalent_prefixed_nop[] = { 0x26u, 0x90u };
    x86_core_base_machine_retirement_eligibility_key entries[2];
    const x86_core_base_machine_retirement_qualification_descriptor qualification = {
        entries, sizeof(entries) / sizeof(entries[0])
    };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .ticks_per_instruction = 1u,
        .instruction_timing = { 10u, 2u, 7u, 3u, 5u, 4u },
        .time_axis = { X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL, 8000000u },
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL,
        .retirement_qualification = &qualification
    };
    x86_core_soft_test_machine_timing_port_state port_state = {0};
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_soft_test_machine_timing_capture_qualification(exact, sizeof(exact),
            &entries[0]) ||
        x86_core_soft_test_machine_timing_capture_qualification(jcc, sizeof(jcc), &entries[1]) ||
        x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_soft_test_machine_timing_map_reset(machine) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e0u,
            &x86_core_soft_test_machine_timing_port_provider, &port_state) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK;

    if (!failed) {
        entries[0].opcode ^= 1u; /* create copied the descriptor. */
        failed |= x86_core_soft_test_machine_support_advance_time(machine, 1u) != LIB_STATUS_INVALID_STATE ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, exact,
                sizeof(exact)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            result.ticks != 3u || result.elapsed_ticks != 3u ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, jcc,
                sizeof(jcc)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            result.ticks != 9u || result.elapsed_ticks != 9u ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR,
                classified_unqualified, sizeof(classified_unqualified)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_INTERNAL_ERROR ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != 0u ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR,
                equivalent_prefixed_nop, sizeof(equivalent_prefixed_nop)) !=
                LIB_STATUS_OK || x86_core_base_machine_run(machine, budget, &result) !=
                LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            result.executed != 1u || result.ticks != 3u ||
            result.elapsed_ticks != 3u;
    }
    if (!failed) {
        lib_c_printf("ELIGIBILITY-KEY:OK\n");
        lib_c_printf("PHYSICAL-ABSENT-KEY:OK\n");
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}
static lib_i32 x86_core_soft_test_machine_timing_test_next_fetch_publication(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .ticks_per_instruction = 1u
    };
    const lib_u8 jump[] = {0xebu,0x0du};
    const lib_u8 incomplete_mov = 0xb8u;
    x86_core_soft_test_machine_timing_qualification_probe probe = {0};
    const x86_core_base_machine_retirement_observation_provider provider = {
        x86_core_soft_test_machine_timing_qualification_record, &probe
    };
    const x86_core_base_machine_run_budget budget = {1u,0u};
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_soft_test_machine_timing_map_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_set_retirement_observation_provider(machine, &provider) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, jump, sizeof(jump)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0xffffffffu, &incomplete_mov, 1u) != LIB_STATUS_OK;

    if (!failed) {
        failed = x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            result.ticks != 8u || result.elapsed_ticks != 8u || probe.count != 1u ||
            probe.key.timing_origin != X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_L2_CONTROL_MODEL ||
            probe.key.next_lexeme_components != X86_CORE_BASE_MACHINE_RETIREMENT_CONTEXT_UNAVAILABLE ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            diagnostic.first_fault.valid || diagnostic.last_delivered_exception.valid;
    }
    if (!failed) {
        failed = x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.executed != 0u || result.ticks != 0u ||
            result.elapsed_ticks != 8u || probe.count != 1u ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            !diagnostic.last_delivered_exception.valid ||
            diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_GP ||
            diagnostic.last_delivered_exception.point.eip != 0xffffu;
    }
    if (failed) {
        lib_c_printf("NEXT-FETCH-PUBLICATION:executed=%llu:ticks=%llu:elapsed=%llu:count=%u:origin=%u:next=%u:fault=%u:eip=%x\n",
            result.executed, result.ticks, result.elapsed_ticks, probe.count,
            probe.key.timing_origin, probe.key.next_lexeme_components,
            diagnostic.last_delivered_exception.valid,
            diagnostic.last_delivered_exception.point.eip);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_test_interrupt_retirement(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .ticks_per_instruction = 1u
    };
    lib_u8 program[16];
    const lib_u8 vector[] = {0u, 2u, 0u, 0u};
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result = {0};

    lib_memory_set(program, 0x90, sizeof(program));
    program[14] = 0x2eu;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_soft_test_machine_timing_map_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_RESET_LINEAR, program,
            sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 8u, vector, sizeof(vector)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){13u, 0u},
            &result) != LIB_STATUS_OK || result.executed != 13u ||
        !x86_core_base_machine_signal_nmi(machine);
    if (!failed) {
        failed = x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
            &result) != LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            result.executed != 1u || result.ticks != 3u || result.elapsed_ticks != 42u ||
            result.linear_pc != 0x200u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 register_mov[] = { 0xb8u, 0x34u, 0x12u };
    static const lib_u8 prefixed_nop[] = { 0x26u, 0x90u };
    static const lib_u8 memory_mov[] = { 0xa0u, 0x00u, 0x00u };
    static const lib_u8 out_port[] = { 0xe6u, 0xe0u };
    static const lib_u8 in_port[] = { 0xe4u, 0xe0u };
    static const lib_u8 taken_branch[] = { 0x31u, 0xc0u, 0x74u, 0x01u, 0x90u };
    static const lib_u8 not_taken_branch[] = { 0x31u, 0xc0u, 0x75u, 0x00u };
    static const lib_u8 rep_movsb[] = { 0xb9u, 0x03u, 0x00u, 0xf3u, 0xa4u };
    lib_i32 failed = 0;

    failed |= x86_core_soft_test_machine_timing_case(nop, sizeof(nop), 1u, 3u);
    failed |= x86_core_soft_test_machine_timing_case(register_mov, sizeof(register_mov), 1u, 2u);
    failed |= x86_core_soft_test_machine_timing_case(prefixed_nop, sizeof(prefixed_nop), 1u, 3u);
    failed |= x86_core_soft_test_machine_timing_case(memory_mov, sizeof(memory_mov), 1u, 5u);
    failed |= x86_core_soft_test_machine_timing_case(out_port, sizeof(out_port), 1u, 3u);
    failed |= x86_core_soft_test_machine_timing_case(in_port, sizeof(in_port), 1u, 5u);
    if (failed) return 1;
    if (x86_core_soft_test_machine_timing_case(taken_branch, sizeof(taken_branch), 2u, 9u)) return 2;
    if (x86_core_soft_test_machine_timing_case(not_taken_branch, sizeof(not_taken_branch), 2u, 5u)) return 3;
    if (x86_core_soft_test_machine_timing_case(rep_movsb, sizeof(rep_movsb), 4u, 19u)) return 4;
    if (x86_core_soft_test_machine_timing_test_quantum_and_reset()) return 5;
    if (x86_core_soft_test_machine_timing_test_fault()) return 6;
    if (x86_core_soft_test_machine_timing_test_stop()) return 7;
    if (x86_core_soft_test_machine_timing_test_invalid_qualification()) return 8;
    if (x86_core_soft_test_machine_timing_test_physical_contract()) return 9;
    if (x86_core_soft_test_machine_timing_test_next_fetch_publication()) return 10;
    if (x86_core_soft_test_machine_timing_test_interrupt_retirement()) return 11;
    lib_c_printf("INSTRUCTION-TIMING:OK\n");
    return 0;
}
