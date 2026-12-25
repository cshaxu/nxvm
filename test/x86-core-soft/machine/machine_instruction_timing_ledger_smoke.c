#include "debug_fixture.h"
#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "support/memory_alias_fixture.h"
#include "support/exception_fixture.h"

static lib_bool x86_core_soft_test_machine_timing_ledger_bind_freeze_reset(x86_core_base_machine_context *machine,
    const x86_core_base_machine_execution_provider *provider, void *owner)
{
    return x86_core_base_machine_bind_execution_provider(machine, provider, owner) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_reset(machine) == LIB_STATUS_OK;
}

#define X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR 0xfffffff0u
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_PHYSICAL 0x000ffff0u
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_WINDOW_BYTES 16u

typedef struct x86_core_soft_test_machine_timing_ledger_state {
    lib_u32 reads;
    lib_u32 writes;
    lib_u64 advanced_ticks;
} x86_core_soft_test_machine_timing_ledger_state;

static lib_status x86_core_soft_test_machine_timing_ledger_port_read(void *owner,
    lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_timing_ledger_state *state = (x86_core_soft_test_machine_timing_ledger_state *)owner;

    if (state == LIB_NULL || out_value == LIB_NULL || port != 0x00e0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    ++state->reads;
    *out_value = 0x5au;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_timing_ledger_port_write(void *owner,
    lib_u16 port, lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_timing_ledger_state *state = (x86_core_soft_test_machine_timing_ledger_state *)owner;

    (void)access_bytes;
    if (state == LIB_NULL || port != 0x00e0u || value > 0xffu) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    ++state->writes;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_port_provider x86_core_soft_test_machine_timing_ledger_port_provider = {
    x86_core_soft_test_machine_timing_ledger_port_read,
    x86_core_soft_test_machine_timing_ledger_port_write
};

static void x86_core_soft_test_machine_timing_ledger_execution_reset(void *opaque)
{
    x86_core_soft_test_machine_timing_ledger_state *state = (x86_core_soft_test_machine_timing_ledger_state *)opaque;

    if (state != LIB_NULL) state->advanced_ticks = 0u;
}

static void x86_core_soft_test_machine_timing_ledger_execution_advance(void *opaque,
    lib_u64 elapsed_ticks)
{
    x86_core_soft_test_machine_timing_ledger_state *state = (x86_core_soft_test_machine_timing_ledger_state *)opaque;

    if (state != LIB_NULL) state->advanced_ticks += elapsed_ticks;
}

static const x86_core_base_machine_execution_provider x86_core_soft_test_machine_timing_ledger_execution_provider = {
    x86_core_soft_test_machine_timing_ledger_execution_reset,
    x86_core_soft_test_machine_timing_ledger_execution_advance
};

typedef struct x86_core_soft_test_machine_timing_ledger_qualification_probe {
    x86_core_base_machine_retirement_eligibility_key key;
    lib_u8 captured;
} x86_core_soft_test_machine_timing_ledger_qualification_probe;

static void x86_core_soft_test_machine_timing_ledger_qualification_record(void *context,
    const x86_core_base_machine_retirement_observation *observation)
{
    x86_core_soft_test_machine_timing_ledger_qualification_probe *probe =
        (x86_core_soft_test_machine_timing_ledger_qualification_probe *)context;

    if (probe != LIB_NULL && observation != LIB_NULL) {
        probe->key = observation->eligibility_key;
        probe->captured = LIB_TRUE;
    }
}
static lib_i32 x86_core_soft_test_machine_timing_ledger_prepare(x86_core_base_machine_context **out_machine,
    x86_core_soft_test_machine_timing_ledger_state *state)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || state == LIB_NULL ||
        x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine,
            X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_PHYSICAL,
            X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_WINDOW_BYTES) != LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e0u,
            &x86_core_soft_test_machine_timing_ledger_port_provider, state) != LIB_STATUS_OK ||
        x86_core_soft_test_machine_support_exception_block_vector(machine, 6u, state) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_ledger_bind_freeze_reset(machine,
            &x86_core_soft_test_machine_timing_ledger_execution_provider, state)) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_real_entry(x86_core_base_machine_context *machine)
{
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0200u}
    };
    return x86_core_base_machine_debug_patch_registers(machine, &entry) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_load(x86_core_base_machine_context *machine,
    const lib_u8 *program, lib_size program_bytes)
{
    return machine != LIB_NULL && program != LIB_NULL &&
        x86_core_base_machine_reset(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR, program,
            program_bytes) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_execute(x86_core_base_machine_context *machine,
    lib_u64 instructions, lib_u64 expected_ticks,
    x86_core_soft_test_machine_timing_ledger_state *state)
{
    const x86_core_base_machine_run_budget budget = { instructions, 0u };
    x86_core_base_machine_run_result result;

    return machine != LIB_NULL && state != LIB_NULL &&
        x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        result.executed == instructions && result.ticks == expected_ticks &&
        result.elapsed_ticks == expected_ticks &&
        state->advanced_ticks == expected_ticks;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_case(const lib_u8 *program,
    lib_size program_bytes, lib_u64 instructions,
    lib_u64 expected_ticks)
{
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_ledger_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_ledger_load(machine, program, program_bytes) ||
        !x86_core_soft_test_machine_timing_ledger_execute(machine, instructions, expected_ticks, &state);

    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_test_baseline(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 clc[] = { 0xf8u };
    static const lib_u8 cld[] = { 0xfcu };
    static const lib_u8 sal_register_one[] = { 0xd0u, 0xe3u };
    static const lib_u8 rcl_register_one_32[] = {
        0x66u, 0xd1u, 0xd0u
    };
    static const lib_u8 cli[] = { 0xfau };
    static const lib_u8 sahf[] = { 0x9eu };
    static const lib_u8 lahf[] = { 0x9fu };
    static const lib_u8 rcl_register_cl_32[] = { 0x66u, 0xd3u, 0xd3u };
    static const lib_u8 mov_sreg_register[] = { 0x8eu, 0xd8u };
    static const lib_u8 mov_imm[] = { 0xb8u, 0x34u, 0x12u };
    static const lib_u8 mov_register[] = { 0x8bu, 0xc1u };

    return !x86_core_soft_test_machine_timing_ledger_case(nop, sizeof(nop), 1u, 3u) &&
        !x86_core_soft_test_machine_timing_ledger_case(clc, sizeof(clc), 1u, 2u) &&
        !x86_core_soft_test_machine_timing_ledger_case(cld, sizeof(cld), 1u, 2u) &&
        !x86_core_soft_test_machine_timing_ledger_case(sal_register_one, sizeof(sal_register_one), 1u, 3u) &&
        !x86_core_soft_test_machine_timing_ledger_case(rcl_register_one_32, sizeof(rcl_register_one_32),
            1u, 9u) &&
        !x86_core_soft_test_machine_timing_ledger_case(cli, sizeof(cli), 1u, 3u) &&
        !x86_core_soft_test_machine_timing_ledger_case(sahf, sizeof(sahf), 1u, 3u) &&
        !x86_core_soft_test_machine_timing_ledger_case(lahf, sizeof(lahf), 1u, 2u) &&
        !x86_core_soft_test_machine_timing_ledger_case(rcl_register_cl_32, sizeof(rcl_register_cl_32),
            1u, 9u) &&
        !x86_core_soft_test_machine_timing_ledger_case(mov_sreg_register, sizeof(mov_sreg_register), 1u,
            2u) && !x86_core_soft_test_machine_timing_ledger_case(mov_imm, sizeof(mov_imm), 1u, 2u) &&
        !x86_core_soft_test_machine_timing_ledger_case(mov_register, sizeof(mov_register), 1u, 2u);
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_capture_qualification(const lib_u8 *program,
    lib_size program_bytes, x86_core_base_machine_retirement_eligibility_key *out_key)
{
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_soft_test_machine_timing_ledger_qualification_probe probe = { { 0 }, LIB_FALSE };
    const x86_core_base_machine_retirement_observation_provider provider = {
        x86_core_soft_test_machine_timing_ledger_qualification_record, &probe
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = out_key == LIB_NULL || !x86_core_soft_test_machine_timing_ledger_prepare(&machine, &state) ||
        x86_core_base_machine_set_retirement_observation_provider(machine, &provider) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_ledger_load(machine, program, program_bytes) ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
        !probe.captured;

    if (!failed) *out_key = probe.key;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_physical_case(const lib_u8 *program,
    lib_size program_bytes, lib_status expected_status,
    lib_u64 expected_ticks)
{
    x86_core_base_machine_retirement_eligibility_key entry = { 0 };
    const x86_core_base_machine_retirement_qualification_descriptor qualification = {
        &entry, 1u
    };
    x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .time_axis = { X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL, 8000000u },
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = 0;

    if (expected_status == LIB_STATUS_OK) {
        failed = x86_core_soft_test_machine_timing_ledger_capture_qualification(program, program_bytes, &entry);
        config.retirement_qualification = &qualification;
    }
    if (failed) return 1;
    failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine,
            X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_PHYSICAL,
            X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_WINDOW_BYTES) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_ledger_bind_freeze_reset(machine,
            &x86_core_soft_test_machine_timing_ledger_execution_provider, &state) ||
        !x86_core_soft_test_machine_timing_ledger_load(machine, program, program_bytes) ||
        x86_core_base_machine_run(machine, budget, &result) != expected_status;

    if (!failed && expected_status == LIB_STATUS_OK) {
        failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            result.executed != 1u || result.ticks != expected_ticks ||
            result.elapsed_ticks != expected_ticks ||
            state.advanced_ticks != expected_ticks;
    }
    if (!failed && expected_status == LIB_STATUS_INTERNAL_ERROR) {
        failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT ||
            result.executed != 0u || result.ticks != 0u ||
            result.elapsed_ticks != 0u || state.advanced_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}
static lib_i32 x86_core_soft_test_machine_timing_ledger_physical_protected_mov_sreg_memory(void)
{
    static const lib_u8 gdt_pointer[] = { 0x3fu, 0u, 0u, 0x03u, 0u, 0u };
    static const lib_u8 gdt[] = {
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x20u, 0u, 0x9au, 0u, 0u,
        0xffu, 0xffu, 0u, 0x30u, 0u, 0x92u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x30u, 0u, 0x12u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x30u, 0u, 0x98u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x50u, 0u, 0x92u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x50u, 0u, 0x92u, 0u, 0u,
        0x0fu, 0u, 0u, 0x50u, 0u, 0x92u, 0u, 0u
    };
    static const lib_u8 boot[] = {
        0x0fu, 0x01u, 0x16u, 0x00u, 0x01u,
        0xb8u, 0x01u, 0x00u, 0x0fu, 0x01u, 0xf0u,
        0xb8u, 0x10u, 0x00u, 0x8eu, 0xd8u, 0x8eu, 0xc0u,
        0xb8u, 0x10u, 0x00u, 0x8eu, 0xd0u,
        0xbcu, 0x00u, 0x80u, 0xeau, 0x00u, 0x00u, 0x08u, 0x00u
    };
    static const lib_u8 program[] = { 0x8eu, 0x1eu, 0x00u, 0x10u };
    static const lib_u8 selector[] = { 0x30u, 0x00u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u64 elapsed_before = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        !x86_core_soft_test_machine_timing_ledger_bind_freeze_reset(machine,
            &x86_core_soft_test_machine_timing_ledger_execution_provider, &state) ||
        !x86_core_soft_test_machine_timing_ledger_real_entry(machine) ||
        x86_core_base_machine_memory_write(machine, 0x0100u, gdt_pointer,
            sizeof(gdt_pointer)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x0300u, gdt, sizeof(gdt)) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x0200u, boot, sizeof(boot)) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){10u, 0u},
            &result) != LIB_STATUS_OK || result.reason !=
            X86_CORE_BASE_MACHINE_STOP_BUDGET;

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, 0x4000u, selector,
            sizeof(selector)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x2000u, program,
                sizeof(program)) != LIB_STATUS_OK;
    }
    if (!failed) {
        elapsed_before = machine->elapsed_ticks;
        state.advanced_ticks = 0u;
        failed |= x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            result.ticks != 19u || result.elapsed_ticks != elapsed_before + 19u ||
            state.advanced_ticks != 19u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}
static lib_i32 x86_core_soft_test_machine_timing_ledger_physical_far_jmp_memory(lib_i32 protected_mode)
{
    static const lib_u8 instruction[] = {
        0x2eu, 0xffu, 0x2eu, 0xf6u, 0xffu
    };
    static const lib_u8 pointer[] = { 0xfeu, 0xffu, 0x00u, 0xf0u };
    static const lib_u8 target[] = { 0x90u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .time_axis = { X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL, 8000000u },
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine,
            X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_PHYSICAL,
            X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_WINDOW_BYTES) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_ledger_bind_freeze_reset(machine,
            &x86_core_soft_test_machine_timing_ledger_execution_provider, &state) ||
        !x86_core_soft_test_machine_timing_ledger_load(machine, instruction, sizeof(instruction)) ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR + 6u,
            pointer, sizeof(pointer)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR + 14u,
            target, sizeof(target)) != LIB_STATUS_OK;

    if (!failed && protected_mode) {
        failed = !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_CR0, 0u, 1u);
    }
    if (!failed) {
        failed |= x86_core_base_machine_run(machine, budget, &result) !=
                (protected_mode ? LIB_STATUS_OK : LIB_STATUS_INTERNAL_ERROR) ||
            result.reason != (protected_mode ? X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT :
                X86_CORE_BASE_MACHINE_STOP_FAULT) ||
            (protected_mode && result.detail != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) ||
            result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != 0u ||
            state.advanced_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}
static lib_i32 x86_core_soft_test_machine_timing_ledger_physical_protected_far_jmp_memory(void)
{
    static const lib_u8 gdt_pointer[] = { 0x17u, 0u, 0u, 0x03u, 0u, 0u };
    static const lib_u8 gdt[] = {
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x20u, 0u, 0x9au, 0u, 0u,
        0xffu, 0xffu, 0u, 0u, 0u, 0x92u, 0xcfu, 0u
    };
    static const lib_u8 real_code[] = {
        0x0fu, 0x01u, 0x16u, 0x00u, 0x01u,
        0xb8u, 0x01u, 0x00u, 0x0fu, 0x01u, 0xf0u,
        0xb8u, 0x10u, 0x00u, 0x8eu, 0xd8u, 0x8eu, 0xc0u,
        0xb8u, 0x10u, 0x00u, 0x8eu, 0xd0u,
        0xbcu, 0x00u, 0x80u, 0xeau, 0x00u, 0x00u, 0x08u, 0x00u
    };
    static const lib_u8 instruction[] = {
        0x2eu, 0xffu, 0x2eu, 0x1fu, 0x00u
    };
    static const lib_u8 pointer[] = { 0x28u, 0u, 0x08u, 0u };
    static const lib_u8 target[] = { 0x90u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_run_budget setup_budget = { 10u, 0u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u64 elapsed_before = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        !x86_core_soft_test_machine_timing_ledger_bind_freeze_reset(machine,
            &x86_core_soft_test_machine_timing_ledger_execution_provider, &state) ||
        !x86_core_soft_test_machine_timing_ledger_real_entry(machine) ||
        x86_core_base_machine_memory_write(machine, 0x0100u, gdt_pointer,
            sizeof(gdt_pointer)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x0300u, gdt, sizeof(gdt)) !=
            LIB_STATUS_OK || x86_core_base_machine_memory_write(machine, 0x0200u, real_code,
            sizeof(real_code)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, setup_budget, &result) !=
            LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET;
    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, 0x2000u, instruction,
            sizeof(instruction)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x201fu, pointer,
                sizeof(pointer)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x2028u, target,
                sizeof(target)) != LIB_STATUS_OK;
    }
    if (!failed) {
        machine->retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL;
        elapsed_before = machine->elapsed_ticks;
        state.advanced_ticks = 0u;
        failed |= x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_INTERNAL_ERROR ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != elapsed_before ||
            state.advanced_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}
static lib_i32 x86_core_soft_test_machine_timing_ledger_test_physical_classifier_boundary(void)
{
    static const lib_u8 cli[] = { 0xfau };
    static const lib_u8 cld[] = { 0xfcu };
    static const lib_u8 prefixed_cld[] = { 0x26u, 0xfcu };
    static const lib_u8 sal_register_one[] = { 0xd0u, 0xe3u };
    static const lib_u8 sal_memory_one[] = { 0xd0u, 0x26u, 0x00u, 0x10u };
    static const lib_u8 rcl_register_one_32[] = {
        0x66u, 0xd1u, 0xd0u
    };
    static const lib_u8 rcl_register_one_16[] = { 0xd1u, 0xd0u };
    static const lib_u8 rcl_memory_one_32[] = {
        0x66u, 0xd1u, 0x16u, 0x00u, 0x10u
    };
    static const lib_u8 rcl_register_cl_32[] = { 0x66u, 0xd3u, 0xd3u };
    static const lib_u8 rcl_memory_cl_32[] = {
        0x66u, 0xd3u, 0x16u, 0x00u, 0x10u
    };
    static const lib_u8 lahf[] = { 0x9fu };
    static const lib_u8 prefixed_lahf[] = { 0x26u, 0x9fu };
    static const lib_u8 sahf[] = { 0x9eu };
    static const lib_u8 mov_sreg_register[] = { 0x8eu, 0xd8u };
    static const lib_u8 mov_sreg_memory[] = {
        0x8eu, 0x1eu, 0x00u, 0x10u
    };

    return x86_core_soft_test_machine_timing_ledger_physical_case(cli, sizeof(cli), LIB_STATUS_OK, 3u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(cld, sizeof(cld), LIB_STATUS_OK, 2u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(prefixed_cld, sizeof(prefixed_cld),
            LIB_STATUS_INTERNAL_ERROR, 0u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(sal_register_one, sizeof(sal_register_one),
            LIB_STATUS_OK, 3u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(sal_memory_one, sizeof(sal_memory_one),
            LIB_STATUS_INTERNAL_ERROR, 0u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(rcl_register_one_32,
            sizeof(rcl_register_one_32), LIB_STATUS_OK, 9u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(rcl_register_one_16,
            sizeof(rcl_register_one_16), LIB_STATUS_INTERNAL_ERROR, 0u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(rcl_memory_one_32,
            sizeof(rcl_memory_one_32), LIB_STATUS_INTERNAL_ERROR, 0u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(rcl_register_cl_32,
            sizeof(rcl_register_cl_32), LIB_STATUS_OK, 9u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(rcl_memory_cl_32,
            sizeof(rcl_memory_cl_32), LIB_STATUS_INTERNAL_ERROR, 0u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(lahf, sizeof(lahf), LIB_STATUS_OK, 2u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(prefixed_lahf, sizeof(prefixed_lahf),
            LIB_STATUS_INTERNAL_ERROR, 0u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(sahf, sizeof(sahf), LIB_STATUS_OK, 3u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(mov_sreg_register,
            sizeof(mov_sreg_register), LIB_STATUS_OK, 2u) ||
        x86_core_soft_test_machine_timing_ledger_physical_case(mov_sreg_memory,
            sizeof(mov_sreg_memory), LIB_STATUS_OK, 5u) ||
        x86_core_soft_test_machine_timing_ledger_physical_protected_mov_sreg_memory() ||
        x86_core_soft_test_machine_timing_ledger_physical_far_jmp_memory(0) ||
        x86_core_soft_test_machine_timing_ledger_physical_far_jmp_memory(1) ||
        x86_core_soft_test_machine_timing_ledger_physical_protected_far_jmp_memory();
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_test_memory(void)
{
    static const lib_u8 mov_read[] = { 0x8bu, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 mov_write[] = { 0x89u, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 moffs_read[] = { 0xa1u, 0x00u, 0x10u };
    static const lib_u8 moffs_write[] = { 0xa3u, 0x00u, 0x10u };
    const lib_u16 value = 0x5aa5u;
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_ledger_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, mov_read, sizeof(mov_read)) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 4u, &state) ||
            !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, value);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, mov_write, sizeof(mov_write)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, value) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 2u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, moffs_read, sizeof(moffs_read)) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, &value, sizeof(value)) !=
                LIB_STATUS_OK || !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 4u, &state) ||
            !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, value);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, moffs_write, sizeof(moffs_write)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, value) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 2u, &state);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_test_ports(void)
{
    static const lib_u8 in_immediate[] = { 0xe4u, 0xe0u };
    static const lib_u8 out_immediate[] = { 0xe6u, 0xe0u };
    static const lib_u8 in_dx[] = { 0xecu };
    static const lib_u8 out_dx[] = { 0xeeu };
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_ledger_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, in_immediate, sizeof(in_immediate)) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 12u, &state) || state.reads != 1u;
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, out_immediate,
            sizeof(out_immediate)) || !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 10u,
                &state) || state.writes != 1u;
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, in_dx, sizeof(in_dx)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0x00e0u) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 13u, &state) || state.reads != 2u;
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, out_dx, sizeof(out_dx)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0x00e0u) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 11u, &state) || state.writes != 2u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_test_jcc_and_repeat(void)
{
    static const lib_u8 taken[] = { 0x74u, 0x01u, 0x90u, 0x90u };
    static const lib_u8 not_taken[] = { 0x75u, 0x01u, 0x90u, 0x90u };
    static const lib_u8 rep_movsb[] = { 0xf3u, 0xa4u };
    static const lib_u8 source[] = { 0x11u, 0x22u, 0x33u };
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_ledger_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, taken, sizeof(taken)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 8u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, not_taken, sizeof(not_taken)) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 3u, &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, rep_movsb, sizeof(rep_movsb)) ||
            x86_core_base_machine_memory_write(machine, 0x1000u, source, sizeof(source)) !=
                LIB_STATUS_OK ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 3u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0x1000u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0x1100u) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 3u, 17u, &state);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_test_unavailable_and_fault(void)
{
    static const lib_u8 rol_register_one[] = { 0xd0u, 0xc0u };
    static const lib_u8 fault[] = { 0xf0u, 0x90u };
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_ledger_prepare(&machine, &state);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, rol_register_one,
            sizeof(rol_register_one)) || !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 3u,
                &state);
    }
    if (!failed) {
        failed |= !x86_core_soft_test_machine_timing_ledger_load(machine, fault, sizeof(fault)) ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_INTERNAL_ERROR ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != 0u ||
            state.advanced_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_test_budget_overflow_and_reset(void)
{
    static const lib_u8 nop[] = { 0x90u };
    const x86_core_base_machine_run_budget insufficient = { 1u, 105u };
    const x86_core_base_machine_run_budget sufficient = { 1u, 106u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_timing_ledger_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_ledger_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_ledger_load(machine, nop, sizeof(nop));

    if (!failed) {
        failed |= x86_core_base_machine_run(machine, insufficient, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != 0u ||
            !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EIP, 0xffffffffu, 0xfff0u) || state.advanced_ticks != 0u;
    }
    if (!failed) {
        failed |= x86_core_base_machine_run(machine, sufficient, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            result.ticks != 3u || result.elapsed_ticks != 3u ||
            state.advanced_ticks != 3u || x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_get_elapsed_ticks(machine, &result.elapsed_ticks) !=
                LIB_STATUS_OK || result.elapsed_ticks != 0u ||
            !x86_core_soft_test_machine_timing_ledger_load(machine, nop, sizeof(nop)) ||
            !x86_core_soft_test_machine_timing_ledger_execute(machine, 1u, 3u, &state);
    }
    if (!failed) {
        failed = !x86_core_soft_test_machine_timing_ledger_load(machine, nop, sizeof(nop));
    }
    if (!failed) {
        machine->elapsed_ticks = LIB_UINT64_MAX - 2u;
        state.advanced_ticks = 0u;
        failed |= x86_core_base_machine_run(machine, sufficient, &result) != LIB_STATUS_INTERNAL_ERROR ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
            result.ticks != 0u || result.elapsed_ticks != LIB_UINT64_MAX - 2u ||
            machine->elapsed_ticks != LIB_UINT64_MAX - 2u || state.advanced_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_ledger_test_compatibility_is_not_source_truth(void)
{
    static const lib_u8 prefixed_nop[] = { 0x26u, 0x90u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .ticks_per_instruction = 10u,
        .instruction_timing = { 10u, 2u, 7u, 3u, 5u, 4u }
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine,
            X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_PHYSICAL,
            X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_WINDOW_BYTES) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_LEDGER_RESET_LINEAR,
            prefixed_nop, sizeof(prefixed_nop)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
        result.ticks != 3u || result.elapsed_ticks != 3u;

    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    if (!x86_core_soft_test_machine_timing_ledger_test_baseline()) return 1;
    if (x86_core_soft_test_machine_timing_ledger_test_memory()) return 2;
    if (x86_core_soft_test_machine_timing_ledger_test_ports()) return 3;
    if (x86_core_soft_test_machine_timing_ledger_test_jcc_and_repeat()) return 4;
    if (x86_core_soft_test_machine_timing_ledger_test_unavailable_and_fault()) return 5;
    if (x86_core_soft_test_machine_timing_ledger_test_budget_overflow_and_reset()) return 6;
    if (x86_core_soft_test_machine_timing_ledger_test_compatibility_is_not_source_truth()) return 7;
    if (x86_core_soft_test_machine_timing_ledger_test_physical_classifier_boundary()) return 8;
    lib_c_printf("INSTRUCTION-TIMING-LEDGER:OK\n");
    return 0;
}
