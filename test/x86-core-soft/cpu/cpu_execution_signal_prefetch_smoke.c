#include "lib/types/memory_interface.h"
#include "support/cpu_bus_fixture.h"
#include "lib/types/file_interface.h"

static lib_i32 x86_core_soft_test_cpu_retirement_observation_retention_case(void)
{
    const x86_core_soft_cpu_execution_diagnostic_provider formulas_only = {
        .omit_retirement_formula_details = LIB_TRUE
    };
    const x86_core_soft_cpu_execution_diagnostic_provider quiet = {
        .omit_completed_observation = LIB_TRUE
    };
    x86_core_soft_test_cpu_support_bus_fixture fixture;
    const x86_core_soft_cpu_execution_diagnostic_provider *const modes[] = {
        LIB_NULL, &formulas_only, &quiet
    };
    lib_u64 expected_ticks = 0u;

    for (lib_size index = 0u; index < sizeof(modes) / sizeof(modes[0]); ++index) {
        x86_core_soft_test_cpu_support_bus_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386);
        fixture.memory[0x100u] = 0x90u;
        x86_core_soft_cpu_execution_context_bind_diagnostic_provider(&fixture.execution,
            modes[index], LIB_NULL);
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        const lib_u64 ticks = x86_core_soft_cpu_capture_timing(&fixture.execution).ticks;
        if (index == 0u) expected_ticks = ticks;
        if (ticks == 0u || ticks != expected_ticks || fixture.cpu.data.eip != 0x101u ||
            fixture.execution.completed_observation_valid != (modes[index] != &quiet))
            return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_signal_case(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_bus_fixture fixture;
    x86_core_base_cpu_state state;

    x86_core_soft_test_cpu_support_bus_prepare(&fixture, profile);
    fixture.memory[0x100u] = 0xf4u;
    fixture.memory[0x09u] = 0x02u;
    x86_core_soft_cpu_capture_state(&fixture.execution, &state);
    if (state.cs != 0u || state.cs_base != 0u || state.eip != 0x100u ||
        state.eflags != fixture.cpu.data.eflags || state.halted ||
        x86_core_soft_cpu_linear_pc(&fixture.execution) != 0x100u) return 1;

    x86_core_soft_cpu_set_nmi_mask(&fixture.execution, LIB_TRUE);
    if (!x86_core_soft_cpu_nmi_is_masked(&fixture.execution) ||
        x86_core_soft_cpu_request_nmi(&fixture.execution) ||
        fixture.execution.nmi_pending) return 1;
    x86_core_soft_cpu_execution_refresh(&fixture.execution);
    if (!x86_core_soft_cpu_is_halted(&fixture.execution)) return 1;
    x86_core_soft_cpu_set_nmi_mask(&fixture.execution, LIB_FALSE);
    if (x86_core_soft_cpu_nmi_is_masked(&fixture.execution) ||
        fixture.execution.nmi_pending) return 1;
    if (!x86_core_soft_cpu_request_nmi(&fixture.execution) ||
        !x86_core_soft_cpu_request_nmi(&fixture.execution)) return 1;

    /* Masking after admission retains the single pending edge until delivery. */
    x86_core_soft_cpu_set_nmi_mask(&fixture.execution, LIB_TRUE);
    x86_core_soft_cpu_execution_refresh(&fixture.execution);
    if (!x86_core_soft_cpu_is_halted(&fixture.execution) ||
        !fixture.execution.nmi_pending) return 1;
    x86_core_soft_cpu_set_nmi_mask(&fixture.execution, LIB_FALSE);
    x86_core_soft_cpu_execution_refresh(&fixture.execution);
    x86_core_soft_cpu_capture_state(&fixture.execution, &state);
    if (state.halted || state.eip != 0x200u || fixture.execution.nmi_pending ||
        fixture.cpu.data.sp != 0x6fau || fixture.acknowledgements != 0u ||
        fixture.instructions.data.except != 0u ||
        x86_core_soft_cpu_capture_timing(&fixture.execution).ticks != 0u ||
        !x86_core_soft_cpu_execution_consume_instruction_fault_delivery(
            &fixture.execution)) return 1;
    fixture.cpu.data.eip = 0x345u;
    return state.eip != 0x200u;
}

static lib_i32 x86_core_soft_test_cpu_prefetch_case(x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_bus_fixture fixture;
    x86_core_base_machine_cpu_execution_context *cpu = &fixture.execution;
    lib_bool byte_queue = profile == X86_CORE_BASE_CPU_PROFILE_8088;
    lib_u8 count = byte_queue ? 4u : 15u;
    lib_u32 next = byte_queue ? 0x11u : 0x17u;
    lib_i32 failed = 0;

    x86_core_soft_test_cpu_support_bus_prepare(&fixture, profile);
    cpu->prefetch_linear = 0x10u;
    cpu->prefetch_count = count;
    cpu->prefetch_valid = LIB_TRUE;
    cpu->prefetch_expected_linear = next;
    cpu->prefetch_expected_valid = LIB_TRUE;
    x86_core_soft_cpu_execution_reserve_prefetch(cpu);
    failed |= !cpu->prefetch_reservation_valid ||
        cpu->prefetch_reservation_linear != (byte_queue ? 0x14u : next) ||
        cpu->prefetch_reservation_count != (byte_queue ? 1u : count);
    x86_core_soft_cpu_execution_advance_prefetch_reservation(cpu);
    failed |= cpu->prefetch_reservation_valid || !cpu->prefetch_valid ||
        cpu->prefetch_linear != (byte_queue ? next : 0x10u) ||
        cpu->prefetch_count != count;
    if (byte_queue) cpu->prefetch_expected_linear = 0x12u;
    x86_core_soft_cpu_execution_reserve_prefetch(cpu);
    failed |= !cpu->prefetch_reservation_valid;
    x86_core_soft_cpu_execution_invalidate_prefetch(cpu);
    failed |= cpu->prefetch_reservation_valid || cpu->prefetch_valid ||
        cpu->prefetch_expected_valid;
    cpu->prefetch_linear = 0x10u;
    cpu->prefetch_count = count;
    cpu->prefetch_valid = LIB_TRUE;
    cpu->prefetch_expected_linear = next;
    cpu->prefetch_expected_valid = LIB_TRUE;
    x86_core_soft_cpu_execution_reserve_prefetch(cpu);
    failed |= !cpu->prefetch_reservation_valid;
    x86_core_soft_cpu_state_reset(cpu);
    failed |= cpu->prefetch_reservation_valid || cpu->prefetch_valid ||
        cpu->prefetch_expected_valid;
    return failed;
}

static lib_i32 x86_core_soft_test_cpu_run_8088_prefetch_capacity(void)
{
    static const lib_u8 program[] = {
        0xbbu, 0x07u, 0x00u, /* mov bx, 7 */
        0xc6u, 0x07u, 0xccu, /* mov byte ptr [bx], 0cch */
        0x90u, 0x90u
    };
    x86_core_soft_test_cpu_support_bus_fixture state;
    x86_core_base_machine_cpu_execution_context *execution;
    lib_i32 failed = 0;

    x86_core_soft_test_cpu_support_bus_prepare(&state, X86_CORE_BASE_CPU_PROFILE_8088);
    state.cpu.data.eip = 0u;

    lib_memory_copy(state.memory, program, sizeof(program));
    x86_core_soft_cpu_execution_refresh(&state.execution);
    failed |= state.faults != 0u || state.instructions.data.except != 0u;
    execution = &state.execution;
    failed |= execution->prefetch_capacity != 4u ||
        execution->prefetch_count != 4u;
    x86_core_soft_cpu_execution_reserve_prefetch(execution);
    failed |= !execution->prefetch_reservation_valid;
    x86_core_soft_cpu_execution_advance_prefetch_reservation(execution);
    failed |= execution->prefetch_reservation_valid ||
        execution->prefetch_count != 2u || execution->prefetch_bytes[1] != 0x07u;
    x86_core_soft_cpu_execution_invalidate_prefetch(execution);
    failed |= execution->prefetch_valid || execution->prefetch_count != 0u;
    return failed;
}

static lib_i32 x86_core_soft_test_cpu_run_8088_prefetch_control_and_self_modify(void)
{
    static const lib_u8 self_modifying[] = {
        0xbbu, 0x07u, 0x00u, /* mov bx, 7 */
        0xc6u, 0x07u, 0xccu, /* queued mov byte ptr [bx], 0cch */
        0x90u
    };
    const lib_u8 replacement = 0x90u;
    x86_core_soft_test_cpu_support_bus_fixture state;
    x86_core_base_machine_cpu_execution_context *execution;
    lib_i32 failed = 0;

    x86_core_soft_test_cpu_support_bus_prepare(&state, X86_CORE_BASE_CPU_PROFILE_8088);
    state.cpu.data.eip = 0u;

    lib_memory_copy(state.memory, self_modifying, sizeof(self_modifying));
    x86_core_soft_cpu_execution_refresh(&state.execution);
    failed |= state.faults != 0u || state.instructions.data.except != 0u;
    execution = &state.execution;
    failed |= execution->prefetch_count != 4u || execution->prefetch_bytes[3] !=
        0xc6u;
    /* A byte already owned by the 8088 queue remains stale after the
     * write; this is not a second VM-side instruction cache. */
    state.memory[3u] = replacement;
    failed |= execution->prefetch_bytes[3] != 0xc6u;
    /* The same CPU-owned flush called by control transfers drops the old
     * queue before the target may be fetched. */
    x86_core_soft_cpu_execution_invalidate_prefetch(execution);
    failed |= execution->prefetch_valid || execution->prefetch_count != 0u;
    return failed;
}

/* A stale byte inside the old range must not survive a control-flow mismatch
 * or a valid-but-empty queue. Exercise the guest instruction, not just flags. */
static lib_i32 x86_core_soft_test_cpu_run_prefetch_refill(x86_core_base_cpu_profile profile)
{
    lib_i32 failed = 0;
    for (lib_u8 empty = 0u; empty < 2u; ++empty) {
        x86_core_soft_test_cpu_support_bus_fixture fixture;
        x86_core_base_machine_cpu_execution_context *execution;

        x86_core_soft_test_cpu_support_bus_prepare(&fixture, profile);
        execution = &fixture.execution;
        fixture.memory[0x100u] = 0x90u; /* NOP; stale queued byte is HLT. */
        execution->prefetch_valid = LIB_TRUE;
        execution->prefetch_linear = 0x100u;
        execution->prefetch_count = empty ? 0u : 1u;
        execution->prefetch_bytes[0] = 0xf4u;
        execution->prefetch_expected_valid = !empty;
        execution->prefetch_expected_linear = 0x101u;
        x86_core_soft_cpu_execution_refresh(execution);
        failed |= fixture.faults != 0u || fixture.instructions.data.except != 0u ||
            fixture.cpu.data.eip != 0x101u || fixture.cpu.data.flagHalt;
    }
    return failed;
}

static lib_bool x86_core_soft_test_cpu_signal_priority_matrix(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    const lib_u16 debug_vector[] = {0x0300u,0u};
    const lib_u16 nmi_vector[] = {0x0200u,0u};
    const lib_u16 irq_vector[] = {0x0400u,0u};
    lib_size profile;
    lib_u8 requests, halted;
    lib_u32 failures = 0u;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (halted = 0u; halted < 2u; ++halted)
    for (requests = 1u; requests < 8u; ++requests) {
        x86_core_soft_test_cpu_support_bus_fixture state;
        const lib_bool debug = (requests & 1u) != 0u;
        const lib_bool nmi = (requests & 2u) != 0u;
        const lib_bool irq = (requests & 4u) != 0u;
        const lib_bool early = profiles[profile] < X86_CORE_BASE_CPU_PROFILE_80286;
        const lib_bool irq_entered = irq && !nmi && (!debug || early);
        const lib_bool nested = debug && (nmi || irq_entered);
        const lib_u16 expected_ip = debug ? (nmi && !early ? 0x0200u :
            0x0300u) : (nmi ? 0x0200u : 0x0400u);
        const lib_u16 expected_return = nested ? (early ?
            (nmi ? 0x0200u : 0x0400u) : 0x0300u) : 0x0101u;
        lib_u16 saved_ip = 0u;

        x86_core_soft_test_cpu_support_bus_prepare(&state, profiles[profile]);
        state.cpu.data.eflags = 2u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | (debug ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u);
        state.memory[0x0100u] = halted ? 0xf4u : 0x90u;
        lib_memory_copy(state.memory + 4u, debug_vector, sizeof(debug_vector));
        lib_memory_copy(state.memory + 8u, nmi_vector, sizeof(nmi_vector));
        lib_memory_copy(state.memory + 0xc0u, irq_vector, sizeof(irq_vector));
        state.interrupt = irq;
        if (nmi) x86_core_soft_cpu_request_nmi(&state.execution);
        x86_core_soft_cpu_execution_refresh(&state.execution);
        if (halted && debug && !nmi && !irq) {
            if (state.execution.stop_requested || state.faults ||
                !state.cpu.data.flagHalt || !state.execution.debug_trap_pending ||
                state.cpu.data.eip != 0x0101u || state.cpu.data.sp != 0x0700u ||
                state.acknowledgements != 0u) ++failures;
            state.cpu.data.eflags &= ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
            state.interrupt = LIB_TRUE;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            if (state.execution.stop_requested || !state.cpu.data.flagHalt ||
                !state.execution.debug_trap_pending || !state.interrupt ||
                state.acknowledgements != 0u || state.cpu.data.eip != 0x0101u)
                ++failures;
            state.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            lib_memory_copy(&saved_ip, state.memory + state.cpu.data.sp, sizeof(saved_ip));
            if (state.execution.stop_requested || state.faults || state.cpu.data.flagHalt ||
                state.execution.debug_trap_pending || state.cpu.data.eip != 0x0300u ||
                state.cpu.data.sp != (early ? 0x06f4u : 0x06fau) ||
                saved_ip != (early ? 0x0400u : 0x0101u) ||
                state.acknowledgements != (early ? 1u : 0u) || state.interrupt == early)
                ++failures;
            continue;
        }
        lib_memory_copy(&saved_ip, state.memory + state.cpu.data.sp, sizeof(saved_ip));
        if (state.execution.stop_requested || state.faults ||
            state.cpu.data.flagHalt ||
            state.cpu.data.eip != expected_ip ||
            state.cpu.data.sp != (nested ? 0x06f4u : 0x06fau) ||
            saved_ip != expected_return || state.acknowledgements != (irq_entered ? 1u : 0u) ||
            state.interrupt != (irq && !irq_entered) || state.execution.nmi_pending) {
            if (failures < 8u) lib_c_printf("Priority profile=%u requests=%u ip=%x/%x sp=%x return=%x/%x ack=%u\n",
                (unsigned)profiles[profile], requests, state.cpu.data.eip,
                expected_ip, state.cpu.data.sp, saved_ip, expected_return,
                (unsigned)state.acknowledgements);
            ++failures;
        }
    }
    lib_c_printf("Normal/HLT interrupt priority cases=70 failures=%u\n", (unsigned)failures);
    return failures == 0u;
}

static lib_bool x86_core_soft_test_cpu_signal_shadow_matrix(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const struct { lib_u8 code[5]; lib_u8 length; lib_bool stack; } forms[] = {
        {{0x8eu,0xc0u,0u,0u,0u},2u,LIB_FALSE},
        {{0x8eu,0xd0u,0u,0u,0u},2u,LIB_TRUE},
        {{0x8eu,0xd8u,0u,0u,0u},2u,LIB_FALSE},
        {{0x07u,0u,0u,0u,0u},1u,LIB_FALSE},
        {{0x17u,0u,0u,0u,0u},1u,LIB_TRUE},
        {{0x1fu,0u,0u,0u,0u},1u,LIB_FALSE},
        {{0xfbu,0u,0u,0u,0u},1u,LIB_FALSE},
        {{0x0fu,0xb2u,0x06u,0x84u,0u},5u,LIB_FALSE}
    };
    const lib_u16 nmi_vector[] = {0x0200u,0u};
    const lib_u16 irq_vector[] = {0x0400u,0u};
    const lib_u16 pointer[] = {0x0123u,0u};
    lib_size profile, form;
    lib_u8 old_if, requests;
    lib_u32 count = 0u, failures = 0u;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (form = 0u; form < (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80386 ?
        8u : 7u); ++form)
    for (old_if = 0u; old_if < 2u; ++old_if)
    for (requests = 0u; requests < 4u; ++requests) {
        x86_core_soft_test_cpu_support_bus_fixture state;
        const lib_bool segment = form < 6u && (forms[form].stack ||
            profiles[profile] < X86_CORE_BASE_CPU_PROFILE_80186);
        const lib_bool enabled = old_if || form == 6u;
        const lib_bool nmi = (requests & 1u) && !segment;
        const lib_bool irq = (requests & 2u) && enabled && !segment &&
            form != 6u && !nmi;
        const lib_u16 next_ip = 0x0100u + forms[form].length;

        x86_core_soft_test_cpu_support_bus_prepare(&state, profiles[profile]);
        state.cpu.data.ax = 0u;
        state.cpu.data.eflags = 2u | (old_if ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u);
        lib_memory_copy(state.memory + 8u, nmi_vector, sizeof(nmi_vector));
        lib_memory_copy(state.memory + 0xc0u, irq_vector, sizeof(irq_vector));
        lib_memory_copy(state.memory + 0x84u, pointer, sizeof(pointer));
        lib_memory_copy(state.memory + 0x0100u, forms[form].code, forms[form].length);
        state.memory[next_ip] = 0x90u;
        state.interrupt = (requests & 2u) != 0u;
        if (requests & 1u) x86_core_soft_cpu_request_nmi(&state.execution);
        x86_core_soft_cpu_execution_refresh(&state.execution);
        ++count;
        if (state.execution.stop_requested || state.faults ||
            state.cpu.data.eip != (nmi ? 0x0200u : (irq ? 0x0400u : next_ip)) ||
            state.acknowledgements != (irq ? 1u : 0u) ||
            state.execution.nmi_pending != ((requests & 1u) && !nmi)) {
            ++failures;
            continue;
        }
        if (!nmi && !irq) {
            x86_core_soft_cpu_execution_refresh(&state.execution);
            if (state.execution.stop_requested || state.faults ||
                state.cpu.data.eip != ((requests & 1u) ? 0x0200u :
                    (((requests & 2u) && enabled) ? 0x0400u : next_ip + 1u)))
                ++failures;
        }
    }
    lib_c_printf("Segment/STI/LSS external shadow cases=%u failures=%u\n",
        (unsigned)count, (unsigned)failures);
    return failures == 0u;
}

static lib_bool x86_core_soft_test_cpu_signal_sti_sequences(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 sequences[][3] = {
        {0xfbu,0x90u,0x90u}, {0xfbu,0xfbu,0x90u},
        {0xfbu,0xfau,0x90u}, {0xfbu,0xf4u,0x90u}
    };
    const lib_u16 irq_vector[] = {0x0400u,0u};
    lib_size profile, sequence;
    lib_u8 old_if;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (sequence = 0u; sequence < sizeof(sequences) / sizeof(sequences[0]); ++sequence)
    for (old_if = 0u; old_if < 2u; ++old_if) {
        x86_core_soft_test_cpu_support_bus_fixture state;
        lib_u16 saved_ip = 0u;
        x86_core_soft_test_cpu_support_bus_prepare(&state, profiles[profile]);
        state.cpu.data.eflags = 2u | (old_if ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u);
        lib_memory_copy(state.memory + 0x100u, sequences[sequence], 3u);
        lib_memory_copy(state.memory + 0xc0u, irq_vector, sizeof(irq_vector));
        state.interrupt = LIB_TRUE;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        if (state.execution.stop_requested || state.faults ||
            state.cpu.data.eip != 0x101u || state.acknowledgements != 0u ||
            !state.interrupt) return LIB_FALSE;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        if (sequence == 1u || sequence == 2u) {
            if (state.cpu.data.eip != 0x102u || state.acknowledgements != 0u ||
                !state.interrupt) return LIB_FALSE;
            x86_core_soft_cpu_execution_refresh(&state.execution);
        }
        lib_memory_copy(&saved_ip, state.memory + state.cpu.data.sp, sizeof(saved_ip));
        if (state.execution.stop_requested || state.faults || state.cpu.data.flagHalt ||
            state.acknowledgements != (sequence == 2u ? 0u : 1u) ||
            state.interrupt != (sequence == 2u) ||
            state.cpu.data.eip != (sequence == 2u ? 0x103u : 0x400u) ||
            (sequence != 2u && saved_ip != (sequence == 1u ? 0x103u : 0x102u)))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_signal_rep_boundary(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    const lib_u16 irq_vector[] = {0x0400u,0u};
    const lib_u8 code[] = {0xf3u,0xa4u};
    lib_size profile;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        x86_core_soft_test_cpu_support_bus_fixture state;
        lib_u16 saved_ip = 0u;
        x86_core_soft_test_cpu_support_bus_prepare(&state, profiles[profile]);
        state.cpu.data.eflags = 2u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        state.cpu.data.cx = 3u;
        state.cpu.data.si = 0x500u;
        state.cpu.data.di = 0x600u;
        state.memory[0x500u] = 0x5au;
        lib_memory_copy(state.memory + 0x100u, code, sizeof(code));
        lib_memory_copy(state.memory + 0xc0u, irq_vector, sizeof(irq_vector));
        state.interrupt = LIB_TRUE;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        lib_memory_copy(&saved_ip, state.memory + state.cpu.data.sp, sizeof(saved_ip));
        if (state.execution.stop_requested || state.faults ||
            state.acknowledgements != 1u || state.interrupt ||
            state.cpu.data.eip != 0x400u || saved_ip != 0x100u ||
            state.cpu.data.cx != 2u || state.cpu.data.si != 0x501u ||
            state.cpu.data.di != 0x601u || state.memory[0x600u] != 0x5au ||
            state.memory[0x601u] != 0u) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_signal_compare_boundary(void)
{
    const lib_u16 vector[] = {0x400u,0u};

    for (lib_u8 scenario = 0u; scenario < 8u; ++scenario) {
        const lib_bool scan = (scenario & 1u) != 0u;
        const lib_bool repne = (scenario & 2u) != 0u;
        const lib_bool step = (scenario & 4u) != 0u;
        const lib_u8 code[] = {repne ? 0xf2u : 0xf3u,scan ? 0xaeu : 0xa6u};
        const lib_u32 last_flags = 2u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | (step ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u) |
            (repne ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF);
        x86_core_soft_test_cpu_support_bus_fixture fixture;
        lib_u16 frame[3];

        x86_core_soft_test_cpu_support_bus_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
        fixture.cpu.data.eax = 0x10u;
        fixture.cpu.data.ecx = 3u;
        fixture.cpu.data.esi = 0x500u;
        fixture.cpu.data.edi = 0x600u;
        fixture.cpu.data.eflags = 2u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF |
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | (step ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF : 0u);
        lib_memory_set(fixture.memory + 0x500u, 0x10u, 3u);
        lib_memory_set(fixture.memory + 0x600u, repne ? 0x0fu : 0x10u, 3u);
        lib_memory_copy(fixture.memory + 0x100u, code, sizeof(code));
        lib_memory_copy(fixture.memory + (step ? 4u : 8u), vector, sizeof(vector));
        fixture.memory[0x400u] = 0xcfu;
        if (!step && !x86_core_soft_cpu_request_nmi(&fixture.execution)) return LIB_FALSE;
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        lib_memory_copy(frame, fixture.memory + fixture.cpu.data.sp, sizeof(frame));
        if (fixture.execution.stop_requested || fixture.faults ||
            fixture.cpu.data.eip != 0x400u || fixture.cpu.data.ecx != 2u ||
            frame[0] != 0x100u || frame[1] != 0u || frame[2] != last_flags ||
            fixture.execution.repeat_compare_flags_valid) {
            lib_c_printf("COMPARE-SIGNAL scenario=%u ip=%x flags=%x/%x\n",
                scenario, fixture.cpu.data.eip, frame[2], last_flags);
            return LIB_FALSE;
        }
        if (step) continue;
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        if (fixture.cpu.data.eip != 0x100u || fixture.execution.repeat_compare_flags_valid)
            return LIB_FALSE;
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        if (fixture.cpu.data.ecx != 1u || !fixture.execution.repeat_compare_flags_valid ||
            fixture.execution.repeat_compare_flags != last_flags) return LIB_FALSE;
        x86_core_soft_cpu_execution_refresh(&fixture.execution);
        if (fixture.cpu.data.ecx != 0u || fixture.cpu.data.eip != 0x102u ||
            fixture.execution.repeat_compare_flags_valid || fixture.faults) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_signal_reset_lifetime(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_size profile;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        x86_core_soft_test_cpu_support_bus_fixture state;
        x86_core_soft_test_cpu_support_bus_prepare(&state, profiles[profile]);
        state.execution.nmi_pending = LIB_TRUE;
        state.execution.nmi_masked = LIB_TRUE;
        state.execution.nmi_in_service = LIB_TRUE;
        state.execution.interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT;
        state.execution.debug_segment_shadow_before = LIB_TRUE;
        state.execution.debug_trap_pending = LIB_TRUE;
        x86_core_soft_cpu_state_reset(&state.execution);
        if (state.execution.nmi_pending || state.execution.nmi_masked ||
            state.execution.nmi_in_service || state.execution.debug_trap_pending ||
            state.execution.debug_segment_shadow_before ||
            state.execution.interrupt_shadow != X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE)
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    if (!x86_core_soft_test_cpu_signal_sti_sequences() || !x86_core_soft_test_cpu_signal_rep_boundary()) return 1;
    if (!x86_core_soft_test_cpu_signal_compare_boundary()) return 1;
    if (!x86_core_soft_test_cpu_signal_reset_lifetime()) return 1;
    if (!x86_core_soft_test_cpu_signal_shadow_matrix()) return 1;
    if (!x86_core_soft_test_cpu_signal_priority_matrix()) return 1;
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_i32 result = 0;

    for (lib_size index = 0u;
         index < sizeof(profiles) / sizeof(profiles[0]); ++index) {
        result |= x86_core_soft_test_cpu_signal_case(profiles[index]);
        result |= x86_core_soft_test_cpu_prefetch_case(profiles[index]);
    }
    result |= x86_core_soft_test_cpu_retirement_observation_retention_case();
    result |= x86_core_soft_test_cpu_run_8088_prefetch_capacity();
    result |= x86_core_soft_test_cpu_run_8088_prefetch_control_and_self_modify();
    result |= x86_core_soft_test_cpu_run_prefetch_refill(X86_CORE_BASE_CPU_PROFILE_8088);
    result |= x86_core_soft_test_cpu_run_prefetch_refill(X86_CORE_BASE_CPU_PROFILE_80486SX);
    if (result != 0) return 1;

    lib_c_printf("%s\n", "CPU-EXECUTION-SIGNAL-PREFETCH:OK");
    lib_c_printf("%s\n", "XT-8088-QUEUE:OK");
    return 0;
}
