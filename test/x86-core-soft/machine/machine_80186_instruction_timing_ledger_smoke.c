#include "debug_fixture.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "x86-core-base/machine/debug_interface.h"
#include "support/exception_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE_TIMING_80186_RESET_LINEAR 0x000ffff0u
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_80186_RESET_PHYSICAL 0x000ffff0u

typedef struct x86_core_soft_test_machine_timing_80186_state {
    lib_u32 reads;
    lib_u32 writes;
    lib_u64 advanced_ticks;
} x86_core_soft_test_machine_timing_80186_state;

static lib_status x86_core_soft_test_machine_timing_80186_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_timing_80186_state *state = (x86_core_soft_test_machine_timing_80186_state *)owner;

    if (state == LIB_NULL || out_value == LIB_NULL || port != 0x00e0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    ++state->reads;
    *out_value = 0x5au;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_timing_80186_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_timing_80186_state *state = (x86_core_soft_test_machine_timing_80186_state *)owner;

    (void)access_bytes;
    if (state == LIB_NULL || port != 0x00e0u || value > 0xffffu)
        return LIB_STATUS_INVALID_ARGUMENT;
    ++state->writes;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_port_provider x86_core_soft_test_machine_timing_80186_ports = {
    x86_core_soft_test_machine_timing_80186_read, x86_core_soft_test_machine_timing_80186_write
};

static void x86_core_soft_test_machine_timing_80186_reset(void *opaque)
{
    x86_core_soft_test_machine_timing_80186_state *state = (x86_core_soft_test_machine_timing_80186_state *)opaque;
    if (state != LIB_NULL) state->advanced_ticks = 0u;
}

static void x86_core_soft_test_machine_timing_80186_advance(void *opaque, lib_u64 ticks)
{
    x86_core_soft_test_machine_timing_80186_state *state = (x86_core_soft_test_machine_timing_80186_state *)opaque;
    if (state != LIB_NULL) state->advanced_ticks += ticks;
}

static const x86_core_base_machine_execution_provider x86_core_soft_test_machine_timing_80186_execution = {
    x86_core_soft_test_machine_timing_80186_reset, x86_core_soft_test_machine_timing_80186_advance
};

static lib_i32 x86_core_soft_test_machine_timing_80186_prepare(x86_core_base_machine_context **out_machine,
    x86_core_soft_test_machine_timing_80186_state *state)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80186,
        .ticks_per_instruction = 29u,
        .instruction_timing = { 29u, 7u, 31u, 37u, 41u, 43u }
    };
    const x86_core_base_machine_memory_alias_config alias = {
        X86_CORE_SOFT_TEST_MACHINE_TIMING_80186_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_TIMING_80186_RESET_PHYSICAL, 16u
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || state == LIB_NULL ||
        x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_base_machine_install_memory_aliases(machine, &alias, 1u, LIB_FALSE) !=
            LIB_STATUS_OK ||
        x86_core_soft_test_machine_support_exception_block_vector(machine, 6u, state) != LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine,
            0x00e0u, 0x00e0u, &x86_core_soft_test_machine_timing_80186_ports, state) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_execution_provider(machine, &x86_core_soft_test_machine_timing_80186_execution,
            state) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_load(x86_core_base_machine_context *machine,
    const lib_u8 *program, lib_size bytes)
{
    return x86_core_base_machine_reset(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_80186_RESET_LINEAR,
            program, bytes) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_run(x86_core_base_machine_context *machine, x86_core_soft_test_machine_timing_80186_state *state,
    lib_u64 instructions, lib_u64 ticks)
{
    const x86_core_base_machine_run_budget budget = { instructions, 0u };
    x86_core_base_machine_run_result result;

    return x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        result.executed == instructions && result.ticks == ticks &&
        result.elapsed_ticks == ticks && state->advanced_ticks == ticks;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_case(const lib_u8 *program, lib_size bytes,
    lib_u64 ticks)
{
    x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80186_load(machine, program, bytes) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, ticks);

    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_lea(void)
{
    static const lib_u8 program[] = { 0x8du, 0x1eu, 0x00u, 0x10u };
    x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80186_load(machine, program, sizeof(program)) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 6u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EBX,
            0xffffu, 0x1000u);

    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_pointer_loads(void)
{
    static const lib_u8 lds[] = { 0xc5u, 0x1eu, 0x00u, 0x10u };
    static const lib_u8 les[] = { 0xc4u, 0x1eu, 0x00u, 0x10u };
    static const lib_u16 pointer[] = { 0x2000u, 0x0800u };
    x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, lds, sizeof(lds)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, pointer, sizeof(pointer)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 18u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EBX,
            0xffffu, 0x2000u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_DS,
            0xffffffffu, 0x0800u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, les, sizeof(les)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, pointer, sizeof(pointer)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 18u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EBX,
            0xffffu, 0x2000u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ES,
            0xffffffffu, 0x0800u);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_bound(void)
{
    static const lib_u8 program[] = { 0x62u, 0x06u, 0x00u, 0x10u };
    static const lib_u16 bounds[] = { 0x1000u, 0x2000u };
    x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80186_load(machine, program, sizeof(program)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, bounds, sizeof(bounds)) !=
            LIB_STATUS_OK ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            0xffffu, 0x1800u) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 34u);

    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_alu_matrix(void)
{
    static const lib_u8 bases[] = {
        0x00u, 0x08u, 0x10u, 0x18u, 0x20u, 0x28u, 0x30u
    };
    static const lib_u64 ticks[] = { 3u, 10u, 10u, 4u, 16u, 4u };
    lib_size operation;
    lib_size form;

    for (operation = 0u; operation < sizeof(bases) / sizeof(bases[0]); ++operation) {
        for (form = 0u; form < sizeof(ticks) / sizeof(ticks[0]); ++form) {
            lib_u8 program[5] = { 0 };
            lib_size bytes;
            const lib_u16 value = 1u;
            x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
            x86_core_base_machine_context *machine = LIB_NULL;
            lib_i32 failed;

            switch (form) {
            case 0u: program[0] = bases[operation] + 2u; program[1] = 0xc1u;
                bytes = 2u; break;
            case 1u: program[0] = bases[operation] + 2u; program[1] = 0x06u;
                program[2] = 0u; program[3] = 0x10u; bytes = 4u; break;
            case 2u: program[0] = bases[operation]; program[1] = 0x0eu;
                program[2] = 0u; program[3] = 0x10u; bytes = 4u; break;
            case 3u: program[0] = 0x80u; program[1] =
                (lib_u8)(0xc0u | (operation << 3u)); program[2] = 1u;
                bytes = 3u; break;
            case 4u: program[0] = 0x80u; program[1] =
                (lib_u8)(0x06u | (operation << 3u)); program[2] = 0u;
                program[3] = 0x10u; program[4] = 1u; bytes = 5u; break;
            default: program[0] = bases[operation] + 4u; program[1] = 1u;
                bytes = 2u; break;
            }
            failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
                !x86_core_soft_test_machine_timing_80186_load(machine, program, bytes) ||
                x86_core_base_machine_memory_write(machine, 0x1000u, &value,
                    sizeof(value)) != LIB_STATUS_OK ||
                !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
                    0xffffu, 1u) ||
                !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX,
                    0xffffu, 1u) ||
                !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, ticks[form]);
            x86_core_base_machine_destroy(machine);
            if (failed) {
                lib_c_printf("I186 ALU timing case failed: operation=%u form=%u\n",
                    (lib_u32)operation, (lib_u32)form);
                return 1;
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_cmp_test_matrix(void)
{
    typedef struct timing_80186_recipe {
        lib_u8 program[5];
        lib_size bytes;
        lib_u64 ticks;
    } timing_80186_recipe;
    static const timing_80186_recipe recipes[] = {
        { { 0x3au,0xc1u }, 2u, 3u }, { { 0x3au,0x06u,0u,0x10u }, 4u, 10u },
        { { 0x38u,0x0eu,0u,0x10u }, 4u, 10u }, { { 0x80u,0xf8u,1u }, 3u, 3u },
        { { 0x80u,0x3eu,0u,0x10u,1u }, 5u, 10u }, { { 0x3cu,1u }, 2u, 4u },
        { { 0x84u,0xc1u }, 2u, 3u }, { { 0x84u,0x06u,0u,0x10u }, 4u, 10u },
        { { 0xf6u,0xc0u,1u }, 3u, 4u }, { { 0xf6u,0x06u,0u,0x10u,1u }, 5u, 10u },
        { { 0xa8u,1u }, 2u, 4u }
    };
    lib_size index;

    for (index = 0u; index < sizeof(recipes) / sizeof(recipes[0]); ++index) {
        const lib_u16 value = 1u;
        x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
            !x86_core_soft_test_machine_timing_80186_load(machine, recipes[index].program,
                recipes[index].bytes) || x86_core_base_machine_memory_write(machine,
                0x1000u, &value, sizeof(value)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
                0xffffu, 1u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX,
                0xffffu, 1u) ||
            !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, recipes[index].ticks);

        x86_core_base_machine_destroy(machine);
        if (failed) {
            lib_c_printf("I186 CMP/TEST timing case failed: index=%u\n",
                (lib_u32)index);
            return 1;
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_adjustment_matrix(void)
{
    typedef struct timing_80186_adjustment_recipe {
        lib_u8 program[2];
        lib_size bytes;
        lib_u64 ticks;
    } timing_80186_adjustment_recipe;
    static const timing_80186_adjustment_recipe recipes[] = {
        { { 0x37u }, 1u, 8u }, { { 0x3fu }, 1u, 7u },
        { { 0xd5u,0x0au }, 2u, 15u }, { { 0xd4u,0x0au }, 2u, 19u },
        { { 0x98u }, 1u, 2u }, { { 0x99u }, 1u, 4u },
        { { 0x27u }, 1u, 4u }, { { 0x2fu }, 1u, 4u }
    };
    lib_size index;

    for (index = 0u; index < sizeof(recipes) / sizeof(recipes[0]); ++index) {
        x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
            !x86_core_soft_test_machine_timing_80186_load(machine, recipes[index].program,
                recipes[index].bytes) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
                0xffffu, 0x0012u) ||
            !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, recipes[index].ticks);

        x86_core_base_machine_destroy(machine);
        if (failed) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_unary_matrix(void)
{
    typedef struct timing_80186_recipe {
        lib_u8 program[4];
        lib_size bytes;
        lib_u64 ticks;
    } timing_80186_recipe;
    static const timing_80186_recipe recipes[] = {
        { { 0x40u },1u,3u }, { { 0xfeu,0xc0u },2u,3u }, { { 0xffu,0x06u,0u,0x10u },4u,15u },
        { { 0x48u },1u,3u }, { { 0xfeu,0xc8u },2u,3u }, { { 0xffu,0x0eu,0u,0x10u },4u,15u },
        { { 0xf6u,0xd8u },2u,3u }, { { 0xf6u,0x1eu,0u,0x10u },4u,3u },
        { { 0xf6u,0xd0u },2u,3u }, { { 0xf6u,0x16u,0u,0x10u },4u,3u },
        { { 0x91u },1u,3u }, { { 0x87u,0xc1u },2u,4u }, { { 0x87u,0x06u,0u,0x10u },4u,17u }
    };
    lib_size index;
    for (index = 0u; index < sizeof(recipes) / sizeof(recipes[0]); ++index) {
        const lib_u16 value = 1u;
        x86_core_soft_test_machine_timing_80186_state state = { 0u,0u,0u };
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) || !x86_core_soft_test_machine_timing_80186_load(machine,
            recipes[index].program, recipes[index].bytes) || x86_core_base_machine_memory_write(machine,
            0x1000u, &value, sizeof(value)) != LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80186_run(machine,
            &state, 1u, recipes[index].ticks);
        x86_core_base_machine_destroy(machine);
        if (failed) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_flag_controls(void)
{
    typedef struct timing_80186_flag_recipe {
        lib_u8 opcode;
        lib_u32 initial_flags;
        lib_u32 required_set;
        lib_u32 required_clear;
        lib_u64 ticks;
    } timing_80186_flag_recipe;
    static const timing_80186_flag_recipe recipes[] = {
        { 0xf9u, 0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF, 0u, 2u },
        { 0xfau, X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF, 0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF, 2u },
        { 0xfbu, 0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF, 0u, 2u },
        { 0xfcu, X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF, 0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF, 2u },
        { 0xfdu, 0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF, 0u, 2u },
        { 0x90u, 0u, 0u, 0u, 3u }
    };
    lib_size index;

    for (index = 0u; index < sizeof(recipes) / sizeof(recipes[0]); ++index) {
        const timing_80186_flag_recipe *recipe = &recipes[index];
        x86_core_soft_test_machine_timing_80186_state state = { 0u,0u,0u };
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_u32 flags;
        lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
            !x86_core_soft_test_machine_timing_80186_load(machine, &recipe->opcode, 1u) ||
            x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                recipe->initial_flags) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, recipe->ticks);

        if (!failed) failed =
            x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                &flags) != LIB_STATUS_OK ||
            (flags & recipe->required_set) != recipe->required_set ||
            (flags & recipe->required_clear) != 0u;

        x86_core_base_machine_destroy(machine);
        if (failed) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_group2_matrix(void)
{
    static const lib_u8 operations[] = { 0u,1u,2u,3u,4u,5u,7u };
    static const lib_u64 ticks[] = { 2u,8u,15u,20u,8u,20u };
    lib_size operation;
    lib_size form;

    for (operation = 0u; operation < sizeof(operations) / sizeof(operations[0]);
            ++operation) {
        for (form = 0u; form < sizeof(ticks) / sizeof(ticks[0]); ++form) {
            lib_u8 program[5] = { 0 };
            const lib_u16 value = 1u;
            lib_size bytes;
            x86_core_soft_test_machine_timing_80186_state state = { 0u,0u,0u };
            x86_core_base_machine_context *machine = LIB_NULL;
            lib_i32 failed;

            switch (form) {
            case 0u: program[0] = 0xd0u; program[1] =
                (lib_u8)(0xc0u | (operations[operation] << 3u));
                bytes = 2u; break;
            case 1u: program[0] = 0xd2u; program[1] =
                (lib_u8)(0xc0u | (operations[operation] << 3u));
                bytes = 2u; break;
            case 2u: program[0] = 0xd0u; program[1] =
                (lib_u8)(0x06u | (operations[operation] << 3u));
                program[2] = 0u; program[3] = 0x10u; bytes = 4u; break;
            case 3u: program[0] = 0xd2u; program[1] =
                (lib_u8)(0x06u | (operations[operation] << 3u));
                program[2] = 0u; program[3] = 0x10u; bytes = 4u; break;
            case 4u: program[0] = 0xc0u; program[1] =
                (lib_u8)(0xc0u | (operations[operation] << 3u));
                program[2] = 3u; bytes = 3u; break;
            default: program[0] = 0xc0u; program[1] =
                (lib_u8)(0x06u | (operations[operation] << 3u));
                program[2] = 0u; program[3] = 0x10u; program[4] = 3u;
                bytes = 5u; break;
            }
            failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
                !x86_core_soft_test_machine_timing_80186_load(machine, program, bytes) ||
                x86_core_base_machine_memory_write(machine, 0x1000u, &value,
                    sizeof(value)) != LIB_STATUS_OK ||
                !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX,
                    0xffffu, 3u) ||
                !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, ticks[form]);
            x86_core_base_machine_destroy(machine);
            if (failed) return 1;
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_l2_arithmetic_matrix(void)
{
    typedef struct timing_80186_recipe {
        lib_u8 program[5];
        lib_size bytes;
        lib_u64 ticks;
    } timing_80186_recipe;
    static const timing_80186_recipe recipes[] = {
        { { 0xf6u,0xe0u },2u,27u }, { { 0xf7u,0xe0u },2u,36u },
        { { 0xf6u,0x26u,0u,0x10u },4u,33u }, { { 0xf7u,0x26u,0u,0x10u },4u,42u },
        { { 0xf6u,0xe8u },2u,27u }, { { 0xf7u,0xe8u },2u,36u },
        { { 0xf6u,0x2eu,0u,0x10u },4u,33u }, { { 0xf7u,0x2eu,0u,0x10u },4u,42u },
        { { 0xf6u,0xf8u },2u,48u }, { { 0xf7u,0xf8u },2u,57u },
        { { 0xf6u,0x3eu,0u,0x10u },4u,54u }, { { 0xf7u,0x3eu,0u,0x10u },4u,63u },
        { { 0x6bu,0xc0u,1u },3u,24u }, { { 0x69u,0xc0u,1u,0u },4u,31u }
    };
    lib_size index;
    for (index = 0u; index < sizeof(recipes) / sizeof(recipes[0]); ++index) {
        const lib_u16 value = 1u;
        x86_core_soft_test_machine_timing_80186_state state = { 0u,0u,0u };
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
            !x86_core_soft_test_machine_timing_80186_load(machine, recipes[index].program,
                recipes[index].bytes) || x86_core_base_machine_memory_write(machine,
                0x1000u, &value, sizeof(value)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
                0xffffu, 1u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX,
                0xffffu, 0u) ||
            !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, recipes[index].ticks);
        x86_core_base_machine_destroy(machine);
        if (failed) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_div_matrix(void)
{
    typedef struct timing_80186_recipe {
        lib_u8 program[4];
        lib_size bytes;
        lib_u64 ticks;
    } timing_80186_recipe;
    static const timing_80186_recipe recipes[] = {
        { { 0xf6u,0xf0u },2u,29u }, { { 0xf7u,0xf0u },2u,38u },
        { { 0xf6u,0x36u,0u,0x10u },4u,35u }, { { 0xf7u,0x36u,0u,0x10u },4u,44u }
    };
    lib_size index;
    for (index = 0u; index < sizeof(recipes) / sizeof(recipes[0]); ++index) {
        const lib_u16 value = 1u;
        x86_core_soft_test_machine_timing_80186_state state = { 0u,0u,0u };
        x86_core_base_machine_context *machine = LIB_NULL;
        lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state) ||
            !x86_core_soft_test_machine_timing_80186_load(machine, recipes[index].program,
                recipes[index].bytes) || x86_core_base_machine_memory_write(machine,
                0x1000u, &value, sizeof(value)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
                0xffffu, 1u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX,
                0xffffu, 0u) ||
            !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, recipes[index].ticks);
        x86_core_base_machine_destroy(machine);
        if (failed) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_stack_frame(void)
{
    static const lib_u8 enter[] = { 0xc8u, 0u, 0u, 0u };
    static const lib_u8 leave[] = { 0xc9u };
    const lib_u16 prior_bp = 0x1234u;
    x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, enter, sizeof(enter)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESP,
            0xffffu, 0x3000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP,
            0xffffu, prior_bp) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 15u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ESP,
            0xffffu, 0x2ffeu) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EBP,
            0xffffu, 0x2ffeu);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, leave, sizeof(leave)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP,
            0xffffu, 0x2ffeu) ||
        x86_core_base_machine_memory_write(machine, 0x2ffeu, &prior_bp, sizeof(prior_bp)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 8u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ESP,
            0xffffu, 0x3000u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EBP,
            0xffffu, prior_bp);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_memory(void)
{
    static const lib_u8 read[] = { 0x8bu, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 write[] = { 0x89u, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 moffs_read[] = { 0xa1u, 0x01u, 0x10u };
    static const lib_u8 moffs_write[] = { 0xa3u, 0x01u, 0x10u };
    static const lib_u8 override[] = { 0x26u, 0x8bu, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 locked_add[] = {
        0xf0u, 0x01u, 0x0eu, 0x00u, 0x10u
    };
    static const lib_u8 move_memory_immediate[] = {
        0xc6u, 0x06u, 0x00u, 0x10u, 0x5au
    };
    static const lib_u8 segment_odd_shift[] = {
        0x26u, 0xd1u, 0x26u, 0x01u, 0x10u
    };
    const lib_u16 value = 0x5aa5u;
    lib_u8 byte_value = 0u;
    x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, read, sizeof(read)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 9u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX,
            0xffffu, value);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, write, sizeof(write)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX,
            0xffffu, value) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 12u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, moffs_read,
        sizeof(moffs_read)) || x86_core_base_machine_memory_write(machine, 0x1001u,
        &value, sizeof(value)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 13u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, moffs_write,
        sizeof(moffs_write)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            0xffffu, value) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 12u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, override,
        sizeof(override)) || x86_core_base_machine_memory_write(machine, 0x1000u,
        &value, sizeof(value)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 11u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, locked_add,
        sizeof(locked_add)) || x86_core_base_machine_memory_write(machine, 0x1000u,
        &value, sizeof(value)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 12u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, move_memory_immediate,
        sizeof(move_memory_immediate)) || !x86_core_soft_test_machine_timing_80186_run(machine, &state,
        1u, 13u) || x86_core_base_machine_memory_read(machine, 0x1000u, &byte_value,
        sizeof(byte_value)) != LIB_STATUS_OK || byte_value != 0x5au;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, segment_odd_shift,
        sizeof(segment_odd_shift)) || x86_core_base_machine_memory_write(machine, 0x1001u,
        &value, sizeof(value)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 25u);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_control_ports(void)
{
    static const lib_u8 taken[] = { 0x74u, 0x01u, 0x90u, 0x90u };
    static const lib_u8 not_taken[] = { 0x75u, 0x01u, 0x90u, 0x90u };
    static const lib_u8 rep[] = { 0xf3u, 0xa4u };
    static const lib_u8 rep_segment[] = { 0x26u, 0xf3u, 0xa4u };
    static const lib_u8 rep_odd_word[] = { 0xf3u, 0xa5u };
    static const lib_u8 source[] = { 1u, 2u, 3u };
    static const lib_u8 out_imm[] = { 0xe6u, 0xe0u };
    static const lib_u8 out_dx[] = { 0xeeu };
    static const lib_u8 in_imm[] = { 0xe4u, 0xe0u };
    static const lib_u8 in_dx[] = { 0xecu };
    x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, taken, sizeof(taken)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 13u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, not_taken, sizeof(not_taken)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 4u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, rep, sizeof(rep)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, source, sizeof(source)) !=
            LIB_STATUS_OK ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX,
            0xffffu, 3u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI,
            0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI,
            0xffffu, 0x1100u) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 3u, 32u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, rep_segment,
        sizeof(rep_segment)) || x86_core_base_machine_memory_write(machine, 0x1000u,
        source, sizeof(source)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX,
            0xffffu, 3u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI,
            0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI,
            0xffffu, 0x1100u) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 3u, 38u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, rep_odd_word,
        sizeof(rep_odd_word)) || x86_core_base_machine_memory_write(machine, 0x1001u,
        source, sizeof(source)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX,
            0xffffu, 2u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI,
            0xffffu, 0x1001u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI,
            0xffffu, 0x1101u) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 2u, 40u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, out_imm, sizeof(out_imm)) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 9u) || state.writes != 1u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, out_dx, sizeof(out_dx)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX,
            0xffffu, 0x00e0u) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 7u) || state.writes != 2u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, in_imm, sizeof(in_imm)) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 10u) || state.reads != 1u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, in_dx, sizeof(in_dx)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX,
            0xffffu, 0x00e0u) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 8u) || state.reads != 2u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_boundaries(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 rotate[] = { 0xd0u, 0xc0u };
    static const lib_u8 fault[] = { 0x66u, 0x90u };
    static const lib_u8 maximum[] = { 0x26u, 0x89u, 0x8bu, 0x00u, 0x10u };
    const x86_core_base_machine_run_budget one = { 1u, 0u };
    const x86_core_base_machine_run_budget insufficient = { 1u, 18u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_timing_80186_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80186_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, rotate,
        sizeof(rotate)) || !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 2u);
    /* REAL_UD_TERMINAL_IVT_REJECT: vector 6 cannot be read. */
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, fault, sizeof(fault)) ||
        x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_INTERNAL_ERROR ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
        result.ticks != 0u || state.advanced_ticks != 0u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, nop, sizeof(nop)) ||
        !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 3u) ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        machine->elapsed_ticks != 0u || state.advanced_ticks != 0u ||
        !x86_core_soft_test_machine_timing_80186_load(machine, nop, sizeof(nop)) ||
        x86_core_base_machine_request_stop(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_REQUESTED || result.executed != 0u ||
        result.ticks != 0u || state.advanced_ticks != 0u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, maximum, sizeof(maximum)) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP,
            0xffffu, 1u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI,
            0xffffu, 0u) ||
        x86_core_base_machine_run(machine, insufficient, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 0u ||
        result.ticks != 0u || !x86_core_soft_test_machine_timing_80186_run(machine, &state, 1u, 18u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80186_load(machine, nop, sizeof(nop));
    if (!failed) {
        machine->elapsed_ticks = LIB_UINT64_MAX - 2u;
        state.advanced_ticks = 0u;
        failed |= x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_INTERNAL_ERROR ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
            result.ticks != 0u || machine->elapsed_ticks != LIB_UINT64_MAX - 2u ||
            state.advanced_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80186_enter_full_level(void)
{
    static const lib_u8 level33[] = { 0xc8u, 0u, 0u, 0x21u };
    static const lib_u8 level255[] = { 0xc8u, 0u, 0u, 0xffu };

    return x86_core_soft_test_machine_timing_80186_case(level33, sizeof(level33), 534u) ||
        x86_core_soft_test_machine_timing_80186_case(level255, sizeof(level255), 4086u);
}

lib_i32 main(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 clc[] = { 0xf8u };
    static const lib_u8 immediate[] = { 0xb8u, 0x34u, 0x12u };
    static const lib_u8 registers[] = { 0x8bu, 0xc1u };
    static const lib_u8 near_call[] = { 0xe8u, 0u, 0u };
    static const lib_u8 direct_jump[] = { 0xebu, 0u };
    static const lib_u8 mul8[] = { 0xf6u, 0xe0u };
    static const lib_u8 mul16[] = { 0xf7u, 0xe0u };
    static const lib_u8 imul8[] = { 0xf6u, 0xe8u };
    static const lib_u8 imul16[] = { 0xf7u, 0xe8u };
    static const lib_u8 imul_imm8[] = { 0x6bu, 0xc0u, 0x01u };
    static const lib_u8 imul_imm16[] = {
        0x69u, 0xc0u, 0x01u, 0x00u
    };
    static const lib_u8 rotate_imm[] = { 0xc0u, 0xc0u, 0x03u };
    static const lib_u8 xlat[] = { 0xd7u };
    static const lib_u8 sreg_to_register[] = { 0x8cu, 0xc0u };
    static const lib_u8 sreg_from_register[] = { 0x8eu, 0xc0u };
    static const lib_u8 cmc[] = { 0xf5u };
    static const lib_u8 sahf[] = { 0x9eu };
    static const lib_u8 lahf[] = { 0x9fu };

    if (x86_core_soft_test_machine_timing_80186_case(nop, sizeof(nop), 3u) ||
        x86_core_soft_test_machine_timing_80186_case(clc, sizeof(clc), 2u) ||
        x86_core_soft_test_machine_timing_80186_case(immediate, sizeof(immediate), 4u) ||
        x86_core_soft_test_machine_timing_80186_case(registers, sizeof(registers), 2u) ||
        x86_core_soft_test_machine_timing_80186_lea() ||
        x86_core_soft_test_machine_timing_80186_pointer_loads() ||
        x86_core_soft_test_machine_timing_80186_bound() ||
        x86_core_soft_test_machine_timing_80186_alu_matrix() ||
        x86_core_soft_test_machine_timing_80186_cmp_test_matrix() ||
        x86_core_soft_test_machine_timing_80186_adjustment_matrix() ||
        x86_core_soft_test_machine_timing_80186_unary_matrix() ||
        x86_core_soft_test_machine_timing_80186_flag_controls() ||
        x86_core_soft_test_machine_timing_80186_group2_matrix() ||
        x86_core_soft_test_machine_timing_80186_l2_arithmetic_matrix() ||
        x86_core_soft_test_machine_timing_80186_div_matrix() ||
        x86_core_soft_test_machine_timing_80186_stack_frame() ||
        x86_core_soft_test_machine_timing_80186_case(near_call, sizeof(near_call), 15u) ||
        x86_core_soft_test_machine_timing_80186_case(direct_jump, sizeof(direct_jump), 14u) ||
        x86_core_soft_test_machine_timing_80186_case(mul8, sizeof(mul8), 27u) ||
        x86_core_soft_test_machine_timing_80186_case(mul16, sizeof(mul16), 36u) ||
        x86_core_soft_test_machine_timing_80186_case(imul8, sizeof(imul8), 27u) ||
        x86_core_soft_test_machine_timing_80186_case(imul16, sizeof(imul16), 36u) ||
        x86_core_soft_test_machine_timing_80186_case(imul_imm8, sizeof(imul_imm8), 24u) ||
        x86_core_soft_test_machine_timing_80186_case(imul_imm16, sizeof(imul_imm16), 31u) ||
        x86_core_soft_test_machine_timing_80186_case(rotate_imm, sizeof(rotate_imm), 8u) ||
        x86_core_soft_test_machine_timing_80186_case(xlat, sizeof(xlat), 11u) ||
        x86_core_soft_test_machine_timing_80186_case(sreg_to_register, sizeof(sreg_to_register), 2u) ||
        x86_core_soft_test_machine_timing_80186_case(sreg_from_register, sizeof(sreg_from_register), 2u) ||
        x86_core_soft_test_machine_timing_80186_case(cmc, sizeof(cmc), 2u) ||
        x86_core_soft_test_machine_timing_80186_case(sahf, sizeof(sahf), 3u) ||
        x86_core_soft_test_machine_timing_80186_case(lahf, sizeof(lahf), 2u)) return 1;
    if (x86_core_soft_test_machine_timing_80186_memory()) return 2;
    if (x86_core_soft_test_machine_timing_80186_control_ports()) return 3;
    if (x86_core_soft_test_machine_timing_80186_boundaries()) return 4;
    if (x86_core_soft_test_machine_timing_80186_enter_full_level()) return 5;
    lib_c_printf("80186-INSTRUCTION-TIMING-LEDGER:OK\n");
    return 0;
}
