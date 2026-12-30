#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "../board_board_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_RESET_LINEAR 0xfffffff0u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_RESET_PHYSICAL 0x000ffff0u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_WINDOW_BYTES 16u

typedef struct ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state {
    lib_u64 advanced_ticks;
} ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state;

typedef lib_i32 (*ibmpc_hardware_test_board_base_composition_control_stack_timing_setup)(x86_core_base_machine_context *machine, void *opaque);

typedef struct ibmpc_hardware_test_board_base_composition_control_stack_timing_interrupt_setup {
    lib_u8 vector;
    lib_i32 set_overflow;
} ibmpc_hardware_test_board_base_composition_control_stack_timing_interrupt_setup;

static void ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_reset(void *opaque)
{
    ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state *state = (ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state *)opaque;

    if (state != LIB_NULL) state->advanced_ticks = 0u;
}

static void ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_advance(void *opaque,
    lib_u64 elapsed_ticks)
{
    ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state *state = (ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state *)opaque;

    if (state != LIB_NULL) state->advanced_ticks += elapsed_ticks;
}

static const x86_core_base_machine_execution_provider ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_provider = {
    ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_reset,
    ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_advance
};

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_prepare(x86_core_base_cpu_profile profile,
    x86_core_base_machine_context **out_machine, ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state *state)
{
    const ibmpc_hardware_board_base_config config = { .cpu_profile = profile };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || state == LIB_NULL ||
        ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_RESET_LINEAR, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_RESET_PHYSICAL,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_WINDOW_BYTES) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine, 0x00001000u,
            0x00001000u, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_WINDOW_BYTES) != LIB_STATUS_OK ||
        !ibmpc_hardware_test_board_base_machine_fixture_bind_freeze_reset(machine,
            &ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_provider, state)) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_run(x86_core_base_machine_context *machine,
    const lib_u8 *program, lib_size program_bytes,
    lib_u64 expected_ticks, ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state *state,
    ibmpc_hardware_test_board_base_composition_control_stack_timing_setup setup, void *opaque)
{
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_profile profile;
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = { [X86_CORE_BASE_CPU_DEBUG_CS] = 0xf000u,
            [X86_CORE_BASE_CPU_DEBUG_EIP] = 0xfff0u }
    };

    return machine != LIB_NULL && program != LIB_NULL && state != LIB_NULL &&
        x86_core_base_machine_reset(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_get_cpu_profile(machine, &profile) == LIB_STATUS_OK &&
        (profile >= X86_CORE_BASE_CPU_PROFILE_80286 ||
            x86_core_base_machine_debug_patch_registers(machine, &entry) == LIB_STATUS_OK) &&
        (setup == LIB_NULL || setup(machine, opaque)) &&
        x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_RESET_LINEAR, program,
            program_bytes) == LIB_STATUS_OK &&
        x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.executed == 1u &&
        result.ticks == expected_ticks && result.elapsed_ticks == expected_ticks &&
        state->advanced_ticks == expected_ticks;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_write_word(x86_core_base_machine_context *machine,
    x86_core_base_cpu_debug_register register_id, lib_u16 value)
{
    lib_u32 previous;

    return x86_core_base_machine_debug_read_register(machine, register_id, &previous) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_write_register(machine, register_id,
            (previous & 0xffff0000u) | value) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(x86_core_base_machine_context *machine,
    x86_core_base_cpu_debug_register register_id, lib_u16 expected)
{
    lib_u32 value;

    return x86_core_base_machine_debug_read_register(machine, register_id, &value) == LIB_STATUS_OK &&
        (lib_u16)value == expected;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_pop(x86_core_base_machine_context *machine, void *opaque)
{
    const lib_u16 value = 0x1234u;

    (void)opaque;
    if (machine == LIB_NULL) return 0;
    if (!ibmpc_hardware_test_board_base_composition_control_stack_timing_write_word(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0x1000u)) return 0;
    return x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) ==
        LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_loop_not_taken(x86_core_base_machine_context *machine, void *opaque)
{
    (void)opaque;
    if (machine == LIB_NULL) return 0;
    if (!ibmpc_hardware_test_board_base_composition_control_stack_timing_write_word(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 1u)) return 0;
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer(x86_core_base_machine_context *machine, void *opaque)
{
    const lib_u16 target = 0xfff5u;
    const lib_u8 nop = 0x90u;

    (void)opaque;
    if (machine == LIB_NULL) return 0;
    if (!ibmpc_hardware_test_board_base_composition_control_stack_timing_write_word(machine, X86_CORE_BASE_CPU_DEBUG_EAX, target)) return 0;
    if (!ibmpc_hardware_test_board_base_composition_control_stack_timing_write_word(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0x1020u)) return 0;
    return x86_core_base_machine_memory_write(machine, 0x1000u, &target,
        sizeof(target)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0x000ffff5u, &nop, sizeof(nop)) ==
        LIB_STATUS_OK && x86_core_base_machine_memory_write(machine, 0x1020u, &target,
            sizeof(target)) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_interrupt(x86_core_base_machine_context *machine, void *opaque)
{
    const ibmpc_hardware_test_board_base_composition_control_stack_timing_interrupt_setup *setup =
        (const ibmpc_hardware_test_board_base_composition_control_stack_timing_interrupt_setup *)opaque;
    const lib_u16 offset = 0xfff5u;
    const lib_u16 segment = 0xf000u;
    const lib_u8 nop = 0x90u;
    lib_u32 vector;

    if (machine == LIB_NULL || setup == LIB_NULL) return 0;
    vector = (lib_u32)setup->vector * 4u;
    if (setup->set_overflow) {
        lib_u32 flags;

        if (x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                &flags) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                flags | X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF) != LIB_STATUS_OK) return 0;
    }
    return
        x86_core_base_machine_memory_write(machine, vector, &offset,
            sizeof(offset)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, vector + sizeof(offset), &segment,
            sizeof(segment)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0x000ffff5u, &nop,
            sizeof(nop)) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_iret(x86_core_base_machine_context *machine, void *opaque)
{
    const lib_u16 frame[] = { 0xfff5u, 0xf000u, 0x0002u };
    const lib_u8 nop = 0x90u;

    (void)opaque;
    if (machine == LIB_NULL) return 0;
    if (!ibmpc_hardware_test_board_base_composition_control_stack_timing_write_word(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0x1020u)) return 0;
    return x86_core_base_machine_memory_write(machine, 0x1020u, frame,
        sizeof(frame)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0x000ffff5u, &nop,
            sizeof(nop)) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_test_profile_rows(x86_core_base_cpu_profile profile,
    lib_u64 call_ticks, lib_u64 jmp_ticks,
    lib_u64 push_ticks, lib_u64 pop_ticks,
    lib_u64 loop_ticks, lib_u64 jcxz_ticks,
    lib_u64 hlt_ticks)
{
    static const lib_u8 call_near[] = {
        0xe8u, 0x02u, 0x00u, 0x90u, 0x90u, 0x90u
    };
    static const lib_u8 jmp_near[] = {
        0xebu, 0x01u, 0x90u, 0x90u
    };
    static const lib_u8 push_register[] = { 0x50u };
    static const lib_u8 pop_register[] = { 0x58u };
    static const lib_u8 loop_not_taken[] = { 0xe2u, 0x00u, 0x90u };
    static const lib_u8 jcxz_not_taken[] = { 0xe3u, 0x00u, 0x90u };
    static const lib_u8 hlt[] = { 0xf4u };
    ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state state = { 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_control_stack_timing_prepare(profile, &machine, &state);

    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, call_near, sizeof(call_near),
            call_ticks, &state, LIB_NULL, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, jmp_near, sizeof(jmp_near), jmp_ticks,
            &state, LIB_NULL, LIB_NULL) || !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff3u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, push_register, sizeof(push_register),
            push_ticks, &state, LIB_NULL, LIB_NULL);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, pop_register, sizeof(pop_register),
            pop_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_pop, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0x1234u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, loop_not_taken, sizeof(loop_not_taken),
            loop_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_loop_not_taken, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, jcxz_not_taken,
            sizeof(jcxz_not_taken), jcxz_ticks, &state,
            ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_loop_not_taken, LIB_NULL);
    }
    if (!failed) {
        const x86_core_base_machine_run_budget budget = { 1u, 0u };
        x86_core_base_machine_run_result result;

        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_CONTROL_STACK_TIMING_RESET_LINEAR, hlt,
                sizeof(hlt)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            result.ticks != hlt_ticks || state.advanced_ticks != hlt_ticks;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_test_80186_stack_rows(void)
{
    static const lib_u8 pusha[] = { 0x60u };
    static const lib_u8 popa[] = { 0x61u };
    static const lib_u8 enter_zero[] = {
        0xc8u, 0x00u, 0x00u, 0x00u
    };
    static const lib_u8 leave[] = { 0xc9u };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u64 pusha_ticks[] = { 36u, 17u, 18u };
    static const lib_u64 popa_ticks[] = { 51u, 19u, 24u };
    static const lib_u64 enter_ticks[] = { 15u, 11u, 10u };
    static const lib_u64 leave_ticks[] = { 8u, 5u, 4u };
    lib_u32 index;

    for (index = 0u; index < sizeof(profiles) / sizeof(profiles[0u]); ++index) {
        ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state state = { 0u };
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_i32 failed = !ibmpc_hardware_test_board_base_composition_control_stack_timing_prepare(profiles[index], &machine, &state);

        if (!failed) {
            failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, pusha, sizeof(pusha),
                pusha_ticks[index], &state, LIB_NULL, LIB_NULL) ||
                !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, popa, sizeof(popa), popa_ticks[index],
                    &state, LIB_NULL, LIB_NULL) ||
                !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, enter_zero, sizeof(enter_zero),
                    enter_ticks[index], &state, LIB_NULL, LIB_NULL) ||
                !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, leave, sizeof(leave), leave_ticks[index],
                    &state, LIB_NULL, LIB_NULL);
        }
        x86_core_base_machine_destroy(machine);
        if (failed) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_test_transfer_shapes(x86_core_base_cpu_profile profile,
    lib_u64 call_register_ticks, lib_u64 call_memory_ticks,
    lib_u64 jmp_register_ticks, lib_u64 jmp_memory_ticks,
    lib_u64 ret_ticks, lib_u64 push_memory_ticks,
    lib_u64 pop_memory_ticks)
{
    static const lib_u8 call_register[] = { 0xffu, 0xd0u };
    static const lib_u8 call_memory[] = {
        0xffu, 0x16u, 0x00u, 0x10u
    };
    static const lib_u8 jmp_register[] = { 0xffu, 0xe0u };
    static const lib_u8 jmp_memory[] = {
        0xffu, 0x26u, 0x00u, 0x10u
    };
    static const lib_u8 ret_near[] = { 0xc3u };
    static const lib_u8 push_memory[] = {
        0xffu, 0x36u, 0x00u, 0x10u
    };
    static const lib_u8 pop_memory[] = {
        0x8fu, 0x06u, 0x00u, 0x10u
    };
    ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state state = { 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_control_stack_timing_prepare(profile, &machine, &state);

    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, call_register, sizeof(call_register),
            call_register_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, call_memory, sizeof(call_memory),
            call_memory_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, jmp_register, sizeof(jmp_register),
            jmp_register_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, jmp_memory, sizeof(jmp_memory),
            jmp_memory_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, ret_near, sizeof(ret_near), ret_ticks,
            &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, push_memory, sizeof(push_memory),
            push_memory_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, pop_memory, sizeof(pop_memory),
            pop_memory_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff4u);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_test_far_direct(x86_core_base_cpu_profile profile,
    lib_u64 call_ticks, lib_u64 jmp_ticks)
{
    static const lib_u8 call_far[] = {
        0x9au, 0xf5u, 0xffu, 0x00u, 0xf0u
    };
    static const lib_u8 jmp_far[] = {
        0xeau, 0xf5u, 0xffu, 0x00u, 0xf0u
    };
    ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state state = { 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_control_stack_timing_prepare(profile, &machine, &state);

    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, call_far, sizeof(call_far), call_ticks,
            &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_CS, 0xf000u) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, jmp_far, sizeof(jmp_far), jmp_ticks,
            &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_transfer, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_CS, 0xf000u) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_control_stack_timing_test_real_interrupt_rows(x86_core_base_cpu_profile profile,
    lib_u64 int_ticks, lib_u64 into_clear_ticks,
    lib_u64 int3_ticks, lib_u64 into_taken_ticks,
    lib_u64 iret_ticks)
{
    static const lib_u8 int_immediate[] = { 0xcdu, 0x20u };
    static const lib_u8 int3[] = { 0xccu };
    static const lib_u8 into_clear[] = { 0xceu };
    static const lib_u8 into_taken[] = { 0xceu };
    static const lib_u8 iret[] = { 0xcfu };
    static const ibmpc_hardware_test_board_base_composition_control_stack_timing_interrupt_setup int_setup = { 0x20u, 0 };
    static const ibmpc_hardware_test_board_base_composition_control_stack_timing_interrupt_setup int3_setup = { 0x03u, 0 };
    static const ibmpc_hardware_test_board_base_composition_control_stack_timing_interrupt_setup into_setup = { 0x04u, 1 };
    ibmpc_hardware_test_board_base_composition_control_stack_timing_timing_state state = { 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_control_stack_timing_prepare(profile, &machine, &state);

    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, int_immediate, sizeof(int_immediate),
            int_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_interrupt, (void *)&int_setup) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_CS, 0xf000u) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, int3, sizeof(int3), int3_ticks, &state,
            ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_interrupt, (void *)&int3_setup) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_CS, 0xf000u) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, into_clear, sizeof(into_clear),
            into_clear_ticks, &state, LIB_NULL, LIB_NULL);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, into_taken, sizeof(into_taken),
            into_taken_ticks, &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_interrupt,
            (void *)&into_setup) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_CS, 0xf000u) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    if (!failed) {
        failed |= !ibmpc_hardware_test_board_base_composition_control_stack_timing_run(machine, iret, sizeof(iret), iret_ticks,
            &state, ibmpc_hardware_test_board_base_composition_control_stack_timing_seed_iret, LIB_NULL) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_CS, 0xf000u) ||
            !ibmpc_hardware_test_board_base_composition_control_stack_timing_word_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xfff5u);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    (void)argc;
    (void)argv;

    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_profile_rows(X86_CORE_BASE_CPU_PROFILE_8086,
            19u, 15u, 11u, 8u, 5u, 6u, 2u)) return 1;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_profile_rows(X86_CORE_BASE_CPU_PROFILE_80186,
            15u, 14u, 10u, 10u, 5u, 5u, 2u)) return 2;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_profile_rows(X86_CORE_BASE_CPU_PROFILE_80286,
            8u, 8u, 3u, 5u, 4u, 4u, 2u)) return 3;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_profile_rows(X86_CORE_BASE_CPU_PROFILE_80386,
            8u, 8u, 2u, 4u, 12u, 6u, 5u)) return 4;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_80186_stack_rows()) return 5;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_transfer_shapes(X86_CORE_BASE_CPU_PROFILE_8086,
            16u, 27u, 11u, 24u, 8u, 22u, 23u)) return 6;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_transfer_shapes(X86_CORE_BASE_CPU_PROFILE_80186,
            13u, 19u, 11u, 17u, 16u, 16u, 20u)) return 7;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_transfer_shapes(X86_CORE_BASE_CPU_PROFILE_80286,
            8u, 12u, 8u, 12u, 12u, 5u, 5u)) return 8;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_transfer_shapes(X86_CORE_BASE_CPU_PROFILE_80386,
            8u, 11u, 8u, 11u, 11u, 5u, 5u)) return 9;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_far_direct(X86_CORE_BASE_CPU_PROFILE_8086, 28u, 15u)) {
        return 10;
    }
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_far_direct(X86_CORE_BASE_CPU_PROFILE_80186, 23u, 14u)) {
        return 11;
    }
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_far_direct(X86_CORE_BASE_CPU_PROFILE_80286, 14u, 12u)) {
        return 12;
    }
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_far_direct(X86_CORE_BASE_CPU_PROFILE_80386, 18u, 13u)) {
        return 13;
    }
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_real_interrupt_rows(X86_CORE_BASE_CPU_PROFILE_8086,
            51u, 4u, 52u, 53u, 24u)) return 14;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_real_interrupt_rows(X86_CORE_BASE_CPU_PROFILE_80186,
            47u, 4u, 45u, 48u, 28u)) return 15;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_real_interrupt_rows(X86_CORE_BASE_CPU_PROFILE_80286,
            24u, 5u, 24u, 25u, 18u)) return 16;
    if (ibmpc_hardware_test_board_base_composition_control_stack_timing_test_real_interrupt_rows(X86_CORE_BASE_CPU_PROFILE_80386,
            37u, 3u, 33u, 35u, 22u)) return 17;
    lib_c_printf("CONTROL-STACK-TIMING:OK\n");
    return 0;
}