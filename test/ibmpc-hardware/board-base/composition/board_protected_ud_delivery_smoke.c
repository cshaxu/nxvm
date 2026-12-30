#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"

#include "x86-core-soft/cpu/cpu_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "../board_board_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_GDT_BASE 0x0300u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_IDT_BASE 0x0400u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_CODE_BASE 0x2000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_STACK_BASE 0x3000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_HANDLER_OFFSET 0x0100u

typedef struct ibmpc_hardware_test_board_base_composition_ud_machine {
    x86_core_base_machine_context *machine;
} ibmpc_hardware_test_board_base_composition_ud_machine;

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_prepare(ibmpc_hardware_test_board_base_composition_ud_machine *state)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };

    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };

    if (state == LIB_NULL) return 0;
    lib_memory_set(state, 0, sizeof(*state));
    return ibmpc_hardware_board_base_create(&config, &state->machine, LIB_NULL) == LIB_STATUS_OK &&
        x86_core_base_machine_freeze_execution_providers(state->machine) == LIB_STATUS_OK &&
        x86_core_base_machine_reset(state->machine) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_gprs_same(const x86_core_base_cpu_debug_cpu_snapshot *before, const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return before->eax == after->eax &&
        before->ecx == after->ecx &&
        before->edx == after->edx &&
        before->ebx == after->ebx &&
        before->ebp == after->ebp &&
        before->esi == after->esi &&
        before->edi == after->edi;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_data_sregs_same(const x86_core_base_cpu_debug_cpu_snapshot *before, const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return lib_memory_compare(&before->es, &after->es,
            sizeof(before->es)) == 0 &&
        lib_memory_compare(&before->ss, &after->ss,
            sizeof(before->ss)) == 0 &&
        lib_memory_compare(&before->ds, &after->ds,
            sizeof(before->ds)) == 0 &&
        lib_memory_compare(&before->fs, &after->fs,
            sizeof(before->fs)) == 0 &&
        lib_memory_compare(&before->gs, &after->gs,
            sizeof(before->gs)) == 0;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_delivered(const x86_core_base_cpu_diagnostic *diagnostic)
{
    return !diagnostic->first_fault.valid &&
        diagnostic->last_delivered_exception.valid && (((diagnostic->last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_UD)) != 0u) &&
        diagnostic->last_delivered_exception.exception_code == 0u;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_boot_protected(ibmpc_hardware_test_board_base_composition_ud_machine *state,
    const lib_u8 *code, lib_size bytes, lib_u8 valid_gate)
{
    static const lib_u8 gdt[] = {
        0u,0u,0u,0u,0u,0u,0u,0u,
        0xffu,0xffu,0u,0x20u,0u,0x9au,0u,0u,
        0xffu,0xffu,0u,0x30u,0u,0x92u,0u,0u
    };
    lib_u8 idt[6u * 8u + 8u] = { 0u };
    /* Load architectural table registers through the guest instruction path. */
    static const lib_u8 setup[] = {
        0x0fu, 0x01u, 0x16u, 0x00u, 0x05u, /* LGDT [0500] */
        0x0fu, 0x01u, 0x1eu, 0x06u, 0x05u  /* LIDT [0506] */
    };
    const lib_u8 tables[] = {
        sizeof(gdt) - 1u, 0u, 0u, 3u, 0u, 0u,
        sizeof(idt) - 1u, 0u, 0u, 4u, 0u, 0u
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_FS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_GS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = { [X86_CORE_BASE_CPU_DEBUG_CS] = 8u,
            [X86_CORE_BASE_CPU_DEBUG_SS] = 0x10u, [X86_CORE_BASE_CPU_DEBUG_DS] = 0x10u,
            [X86_CORE_BASE_CPU_DEBUG_ES] = 0x10u, [X86_CORE_BASE_CPU_DEBUG_FS] = 0x10u,
            [X86_CORE_BASE_CPU_DEBUG_GS] = 0x10u, [X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF }
    };
    x86_core_base_machine_run_result result = {0};

    if (!ibmpc_hardware_test_board_base_composition_ud_prepare(state)) {
        return 0;
    }
    if (valid_gate) {
        idt[6u * 8u] = 0u;
        idt[6u * 8u + 1u] = 0x01u;
        idt[6u * 8u + 2u] = 0x08u;
        idt[6u * 8u + 5u] = 0x8eu;
    }
    if (x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_GDT_BASE, gdt,
            sizeof(gdt)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_IDT_BASE, idt,
            sizeof(idt)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_CODE_BASE, code,
            bytes) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_CODE_BASE + IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_HANDLER_OFFSET,
            (const lib_u8[]){ 0xf4u }, 1u) != LIB_STATUS_OK) {
        return 0;
    }
    return x86_core_base_machine_memory_write(state->machine, 0u, setup,
            sizeof(setup)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine, 0x0500u, tables,
            sizeof(tables)) == LIB_STATUS_OK &&
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){2u, 0u},
            &result) == LIB_STATUS_OK && result.executed == 2u &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        x86_core_base_machine_debug_write_register(state->machine, X86_CORE_BASE_CPU_DEBUG_CR0,
            X86_CORE_BASE_VCPU_CR0_PE) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_protected_delivery(const lib_u8 *code,
    lib_size bytes)
{
    lib_u32 frame[3u] = { 0u, 0u, 0u };
    ibmpc_hardware_test_board_base_composition_ud_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_ud_boot_protected(&state, code, bytes, LIB_TRUE);

    if (!failed) {
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 1u, 0u }, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_composition_ud_delivered(&diagnostic) ||
            after.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_HANDLER_OFFSET ||
            after.esp != before.esp - 12u ||
            after.eflags != (before.eflags & ~X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) ||
            !ibmpc_hardware_test_board_base_composition_ud_gprs_same(&before, &after) ||
            !ibmpc_hardware_test_board_base_composition_ud_data_sregs_same(&before, &after) ||
            x86_core_base_machine_debug_read_linear(state.machine,
                after.ss.base + after.esp, frame, sizeof(frame)) != LIB_STATUS_OK || frame[0] != 0u ||
            frame[1] != before.cs.selector ||
            frame[2] != (before.eflags | 0x00010000u);
    }
    if (!failed) {
        failed |= x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 1u, 0u }, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            after.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_UD_HANDLER_OFFSET + 1u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_metadata_and_lexeme(void)
{
    static const lib_u8 reserved[] = { 0x0fu, 0x25u, 0xc0u };
    static const lib_u8 adjacent[][3] = {
        { 0x0fu, 0x20u, 0xc0u }, { 0x0fu, 0x21u, 0xc0u },
        { 0x0fu, 0x22u, 0xc0u }, { 0x0fu, 0x23u, 0xc0u },
        { 0x0fu, 0x24u, 0xf0u }, { 0x0fu, 0x26u, 0xf0u }
    };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_size index;

    if (x86_core_soft_cpu_instruction_metadata_get(
            X86_CORE_SOFT_CPU_INSTRUCTION_0F, 0x25u, 0xc0u).valid ||
        x86_core_soft_cpu_instruction_lexeme_scan(reserved, sizeof(reserved),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, &lexeme)) return 0;
    for (index = 0u; index != sizeof(adjacent) / sizeof(adjacent[0]); ++index) {
        if (!x86_core_soft_cpu_instruction_metadata_get(
                X86_CORE_SOFT_CPU_INSTRUCTION_0F, adjacent[index][1],
                adjacent[index][2]).valid ||
            !x86_core_soft_cpu_instruction_lexeme_scan(adjacent[index],
                sizeof(adjacent[index]), X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_TRUE, &lexeme) || !lexeme.available) return 0;
    }
    return 1;
}
static lib_i32 ibmpc_hardware_test_board_base_composition_ud_lexeme_memory_form_rejection(void)
{
    static const lib_u8 invalid[][3] = {
        { 0x62u, 0xc0u, 0u }, { 0x8du, 0xc0u, 0u },
        { 0xc4u, 0xc0u, 0u }, { 0xc5u, 0xc0u, 0u },
        { 0xffu, 0xd8u, 0u }, { 0xffu, 0xe8u, 0u },
        { 0x0fu, 0x01u, 0xc0u }, { 0x0fu, 0xb2u, 0xc0u },
        { 0x0fu, 0xb4u, 0xc0u }, { 0x0fu, 0xb5u, 0xc0u }
    };
    static const lib_u8 valid[][3] = {
        { 0x62u, 0x00u, 0u }, { 0x8du, 0x00u, 0u },
        { 0xc4u, 0x00u, 0u }, { 0xc5u, 0x00u, 0u },
        { 0xffu, 0x18u, 0u }, { 0xffu, 0x28u, 0u },
        { 0x0fu, 0x01u, 0x00u }, { 0x0fu, 0xb2u, 0x00u },
        { 0x0fu, 0xb4u, 0x00u }, { 0x0fu, 0xb5u, 0x00u }
    };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_size index;

    for (index = 0u; index != sizeof(invalid) / sizeof(invalid[0]); ++index) {
        if (x86_core_soft_cpu_instruction_lexeme_scan(invalid[index],
                sizeof(invalid[index]), X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_TRUE, &lexeme)) return 0;
    }
    for (index = 0u; index != sizeof(valid) / sizeof(valid[0]); ++index) {
        if (!x86_core_soft_cpu_instruction_lexeme_scan(valid[index],
                sizeof(valid[index]), X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_TRUE, &lexeme) || !lexeme.available) return 0;
    }
    return 1;
}
static lib_i32 ibmpc_hardware_test_board_base_composition_ud_lexeme_primary_group_rejection(void)
{
    static const lib_u8 invalid[][2] = {
        { 0x8fu, 0xc8u }, { 0xc6u, 0xc8u }, { 0xc7u, 0xc8u },
        { 0xf6u, 0xc8u }, { 0xf7u, 0xc8u }, { 0xfeu, 0xd0u },
        { 0xffu, 0xf8u }
    };
    static const lib_u8 valid[][2] = {
        { 0x8fu, 0xc0u }, { 0xf6u, 0xd0u }, { 0xf7u, 0xd0u },
        { 0xfeu, 0xc0u }, { 0xffu, 0xf0u }
    };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_size index;

    for (index = 0u; index != sizeof(invalid) / sizeof(invalid[0]); ++index) {
        if (x86_core_soft_cpu_instruction_lexeme_scan(invalid[index],
                sizeof(invalid[index]), X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_TRUE, &lexeme)) return 0;
    }
    for (index = 0u; index != sizeof(valid) / sizeof(valid[0]); ++index) {
        if (!x86_core_soft_cpu_instruction_lexeme_scan(valid[index],
                sizeof(valid[index]), X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_TRUE, &lexeme) || !lexeme.available) return 0;
    }
    if (!x86_core_soft_cpu_instruction_lexeme_scan(
            (const lib_u8[]){ 0xc6u, 0xc0u, 0x12u }, 3u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, &lexeme) ||
        !x86_core_soft_cpu_instruction_lexeme_scan(
            (const lib_u8[]){ 0xc7u, 0xc0u, 0x78u, 0x56u, 0x34u, 0x12u },
            6u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, &lexeme)) return 0;
    return 1;
}
static lib_i32 ibmpc_hardware_test_board_base_composition_ud_lexeme_8086_pop_cs(void)
{
    static const lib_u8 pop_cs[] = { 0x0fu };
    x86_core_soft_cpu_instruction_lexeme lexeme;

    return x86_core_soft_cpu_instruction_lexeme_scan(pop_cs, sizeof(pop_cs),
        X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE, &lexeme) && lexeme.available &&
        lexeme.byte_count == 1u && lexeme.component_count == 1u &&
        !x86_core_soft_cpu_instruction_lexeme_scan(pop_cs, sizeof(pop_cs),
            X86_CORE_BASE_CPU_PROFILE_80186, LIB_FALSE, &lexeme);
}
static lib_i32 ibmpc_hardware_test_board_base_composition_ud_primary_metadata_and_lexeme(void)
{
    static const lib_u8 later[] = { 0xf1u };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    x86_core_soft_cpu_instruction_metadata metadata =
        x86_core_soft_cpu_instruction_metadata_get(
            X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY, 0xf1u, 0u);

    return metadata.valid && metadata.minimum_cpu == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        !x86_core_soft_cpu_instruction_lexeme_scan(
        later, sizeof(later), X86_CORE_BASE_CPU_PROFILE_80386,
        LIB_TRUE, &lexeme);
}
static x86_core_base_cpu_profile ibmpc_hardware_test_board_base_composition_ud_primary_expected_minimum(lib_u8 opcode)
{
    if (opcode == 0xd6u || opcode == 0xf1u) return X86_CORE_BASE_CPU_PROFILE_80486SX;
    if ((opcode >= 0x60u && opcode <= 0x62u) || opcode == 0x68u ||
        opcode == 0x69u || opcode == 0x6au || opcode == 0x6bu ||
        (opcode >= 0x6cu && opcode <= 0x6fu) || opcode == 0xc0u ||
        opcode == 0xc1u || opcode == 0xc8u || opcode == 0xc9u)
        return X86_CORE_BASE_CPU_PROFILE_80186;
    if (opcode == 0x63u) return X86_CORE_BASE_CPU_PROFILE_80286;
    if (opcode >= 0x64u && opcode <= 0x67u)
        return X86_CORE_BASE_CPU_PROFILE_80386;
    return X86_CORE_BASE_CPU_PROFILE_8086;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_primary_metadata_matrix(void)
{
    lib_u16 value;

    for (value = 0u; value != 0x100u; ++value) {
        lib_u8 opcode = (lib_u8)value;
        x86_core_soft_cpu_instruction_metadata metadata =
            x86_core_soft_cpu_instruction_metadata_get(
                X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY, opcode, 0u);
        if (!metadata.valid ||
            metadata.minimum_cpu != ibmpc_hardware_test_board_base_composition_ud_primary_expected_minimum(opcode)) return 0;
    }
    return 1;
}
static x86_core_base_cpu_profile ibmpc_hardware_test_board_base_composition_ud_0f_expected_minimum(lib_u8 opcode)
{
    if (opcode == 0x07u) return X86_CORE_BASE_CPU_PROFILE_AM386SXLV;
    if (opcode == 0x08u || opcode == 0x09u ||
        (opcode >= 0x10u && opcode <= 0x13u) ||
        opcode == 0xa2u || opcode == 0xaau || opcode == 0xb0u || opcode == 0xb1u ||
        opcode == 0xc0u || opcode == 0xc1u ||
        (opcode >= 0xc8u && opcode <= 0xcfu))
        return X86_CORE_BASE_CPU_PROFILE_80486SX;
    if (opcode == 0x00u || opcode == 0x01u || opcode == 0x02u ||
        opcode == 0x03u || opcode == 0x06u) return X86_CORE_BASE_CPU_PROFILE_80286;
    if ((opcode >= 0x20u && opcode <= 0x24u) || opcode == 0x26u ||
        (opcode >= 0x80u && opcode <= 0x8fu) ||
        (opcode >= 0x90u && opcode <= 0x9fu) || opcode == 0xa0u ||
        opcode == 0xa1u || opcode == 0xa3u || opcode == 0xa4u ||
        opcode == 0xa5u || opcode == 0xa8u || opcode == 0xa9u ||
        opcode == 0xabu || opcode == 0xacu || opcode == 0xadu ||
        opcode == 0xafu || (opcode >= 0xb2u && opcode <= 0xb7u) ||
        (opcode >= 0xbbu && opcode <= 0xbfu))
        return X86_CORE_BASE_CPU_PROFILE_80386;
    return (x86_core_base_cpu_profile)0xffu;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ud_0f_metadata_matrix(void)
{
    lib_u16 value;

    for (value = 0u; value != 0x100u; ++value) {
        lib_u8 opcode = (lib_u8)value;
        x86_core_soft_cpu_instruction_metadata metadata =
            x86_core_soft_cpu_instruction_metadata_get(
                X86_CORE_SOFT_CPU_INSTRUCTION_0F, opcode, 0xc0u);
        x86_core_base_cpu_profile expected = ibmpc_hardware_test_board_base_composition_ud_0f_expected_minimum(opcode);

        if ((expected == (x86_core_base_cpu_profile)0xffu) != (!metadata.valid) ||
            (metadata.valid && metadata.minimum_cpu != expected)) {
            lib_c_fprintf(lib_c_stderr, "0F metadata: opcode=%02x expected=%u valid=%u actual=%u\n",
                (lib_u32)opcode, (lib_u32)expected, (lib_u32)metadata.valid,
                (lib_u32)metadata.minimum_cpu);
            return 0;
        }
    }
    if (x86_core_soft_cpu_instruction_metadata_get(
            X86_CORE_SOFT_CPU_INSTRUCTION_0F, 0xbau, 0xc0u).valid ||
        !x86_core_soft_cpu_instruction_metadata_get(
            X86_CORE_SOFT_CPU_INSTRUCTION_0F, 0xbau, 0xe0u).valid) return 0;
    return 1;
}
static lib_i32 ibmpc_hardware_test_board_base_composition_ud_protected_invalid_gate(void)
{
    static const lib_u8 code[] = { 0x0fu, 0x01u, 0xf8u };
    ibmpc_hardware_test_board_base_composition_ud_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_ud_boot_protected(&state, code, sizeof(code), LIB_FALSE);

    if (!failed) {
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 1u, 0u }, &result), &result) ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            after.eip != before.eip || after.esp != before.esp ||
            after.eflags != before.eflags ||
            !ibmpc_hardware_test_board_base_composition_ud_gprs_same(&before, &after) ||
            !ibmpc_hardware_test_board_base_composition_ud_data_sregs_same(&before, &after);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    static const lib_u8 invalid_primary[] = { 0xf1u };
    static const lib_u8 reserved_0f[] = { 0x0fu, 0x01u, 0xf8u };
    static const lib_u8 reserved_0f25[] = { 0x0fu, 0x25u, 0xc0u };
    static const lib_u8 invalid_operand[] = { 0x62u, 0xc0u };
    static const lib_u8 invalid_lock[] = { 0xf0u, 0x90u };
    static const lib_u8 unsupported_invd[] = { 0x0fu, 0x08u };
    static const lib_u8 unsupported_wbinvd[] = { 0x0fu, 0x09u };
    static const lib_u8 unsupported_rsm[] = { 0x0fu, 0xaau };
    static const lib_u8 unsupported_res3[] = { 0x0fu, 0x07u };
    const lib_u8 *forms[] = {
        invalid_primary, reserved_0f, reserved_0f25, invalid_operand, invalid_lock,
        unsupported_invd, unsupported_wbinvd, unsupported_rsm, unsupported_res3
    };
    const lib_size sizes[] = {
        sizeof(invalid_primary), sizeof(reserved_0f), sizeof(reserved_0f25), sizeof(invalid_operand),
        sizeof(invalid_lock), sizeof(unsupported_invd), sizeof(unsupported_wbinvd),
        sizeof(unsupported_rsm), sizeof(unsupported_res3)
    };
    lib_size index;

    for (index = 0u; index < sizeof(forms) / sizeof(forms[0]); ++index) {
        if (!ibmpc_hardware_test_board_base_composition_ud_protected_delivery(forms[index], sizes[index])) {
            return 1;
        }
    }
    if (!ibmpc_hardware_test_board_base_composition_ud_metadata_and_lexeme() || !ibmpc_hardware_test_board_base_composition_ud_lexeme_memory_form_rejection() ||
        !ibmpc_hardware_test_board_base_composition_ud_lexeme_primary_group_rejection() ||
        !ibmpc_hardware_test_board_base_composition_ud_lexeme_8086_pop_cs() || !ibmpc_hardware_test_board_base_composition_ud_primary_metadata_and_lexeme() ||
        !ibmpc_hardware_test_board_base_composition_ud_primary_metadata_matrix() || !ibmpc_hardware_test_board_base_composition_ud_0f_metadata_matrix() ||
        !ibmpc_hardware_test_board_base_composition_ud_protected_invalid_gate()) {
        return 1;
    }
    lib_c_printf("PROTECTED-UD-DELIVERY:OK\n");
    lib_c_printf("0F25-METADATA:OK\n");
    lib_c_printf("0F-METADATA-MATRIX:OK\n");
    lib_c_printf("F1-METADATA:OK\n");
    lib_c_printf("PRIMARY-METADATA-MATRIX:OK\n");
    lib_c_printf("LEXEME-8086-POP-CS:OK\n");
    lib_c_printf("LEXEME-PRIMARY-GROUPS:OK\n");
    lib_c_printf("LEXEME-MEMORY-FORMS:OK\n");
    return 0;
}
