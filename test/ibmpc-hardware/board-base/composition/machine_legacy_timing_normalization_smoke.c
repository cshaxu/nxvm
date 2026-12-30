#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "../board_board_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_RESET_LINEAR 0xfffffff0u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_RESET_PHYSICAL 0x000ffff0u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_OPERAND_LINEAR 0x00001000u

typedef struct ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state {
    lib_u64 advanced_ticks;
} ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state;

typedef struct ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_case {
    x86_core_base_cpu_profile profile;
    const lib_u8 *program;
    lib_size program_bytes;
    lib_u64 ticks;
    lib_i32 memory;
} ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_case;

static void ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_reset(void *opaque)
{
    ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state *state = (ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state *)opaque;

    if (state != LIB_NULL) state->advanced_ticks = 0u;
}

static void ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_advance(void *opaque, lib_u64 ticks)
{
    ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state *state = (ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state *)opaque;

    if (state != LIB_NULL) state->advanced_ticks += ticks;
}

static const x86_core_base_machine_execution_provider ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_provider = {
    ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_reset, ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_advance
};

static lib_i32 ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_prepare(x86_core_base_cpu_profile profile,
    x86_core_base_machine_context **out_machine, ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state *state)
{
    const ibmpc_hardware_board_base_config config = { .cpu_profile = profile };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || state == LIB_NULL ||
        ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_RESET_LINEAR, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_RESET_PHYSICAL, 16u) !=
            LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_OPERAND_LINEAR, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_OPERAND_LINEAR, 64u) !=
            LIB_STATUS_OK ||
        !ibmpc_hardware_test_board_base_machine_fixture_bind_freeze_reset(machine,
            &ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_provider, state)) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_run_case(const ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_case *test_case)
{
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    const lib_u16 operand = 2u;
    x86_core_base_machine_run_result result = {0};
    ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state state = { 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = test_case == LIB_NULL || !ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_prepare(test_case->profile,
        &machine, &state) || x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_RESET_LINEAR,
            test_case->program, test_case->program_bytes) != LIB_STATUS_OK;

    if (!failed) {
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_word(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 2u);
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_word(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 2u);
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_word(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0u);
        failed |= test_case->memory && x86_core_base_machine_memory_write(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_OPERAND_LINEAR, &operand, sizeof(operand)) != LIB_STATUS_OK;
        failed |= test_case->memory && x86_core_base_machine_memory_write(machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_OPERAND_LINEAR + 1u, &operand, sizeof(operand)) !=
            LIB_STATUS_OK;
    }
    if (!failed) {
        failed |= x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            result.ticks != test_case->ticks ||
            result.elapsed_ticks != test_case->ticks ||
            state.advanced_ticks != test_case->ticks;
    }
    if (failed && test_case != LIB_NULL) {
        lib_c_printf("legacy timing normalization profile=%d expected=%llu actual=%llu executed=%llu reason=%d advanced=%llu opcode=%02x\n",
            (lib_i32)test_case->profile, (unsigned long long)test_case->ticks,
            (unsigned long long)result.ticks, (unsigned long long)result.executed,
            (lib_i32)result.reason, (unsigned long long)state.advanced_ticks,
            test_case->program[0]);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_test_8086(void)
{
    static const lib_u8 mul_byte_register[] = { 0xf6u, 0xe1u };
    static const lib_u8 mul_word_register[] = { 0xf7u, 0xe1u };
    static const lib_u8 mul_byte_memory[] = {
        0xf6u, 0x26u, 0x00u, 0x10u
    };
    static const lib_u8 mul_word_memory[] = {
        0xf7u, 0x26u, 0x00u, 0x10u
    };
    static const lib_u8 imul_byte_register[] = { 0xf6u, 0xe9u };
    static const lib_u8 imul_word_register[] = { 0xf7u, 0xe9u };
    static const lib_u8 imul_byte_memory[] = {
        0xf6u, 0x2eu, 0x00u, 0x10u
    };
    static const lib_u8 imul_word_memory[] = {
        0xf7u, 0x2eu, 0x00u, 0x10u
    };
    static const ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_case cases[] = {
        { X86_CORE_BASE_CPU_PROFILE_8086, mul_byte_register,
            sizeof(mul_byte_register), 71u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_8086, mul_word_register,
            sizeof(mul_word_register), 119u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_8086, mul_byte_memory,
            sizeof(mul_byte_memory), 83u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_8086, mul_word_memory,
            sizeof(mul_word_memory), 131u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_8086, imul_byte_register,
            sizeof(imul_byte_register), 91u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_8086, imul_word_register,
            sizeof(imul_word_register), 139u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_8086, imul_byte_memory,
            sizeof(imul_byte_memory), 103u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_8086, imul_word_memory,
            sizeof(imul_word_memory), 151u, LIB_TRUE }
    };
    lib_size index;

    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        if (ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_run_case(&cases[index])) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_test_80186(void)
{
    static const lib_u8 mul_byte_register[] = { 0xf6u, 0xe1u };
    static const lib_u8 mul_word_register[] = { 0xf7u, 0xe1u };
    static const lib_u8 mul_byte_memory[] = {
        0xf6u, 0x26u, 0x00u, 0x10u
    };
    static const lib_u8 mul_word_memory[] = {
        0xf7u, 0x26u, 0x00u, 0x10u
    };
    static const lib_u8 imul_byte_register[] = { 0xf6u, 0xe9u };
    static const lib_u8 imul_word_register[] = { 0xf7u, 0xe9u };
    static const lib_u8 div_byte_register[] = { 0xf6u, 0xf1u };
    static const lib_u8 div_word_register[] = { 0xf7u, 0xf1u };
    static const lib_u8 idiv_byte_register[] = { 0xf6u, 0xf9u };
    static const lib_u8 idiv_word_register[] = { 0xf7u, 0xf9u };
    static const lib_u8 imul_immediate8_register[] = {
        0x6bu, 0xc1u, 0x02u
    };
    static const lib_u8 imul_immediate16_register[] = {
        0x69u, 0xc1u, 0x02u, 0x00u
    };
    static const lib_u8 imul_immediate8_memory[] = {
        0x6bu, 0x0eu, 0x00u, 0x10u, 0x02u
    };
    static const lib_u8 imul_immediate16_memory[] = {
        0x69u, 0x0eu, 0x00u, 0x10u, 0x02u, 0x00u
    };
    static const lib_u8 imul_immediate8_memory_odd[] = {
        0x6bu, 0x0eu, 0x01u, 0x10u, 0x02u
    };
    static const lib_u8 imul_immediate8_memory_segment[] = {
        0x26u, 0x6bu, 0x0eu, 0x00u, 0x10u, 0x02u
    };
    static const lib_u8 imul_immediate16_memory_segment[] = {
        0x26u, 0x69u, 0x0eu, 0x00u, 0x10u, 0x02u, 0x00u
    };
    static const ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_case cases[] = {
        { X86_CORE_BASE_CPU_PROFILE_80186, mul_byte_register,
            sizeof(mul_byte_register), 27u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, mul_word_register,
            sizeof(mul_word_register), 36u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, mul_byte_memory,
            sizeof(mul_byte_memory), 33u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_80186, mul_word_memory,
            sizeof(mul_word_memory), 42u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_byte_register,
            sizeof(imul_byte_register), 27u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_word_register,
            sizeof(imul_word_register), 36u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, div_byte_register,
            sizeof(div_byte_register), 29u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, div_word_register,
            sizeof(div_word_register), 38u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, idiv_byte_register,
            sizeof(idiv_byte_register), 48u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, idiv_word_register,
            sizeof(idiv_word_register), 57u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_immediate8_register,
            sizeof(imul_immediate8_register), 24u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_immediate8_memory,
            sizeof(imul_immediate8_memory), 24u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_immediate16_register,
            sizeof(imul_immediate16_register), 31u, LIB_FALSE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_immediate16_memory,
            sizeof(imul_immediate16_memory), 31u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_immediate8_memory_odd,
            sizeof(imul_immediate8_memory_odd), 28u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_immediate8_memory_segment,
            sizeof(imul_immediate8_memory_segment), 26u, LIB_TRUE },
        { X86_CORE_BASE_CPU_PROFILE_80186, imul_immediate16_memory_segment,
            sizeof(imul_immediate16_memory_segment), 33u, LIB_TRUE }
    };
    lib_size index;

    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        if (ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_run_case(&cases[index])) return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_test_fault_nonpublication(void)
{
    static const lib_u8 divide_by_zero[] = { 0xf7u, 0xf1u };
    static const lib_u8 handler[] = { 0xf4u };
    static const lib_u16 vector[] = { 0x0100u, 0x0000u };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_state state = { 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_prepare(X86_CORE_BASE_CPU_PROFILE_80186,
        &machine, &state) || x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_LEGACY_TIMING_NORMALIZATION_RESET_LINEAR,
            divide_by_zero, sizeof(divide_by_zero)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0u, vector, sizeof(vector)) !=
            LIB_STATUS_OK || x86_core_base_machine_memory_write(machine, 0x0100u,
            handler, sizeof(handler)) != LIB_STATUS_OK;

    if (!failed) {
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_word(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 2u);
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_word(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0u);
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_word(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0u);
        {
            lib_status status = x86_core_base_machine_run(machine, budget, &result);

            failed |= status != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
                result.executed != 0u || result.ticks != 0u ||
                result.elapsed_ticks != 0u || state.advanced_ticks != 0u ||
                ibmpc_hardware_test_board_base_composition_machine_fixture_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EIP) != 0x0100u;
            status = x86_core_base_machine_run(machine, budget, &result);
            failed |= status != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
                result.executed != 1u || result.ticks != 2u ||
                result.elapsed_ticks != 2u || state.advanced_ticks != 2u ||
                ibmpc_hardware_test_board_base_composition_machine_fixture_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EIP) != 0x0101u;
        }
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    if (ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_test_8086()) return 1;
    if (ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_test_80186()) return 2;
    if (ibmpc_hardware_test_board_base_composition_legacy_timing_normalization_test_fault_nonpublication()) return 3;
    lib_c_printf("LEGACY-TIMING-NORMALIZATION:OK\n");
    return 0;
}