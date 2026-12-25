#include "debug_fixture.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "x86-core-base/machine/debug_interface.h"
#include "support/exception_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_RESET_LINEAR 0x000ffff0u
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_RESET_PHYSICAL 0x000ffff0u
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_WINDOW_BYTES 16u

typedef struct x86_core_soft_test_machine_timing_8086_state {
    lib_u32 reads;
    lib_u32 writes;
    lib_u64 advanced_ticks;
} x86_core_soft_test_machine_timing_8086_state;

static lib_status x86_core_soft_test_machine_timing_8086_port_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_timing_8086_state *state = (x86_core_soft_test_machine_timing_8086_state *)owner;

    if (state == LIB_NULL || out_value == LIB_NULL || port != 0x00e0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    ++state->reads;
    *out_value = 0x5au;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_timing_8086_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_timing_8086_state *state = (x86_core_soft_test_machine_timing_8086_state *)owner;

    (void)access_bytes;
    if (state == LIB_NULL || port != 0x00e0u || value > 0xffffu) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    ++state->writes;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_port_provider x86_core_soft_test_machine_timing_8086_port_provider = {
    x86_core_soft_test_machine_timing_8086_port_read,
    x86_core_soft_test_machine_timing_8086_port_write
};

static void x86_core_soft_test_machine_timing_8086_execution_reset(void *opaque)
{
    x86_core_soft_test_machine_timing_8086_state *state = (x86_core_soft_test_machine_timing_8086_state *)opaque;

    if (state != LIB_NULL) state->advanced_ticks = 0u;
}

static void x86_core_soft_test_machine_timing_8086_execution_advance(void *opaque,
    lib_u64 elapsed_ticks)
{
    x86_core_soft_test_machine_timing_8086_state *state = (x86_core_soft_test_machine_timing_8086_state *)opaque;

    if (state != LIB_NULL) state->advanced_ticks += elapsed_ticks;
}

static const x86_core_base_machine_execution_provider x86_core_soft_test_machine_timing_8086_execution_provider = {
    x86_core_soft_test_machine_timing_8086_execution_reset,
    x86_core_soft_test_machine_timing_8086_execution_advance
};

static lib_i32 x86_core_soft_test_machine_timing_8086_prepare(x86_core_base_machine_context **out_machine,
    x86_core_soft_test_machine_timing_8086_state *state)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_8087,
        .ticks_per_instruction = 29u,
        .instruction_timing = { 29u, 7u, 31u, 37u, 41u, 43u }
    };
    const x86_core_base_machine_memory_alias_config alias = {
        X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_RESET_PHYSICAL,
        X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_WINDOW_BYTES
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || state == LIB_NULL ||
        x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_base_machine_install_memory_aliases(machine, &alias, 1u, LIB_FALSE) !=
            LIB_STATUS_OK ||
        x86_core_soft_test_machine_support_exception_block_vector(machine, 6u, state) != LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e0u,
            &x86_core_soft_test_machine_timing_8086_port_provider, state) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_execution_provider(machine, &x86_core_soft_test_machine_timing_8086_execution_provider,
            state) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_load(x86_core_base_machine_context *machine,
    const lib_u8 *program, lib_size program_bytes)
{
    return machine != LIB_NULL && program != LIB_NULL &&
        x86_core_base_machine_reset(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_set_address_clear_mask(machine, 0u) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_RESET_LINEAR, program,
            program_bytes) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_execute(x86_core_base_machine_context *machine,
    lib_u64 instructions, lib_u64 expected_ticks,
    x86_core_soft_test_machine_timing_8086_state *state)
{
    const x86_core_base_machine_run_budget budget = { instructions, 0u };
    x86_core_base_machine_run_result result = { 0 };
    lib_i32 succeeded = machine != LIB_NULL && state != LIB_NULL &&
        x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        result.executed == instructions && result.ticks == expected_ticks &&
        result.elapsed_ticks == expected_ticks && state->advanced_ticks == expected_ticks;

    if (!succeeded) {
        lib_c_printf("8086 ledger expected=%llu actual=%llu executed=%llu reason=%d advanced=%llu\n",
            expected_ticks, result.ticks, result.executed, result.reason,
            state == LIB_NULL ? 0u : state->advanced_ticks);
    }
    return succeeded;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_case(const lib_u8 *program,
    lib_size program_bytes, lib_u64 instructions,
    lib_u64 expected_ticks)
{
    x86_core_soft_test_machine_timing_8086_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 prepared = x86_core_soft_test_machine_timing_8086_prepare(&machine, &state);
    lib_i32 loaded = prepared && x86_core_soft_test_machine_timing_8086_load(machine, program, program_bytes);
    lib_i32 executed = loaded && x86_core_soft_test_machine_timing_8086_execute(machine, instructions,
        expected_ticks, &state);
    lib_i32 failed = !prepared || !loaded || !executed;

    if (failed) {
        lib_c_printf("8086 ledger case opcode=%u prepared=%d loaded=%d executed=%d\n",
            program == LIB_NULL ? 0u : program[0], prepared, loaded, executed);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_baseline(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 clc[] = { 0xf8u };
    static const lib_u8 aaa[] = { 0x37u };
    static const lib_u8 cmc[] = { 0xf5u };
    static const lib_u8 cld[] = { 0xfcu };
    static const lib_u8 cli[] = { 0xfau };
    static const lib_u8 stc[] = { 0xf9u };
    static const lib_u8 std[] = { 0xfdu };
    static const lib_u8 sti[] = { 0xfbu };
    static const lib_u8 lahf[] = { 0x9fu };
    static const lib_u8 sahf[] = { 0x9eu };
    static const lib_u8 mov_ax_es[] = { 0x8cu, 0xc0u };
    static const lib_u8 xchg_register[] = { 0x87u, 0xc1u };
    static const lib_u8 mov_immediate[] = { 0xb8u, 0x34u, 0x12u };
    static const lib_u8 mov_register[] = { 0x8bu, 0xc1u };

    return x86_core_soft_test_machine_timing_8086_case(nop, sizeof(nop), 1u, 3u) ||
        x86_core_soft_test_machine_timing_8086_case(clc, sizeof(clc), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(aaa, sizeof(aaa), 1u, 4u) ||
        x86_core_soft_test_machine_timing_8086_case(cmc, sizeof(cmc), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(cld, sizeof(cld), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(cli, sizeof(cli), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(stc, sizeof(stc), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(std, sizeof(std), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(sti, sizeof(sti), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(lahf, sizeof(lahf), 1u, 4u) ||
        x86_core_soft_test_machine_timing_8086_case(sahf, sizeof(sahf), 1u, 4u) ||
        x86_core_soft_test_machine_timing_8086_case(mov_ax_es, sizeof(mov_ax_es), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(xchg_register, sizeof(xchg_register), 1u, 4u) ||
        x86_core_soft_test_machine_timing_8086_case(mov_immediate, sizeof(mov_immediate), 1u, 4u) ||
        x86_core_soft_test_machine_timing_8086_case(mov_register, sizeof(mov_register), 1u, 2u);
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_memory(void)
{
    static const lib_u8 read_direct[] = { 0x8bu, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 write_direct[] = { 0x89u, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 read_odd[] = { 0x8bu, 0x0eu, 0x01u, 0x10u };
    static const lib_u8 read_override[] = { 0x26u, 0x8bu, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 read_indexed[] = { 0x8bu, 0x8bu, 0x00u, 0x10u };
    static const lib_u8 lock_add_memory[] = {
        0xf0u, 0x01u, 0x06u, 0x00u, 0x10u
    };
    static const lib_u8 moffs_read_odd[] = { 0xa1u, 0x01u, 0x10u };
    static const lib_u8 moffs_write_odd[] = { 0xa3u, 0x01u, 0x10u };
    static const lib_u8 esc_memory_odd[] = {
        0xd8u, 0x06u, 0x01u, 0x10u
    };
    const lib_u16 value = 0x5aa5u;
    x86_core_soft_test_machine_timing_8086_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_8086_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, read_direct, sizeof(read_direct)) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 14u, &state) ||
            !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, value);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, write_direct, sizeof(write_direct)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, value) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 15u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, read_odd, sizeof(read_odd)) ||
            x86_core_base_machine_memory_write(machine, 0x1001u, &value, sizeof(value)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 18u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, read_override,
            sizeof(read_override)) || x86_core_base_machine_memory_write(machine, 0x1000u,
                &value, sizeof(value)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 16u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, read_indexed, sizeof(read_indexed)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0u) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 20u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, moffs_read_odd,
            sizeof(moffs_read_odd)) || x86_core_base_machine_memory_write(machine, 0x1001u,
                &value, sizeof(value)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 14u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, moffs_write_odd,
            sizeof(moffs_write_odd)) || !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, value) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 14u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, lock_add_memory,
            sizeof(lock_add_memory)) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 1u) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 24u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, esc_memory_odd,
            sizeof(esc_memory_odd)) || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 18u,
                &state);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_alu_and_cmp_forms(void)
{
    static const lib_u8 alu_bases[] = {
        0x00u, 0x08u, 0x10u, 0x18u, 0x20u, 0x28u, 0x30u
    };
    lib_u8 index;

    for (index = 0u; index < sizeof(alu_bases); ++index) {
        lib_u8 group = index;
        lib_u8 base = alu_bases[index];
        lib_u8 register_register[] = { (lib_u8)(base + 3u), 0xc1u };
        lib_u8 register_memory[] = {
            (lib_u8)(base + 3u), 0x06u, 0x00u, 0x10u
        };
        lib_u8 memory_register[] = {
            (lib_u8)(base + 1u), 0x06u, 0x00u, 0x10u
        };
        lib_u8 register_immediate[] = {
            0x81u, (lib_u8)(0xc0u | (group << 3u)), 0x01u, 0x00u
        };
        lib_u8 memory_immediate[] = {
            0x81u, (lib_u8)(0x06u | (group << 3u)), 0x00u, 0x10u,
            0x01u, 0x00u
        };
        lib_u8 accumulator_immediate[] = {
            (lib_u8)(base + 5u), 0x01u, 0x00u
        };

        if (x86_core_soft_test_machine_timing_8086_case(register_register, sizeof(register_register), 1u, 3u) ||
            x86_core_soft_test_machine_timing_8086_case(register_memory, sizeof(register_memory), 1u, 15u) ||
            x86_core_soft_test_machine_timing_8086_case(memory_register, sizeof(memory_register), 1u, 22u) ||
            x86_core_soft_test_machine_timing_8086_case(register_immediate, sizeof(register_immediate), 1u, 4u) ||
            x86_core_soft_test_machine_timing_8086_case(memory_immediate, sizeof(memory_immediate), 1u, 23u) ||
            x86_core_soft_test_machine_timing_8086_case(accumulator_immediate, sizeof(accumulator_immediate),
                1u, 4u)) return 1;
    }
    return x86_core_soft_test_machine_timing_8086_case((const lib_u8[]){ 0x3bu, 0xc1u }, 2u,
        1u, 3u) || x86_core_soft_test_machine_timing_8086_case((const lib_u8[]){
            0x3bu, 0x06u, 0x00u, 0x10u }, 4u, 1u, 15u) ||
        x86_core_soft_test_machine_timing_8086_case((const lib_u8[]){
            0x39u, 0x06u, 0x00u, 0x10u }, 4u, 1u, 15u) ||
        x86_core_soft_test_machine_timing_8086_case((const lib_u8[]){ 0x81u, 0xf8u, 0x01u, 0x00u },
            4u, 1u, 4u) || x86_core_soft_test_machine_timing_8086_case((const lib_u8[]){
            0x81u, 0x3eu, 0x00u, 0x10u, 0x01u, 0x00u }, 6u, 1u, 16u) ||
        x86_core_soft_test_machine_timing_8086_case((const lib_u8[]){ 0x3du, 0x01u, 0x00u },
            3u, 1u, 4u);
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_primary_remaining_forms(void)
{
    static const lib_u8 test_register[] = { 0x85u, 0xc1u };
    static const lib_u8 test_memory[] = { 0x85u, 0x06u, 0x00u, 0x10u };
    static const lib_u8 test_register_immediate[] = {
        0xf7u, 0xc0u, 0x01u, 0x00u
    };
    static const lib_u8 test_memory_immediate[] = {
        0xf7u, 0x06u, 0x00u, 0x10u, 0x01u, 0x00u
    };
    static const lib_u8 test_accumulator[] = { 0xa9u, 0x01u, 0x00u };
    static const lib_u8 inc_register[] = { 0x40u };
    static const lib_u8 dec_register[] = { 0x48u };
    static const lib_u8 inc_byte_register[] = { 0xfeu, 0xc0u };
    static const lib_u8 dec_byte_register[] = { 0xfeu, 0xc8u };
    static const lib_u8 inc_memory[] = { 0xffu, 0x06u, 0x00u, 0x10u };
    static const lib_u8 dec_memory[] = { 0xffu, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 not_register[] = { 0xf7u, 0xd0u };
    static const lib_u8 neg_register[] = { 0xf7u, 0xd8u };
    static const lib_u8 not_memory[] = { 0xf7u, 0x16u, 0x00u, 0x10u };
    static const lib_u8 neg_memory[] = { 0xf7u, 0x1eu, 0x00u, 0x10u };
    static const lib_u8 xchg_ax_register[] = { 0x91u };
    static const lib_u8 xchg_memory[] = { 0x87u, 0x06u, 0x00u, 0x10u };
    static const lib_u8 mov_memory_immediate[] = {
        0xc7u, 0x06u, 0x00u, 0x10u, 0x01u, 0x00u
    };

    return x86_core_soft_test_machine_timing_8086_case(test_register, sizeof(test_register), 1u, 3u) ||
        x86_core_soft_test_machine_timing_8086_case(test_memory, sizeof(test_memory), 1u, 15u) ||
        x86_core_soft_test_machine_timing_8086_case(test_register_immediate, sizeof(test_register_immediate),
            1u, 5u) || x86_core_soft_test_machine_timing_8086_case(test_memory_immediate,
                sizeof(test_memory_immediate), 1u, 17u) ||
        x86_core_soft_test_machine_timing_8086_case(test_accumulator, sizeof(test_accumulator), 1u, 4u) ||
        x86_core_soft_test_machine_timing_8086_case(inc_register, sizeof(inc_register), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(dec_register, sizeof(dec_register), 1u, 2u) ||
        x86_core_soft_test_machine_timing_8086_case(inc_byte_register, sizeof(inc_byte_register), 1u, 3u) ||
        x86_core_soft_test_machine_timing_8086_case(dec_byte_register, sizeof(dec_byte_register), 1u, 3u) ||
        x86_core_soft_test_machine_timing_8086_case(inc_memory, sizeof(inc_memory), 1u, 21u) ||
        x86_core_soft_test_machine_timing_8086_case(dec_memory, sizeof(dec_memory), 1u, 21u) ||
        x86_core_soft_test_machine_timing_8086_case(not_register, sizeof(not_register), 1u, 3u) ||
        x86_core_soft_test_machine_timing_8086_case(neg_register, sizeof(neg_register), 1u, 3u) ||
        x86_core_soft_test_machine_timing_8086_case(not_memory, sizeof(not_memory), 1u, 22u) ||
        x86_core_soft_test_machine_timing_8086_case(neg_memory, sizeof(neg_memory), 1u, 22u) ||
        x86_core_soft_test_machine_timing_8086_case(xchg_ax_register, sizeof(xchg_ax_register), 1u, 3u) ||
        x86_core_soft_test_machine_timing_8086_case(xchg_memory, sizeof(xchg_memory), 1u, 23u) ||
        x86_core_soft_test_machine_timing_8086_case(mov_memory_immediate, sizeof(mov_memory_immediate),
            1u, 16u);
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_segment_and_pointer_transfers(void)
{
    static const lib_u8 sreg_to_register[] = { 0x8cu, 0xc0u };
    static const lib_u8 sreg_to_memory[] = { 0x8cu, 0x06u, 0x00u, 0x10u };
    static const lib_u8 sreg_from_register[] = { 0x8eu, 0xc0u };
    static const lib_u8 sreg_from_memory[] = { 0x8eu, 0x06u, 0x00u, 0x10u };
    static const lib_u8 lds_memory[] = { 0xc5u, 0x1eu, 0x00u, 0x10u };
    static const lib_u8 les_memory[] = { 0xc4u, 0x1eu, 0x00u, 0x10u };
    const lib_u16 segment = 0x0800u;
    const lib_u16 pointer[2] = { 0x2000u, 0x0800u };
    x86_core_soft_test_machine_timing_8086_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_8086_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, sreg_to_register,
            sizeof(sreg_to_register)) || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 2u,
                &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, sreg_to_memory,
            sizeof(sreg_to_memory)) || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 15u,
                &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, sreg_from_register,
            sizeof(sreg_from_register)) || !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, segment) || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 2u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, sreg_from_memory,
            sizeof(sreg_from_memory)) || x86_core_base_machine_memory_write(machine, 0x1000u,
                &segment, sizeof(segment)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 14u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, lds_memory, sizeof(lds_memory)) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, pointer, sizeof(pointer)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 22u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, les_memory, sizeof(les_memory)) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, pointer, sizeof(pointer)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 22u, &state);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_wait_ticks(void)
{
    static const lib_u8 wait[] = { 0x9bu };
    x86_core_soft_test_machine_timing_8086_state state = { 0u, 0u, 0u };
    x86_core_base_machine_run_result result = {0};
    lib_u8 advanced = LIB_FALSE;
    lib_u8 attempts;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_8086_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, wait, sizeof(wait)) ||
            (x86_core_soft_fpu_begin_command(machine->fpu, 0xdbu, 0xe3u), 0) ||
            (x86_core_soft_fpu_advance(machine->fpu, 2u), 0) ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            result.executed != 1u || result.ticks != 3u ||
            result.elapsed_ticks != 3u || state.advanced_ticks != 3u;
    }
    for (attempts = 0u; !failed && attempts != 8u &&
            x86_core_soft_cpu_is_halted(machine->executor_cpu_execution); ++attempts) {
        advanced = LIB_FALSE;
        failed |= x86_core_base_machine_advance_to_next_deadline(machine, &advanced) !=
            LIB_STATUS_OK || !advanced;
    }
    failed |= x86_core_soft_cpu_is_halted(machine->executor_cpu_execution) ||
        x86_core_soft_fpu_ticks_until_completion(machine->fpu, &(lib_u64){0}) !=
            LIB_STATUS_INVALID_STATE;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_group3_operand_model(void)
{
    static const lib_u8 mul_r8[] = { 0xf6u, 0xe3u };
    static const lib_u8 mul_r16[] = { 0xf7u, 0xe3u };
    static const lib_u8 imul_r8[] = { 0xf6u, 0xebu };
    static const lib_u8 imul_r16[] = { 0xf7u, 0xebu };
    static const lib_u8 div_r8[] = { 0xf6u, 0xf3u };
    static const lib_u8 div_r16[] = { 0xf7u, 0xf3u };
    static const lib_u8 idiv_r8[] = { 0xf6u, 0xfbu };
    static const lib_u8 idiv_r16[] = { 0xf7u, 0xfbu };
    static const lib_u8 mul_m8[] = { 0xf6u, 0x26u, 0x00u, 0x10u };
    static const lib_u8 mul_m16[] = { 0xf7u, 0x26u, 0x00u, 0x10u };
    static const lib_u8 imul_m8[] = { 0xf6u, 0x2eu, 0x00u, 0x10u };
    static const lib_u8 imul_m16[] = { 0xf7u, 0x2eu, 0x00u, 0x10u };
    static const lib_u8 div_m8[] = { 0xf6u, 0x36u, 0x00u, 0x10u };
    static const lib_u8 div_m16[] = { 0xf7u, 0x36u, 0x00u, 0x10u };
    static const lib_u8 idiv_m8[] = { 0xf6u, 0x3eu, 0x00u, 0x10u };
    static const lib_u8 idiv_m16[] = { 0xf7u, 0x3eu, 0x00u, 0x10u };
    const lib_u8 operand8 = 3u;
    const lib_u16 operand16 = 3u;
    x86_core_soft_test_machine_timing_8086_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_8086_prepare(&machine, &state);

#define X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(bytes, expected, setup) \
    do { \
        if (!failed) { \
            failed |= !x86_core_soft_test_machine_timing_8086_load(machine, bytes, sizeof(bytes)) || \
                !(setup) || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, expected, &state); \
        } \
    } while (0)
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(bytes, expected, setup, value, size) \
    do { \
        if (!failed) { \
            failed |= !x86_core_soft_test_machine_timing_8086_load(machine, bytes, sizeof(bytes)) || \
                x86_core_base_machine_memory_write(machine, 0x1000u, value, size) != \
                    LIB_STATUS_OK || !(setup) || \
                !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, expected, &state); \
        } \
    } while (0)

    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(mul_r8, 71u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 2u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(mul_r8, 70u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(mul_r8, 77u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0xffu) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(mul_r16, 119u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 2u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(imul_r8, 91u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 2u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(imul_r8, 98u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0x80u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 1u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(imul_r16, 139u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 2u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(div_r8, 81u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 6u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(div_r8, 80u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 1u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(div_r8, 88u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0xffu) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 1u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(div_r16, 145u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 6u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(idiv_r8, 111u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 6u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE(idiv_r16, 175u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 6u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 3u)));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(mul_m8, 83u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 2u)), &operand8, sizeof(operand8));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(mul_m16, 131u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 2u)), &operand16, sizeof(operand16));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(imul_m8, 103u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 2u)), &operand8, sizeof(operand8));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(imul_m16, 151u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 2u)), &operand16, sizeof(operand16));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(div_m8, 93u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 6u)), &operand8, sizeof(operand8));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(div_m16, 157u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 6u)),
        &operand16, sizeof(operand16));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(idiv_m8, 123u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 6u)), &operand8, sizeof(operand8));
    X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE(idiv_m16, 187u,
        (x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0u) &&
            x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 6u)),
        &operand16, sizeof(operand16));

#undef X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_MEMORY_CASE
#undef X86_CORE_SOFT_TEST_MACHINE_TIMING_8086_GROUP3_REGISTER_CASE
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_group2_forms(void)
{
    static const lib_u8 extensions[] = {
        0u, 1u, 2u, 3u, 4u, 5u, 7u
    };
    lib_u8 index;
    const lib_u16 value = 0x5aa5u;

    for (index = 0u; index < sizeof(extensions); ++index) {
        lib_u8 extension = extensions[index];
        lib_u8 register_one[] = {
            0xd0u, (lib_u8)(0xc0u | (extension << 3u))
        };
        lib_u8 register_cl[] = {
            0xd2u, (lib_u8)(0xc0u | (extension << 3u))
        };
        lib_u8 memory_one[] = {
            0xd1u, (lib_u8)(0x06u | (extension << 3u)), 0x00u, 0x10u
        };
        lib_u8 memory_cl[] = {
            0xd3u, (lib_u8)(0x06u | (extension << 3u)), 0x00u, 0x10u
        };
        x86_core_soft_test_machine_timing_8086_state state = { 0u, 0u, 0u };
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_i32 failed = !x86_core_soft_test_machine_timing_8086_prepare(&machine, &state);

        if (!failed) {
            failed |= !x86_core_soft_test_machine_timing_8086_load(machine, register_one,
                sizeof(register_one)) || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 2u,
                    &state);
        }
        if (!failed) {
            failed |= !x86_core_soft_test_machine_timing_8086_load(machine, register_cl,
                sizeof(register_cl)) || !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 2u) ||
                !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 16u, &state);
        }
        if (!failed) {
            failed |= !x86_core_soft_test_machine_timing_8086_load(machine, memory_one, sizeof(memory_one)) ||
                x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) !=
                    LIB_STATUS_OK || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 21u, &state);
        }
        if (!failed) {
            failed |= !x86_core_soft_test_machine_timing_8086_load(machine, memory_cl, sizeof(memory_cl)) ||
                x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) !=
                    LIB_STATUS_OK || !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 2u) ||
                !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 34u, &state);
        }
        x86_core_base_machine_destroy(machine);
        if (failed) return 1;
    }
    return x86_core_soft_test_machine_timing_8086_case((const lib_u8[]){
        0x26u, 0xd1u, 0x06u, 0x01u, 0x10u }, 5u, 1u, 31u);
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_control_repeat_and_ports(void)
{
    static const lib_u8 taken[] = { 0x74u, 0x01u, 0x90u, 0x90u };
    static const lib_u8 not_taken[] = { 0x75u, 0x01u, 0x90u, 0x90u };
    static const lib_u8 movsb[] = { 0xa4u };
    static const lib_u8 segment_movsb[] = { 0x26u, 0xa4u };
    static const lib_u8 movsw[] = { 0xa5u };
    static const lib_u8 rep_movsb[] = { 0xf3u, 0xa4u };
    static const lib_u8 segment_rep_movsb[] = { 0x26u, 0xf3u, 0xa4u };
    static const lib_u8 source[] = { 0x11u, 0x22u, 0x33u };
    static const lib_u8 in_immediate[] = { 0xe4u, 0xe0u };
    static const lib_u8 in_dx[] = { 0xecu };
    static const lib_u8 out_immediate[] = { 0xe6u, 0xe0u };
    static const lib_u8 out_dx[] = { 0xeeu };
    x86_core_soft_test_machine_timing_8086_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_8086_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, taken, sizeof(taken)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 16u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, not_taken, sizeof(not_taken)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 4u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, movsb, sizeof(movsb)) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 18u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, segment_movsb,
            sizeof(segment_movsb)) || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 20u,
                &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, movsw, sizeof(movsw)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0x1001u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0x1101u) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 26u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, rep_movsb, sizeof(rep_movsb)) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, source, sizeof(source)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 3u) ||
                !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0x1000u) ||
                !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0x1100u) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 3u, 60u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, segment_rep_movsb,
            sizeof(segment_rep_movsb)) || x86_core_base_machine_memory_write(machine,
                0x1000u, source, sizeof(source)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 3u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0x1000u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0x1100u) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 3u, 66u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, in_immediate, sizeof(in_immediate)) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 10u, &state) || state.reads != 1u;
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, in_dx, sizeof(in_dx)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0x00e0u) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 8u, &state) || state.reads != 2u;
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, out_immediate,
            sizeof(out_immediate)) || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 10u,
                &state) || state.writes != 1u;
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, out_dx, sizeof(out_dx)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0x00e0u) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 8u, &state) || state.writes != 2u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_8086_test_fallback_fault_budget_and_overflow(void)
{
    static const lib_u8 group2[] = { 0xd0u, 0xc0u };
    static const lib_u8 fault[] = { 0x66u, 0x90u };
    static const lib_u8 maximum[] = { 0x26u, 0x89u, 0x8bu, 0x00u, 0x10u };
    static const lib_u8 nop[] = { 0x90u };
    const x86_core_base_machine_run_budget one = { 1u, 0u };
    const x86_core_base_machine_run_budget insufficient = { 1u, 26u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_timing_8086_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_8086_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, group2, sizeof(group2)) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 2u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, nop, sizeof(nop)) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 3u, &state) ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            machine->elapsed_ticks != 0u || state.advanced_ticks != 0u ||
            !x86_core_soft_test_machine_timing_8086_load(machine, nop, sizeof(nop)) ||
            !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 3u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, nop, sizeof(nop)) ||
            x86_core_base_machine_request_stop(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_REQUESTED || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != 0u ||
            state.advanced_ticks != 0u;
    }
    /* REAL_UD_TERMINAL_IVT_REJECT: vector 6 cannot be read. */
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, fault, sizeof(fault)) ||
            x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_INTERNAL_ERROR ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != 0u ||
            state.advanced_ticks != 0u;
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, maximum, sizeof(maximum)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 1u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0x5aa5u) ||
            x86_core_base_machine_run(machine, insufficient, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 0u ||
            result.ticks != 0u || !x86_core_soft_test_machine_timing_8086_execute(machine, 1u, 27u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_8086_load(machine, nop, sizeof(nop));
    }
    if (!failed) {
        machine->elapsed_ticks = LIB_UINT64_MAX - 2u;
        state.advanced_ticks = 0u;
        failed |= x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_INTERNAL_ERROR ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != LIB_UINT64_MAX - 2u ||
            machine->elapsed_ticks != LIB_UINT64_MAX - 2u || state.advanced_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failure = x86_core_soft_test_machine_timing_8086_test_baseline() ? 1 :
        x86_core_soft_test_machine_timing_8086_test_memory() ? 2 :
        x86_core_soft_test_machine_timing_8086_test_alu_and_cmp_forms() ? 3 :
        x86_core_soft_test_machine_timing_8086_test_primary_remaining_forms() ? 4 :
        x86_core_soft_test_machine_timing_8086_test_segment_and_pointer_transfers() ? 5 :
        x86_core_soft_test_machine_timing_8086_test_wait_ticks() ? 6 :
        x86_core_soft_test_machine_timing_8086_test_group3_operand_model() ? 7 :
        x86_core_soft_test_machine_timing_8086_test_group2_forms() ? 8 :
        x86_core_soft_test_machine_timing_8086_test_control_repeat_and_ports() ? 9 :
        x86_core_soft_test_machine_timing_8086_test_fallback_fault_budget_and_overflow() ? 10 : 0;

    if (failure != 0) {
        lib_c_printf("8086-INSTRUCTION-TIMING-LEDGER:FAIL:%d\n",
            failure);
        return failure;
    }
    lib_c_printf("8086-INSTRUCTION-TIMING-LEDGER:OK\n");
    return 0;
}
