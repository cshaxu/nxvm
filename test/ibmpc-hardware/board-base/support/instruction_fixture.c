#include "lib/types/memory_interface.h"
#include "instruction_fixture.h"

lib_bool ibmpc_hardware_test_board_base_support_instruction_prepare(
    x86_core_base_cpu_profile profile, ibmpc_hardware_test_board_base_support_instruction *state)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = profile, .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };
    lib_memory_set(state, 0, sizeof(*state));
    return ibmpc_hardware_board_base_create(&config, &state->machine, &state->board) == LIB_STATUS_OK &&
        x86_core_base_machine_freeze_execution_providers(state->machine) == LIB_STATUS_OK &&
        x86_core_base_machine_reset(state->machine) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) == LIB_STATUS_OK;
}

lib_status ibmpc_hardware_test_board_base_support_instruction_seed(
    ibmpc_hardware_test_board_base_support_instruction *state, lib_u32 esp, lib_u32 eax)
{
    const x86_core_base_cpu_debug_register_patch registers = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = {
            [X86_CORE_BASE_CPU_DEBUG_EAX] = eax, [X86_CORE_BASE_CPU_DEBUG_ECX] = 0xb1b25566u,
            [X86_CORE_BASE_CPU_DEBUG_EDX] = 0xc1c27788u, [X86_CORE_BASE_CPU_DEBUG_EBX] = 0xd1d299aau,
            [X86_CORE_BASE_CPU_DEBUG_ESP] = esp, [X86_CORE_BASE_CPU_DEBUG_EBP] = 0xe1e2bbcdu,
            [X86_CORE_BASE_CPU_DEBUG_ESI] = 0xf1f2ddefu, [X86_CORE_BASE_CPU_DEBUG_EDI] = 0x1122a5a5u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = 0x245u
        }
    };
    return x86_core_base_machine_debug_patch_registers(state->machine, &registers);
}

static lib_bool ibmpc_hardware_test_board_base_support_instruction_enter_protected(
    ibmpc_hardware_test_board_base_support_instruction *state, const lib_u8 *gdt, lib_size gdt_bytes)
{
    static const lib_u8 pointer[] = {0x1fu, 0u, 0u, 0x03u, 0u, 0u};
    static const lib_u8 bootstrap[] = {
        0x0fu, 0x01u, 0x16u, 0x00u, 0x01u, 0xb8u, 0x01u, 0x00u,
        0x0fu, 0x01u, 0xf0u, 0xb8u, 0x10u, 0x00u, 0x8eu, 0xd8u,
        0x8eu, 0xc0u, 0xb8u, 0x18u, 0x00u, 0x8eu, 0xd0u, 0xbcu,
        0x00u, 0x80u, 0xeau, 0x00u, 0x00u, 0x08u, 0x00u
    };
    x86_core_base_machine_run_result result;

    return x86_core_base_machine_memory_write(state->machine, 0x0100u, pointer,
        sizeof(pointer)) == LIB_STATUS_OK && x86_core_base_machine_memory_write(
        state->machine, 0x0300u, gdt, gdt_bytes) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(state->machine, 0u, bootstrap,
        sizeof(bootstrap)) == LIB_STATUS_OK &&
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){10u, 0u},
            &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.executed == 10u;
}

lib_bool ibmpc_hardware_test_board_base_support_instruction_prepare_far_load(ibmpc_hardware_test_board_base_support_instruction *state)
{
    static const lib_u8 gdt[] = {
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x20u, 0u, 0x9au, 0u, 0u,
        0xffu, 0xffu, 0u, 0u, 0u, 0x92u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x40u, 0u, 0x92u, 0u, 0u
    };

    return ibmpc_hardware_test_board_base_support_instruction_prepare(X86_CORE_BASE_CPU_PROFILE_80386, state) &&
        ibmpc_hardware_test_board_base_support_instruction_enter_protected(state, gdt, sizeof(gdt));
}

lib_bool ibmpc_hardware_test_board_base_support_instruction_boot_protected(
    ibmpc_hardware_test_board_base_support_instruction *state, lib_u8 limit_segment,
    lib_u16 limit, lib_bool expdown)
{
    lib_u8 gdt[] = {
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x20u, 0u, 0x9au, 0u, 0u,
        0xffu, 0xffu, 0u, 0x30u, 0u, 0x92u, 0u, 0u,
        0xffu, 0xffu, 0u, 0x40u, 0u, 0x92u, 0u, 0u
    };
    const x86_core_base_cpu_debug_register reg = limit_segment == 0u ?
        X86_CORE_BASE_CPU_DEBUG_SS : X86_CORE_BASE_CPU_DEBUG_DS;
    const x86_core_base_cpu_debug_register_patch segment = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(reg),
        .values = {
            [X86_CORE_BASE_CPU_DEBUG_SS] = 0x18u,
            [X86_CORE_BASE_CPU_DEBUG_DS] = 0x10u
        }
    };
    lib_u8 descriptor = limit_segment == 0u ? 24u : 16u;

    /* Prepare the original invalid-stack precondition at the paused boundary.
     * Executing MOV SS with that ESP would fault before the tested instruction. */
    if (!ibmpc_hardware_test_board_base_support_instruction_enter_protected(state, gdt, sizeof(gdt)))
        return LIB_FALSE;
    gdt[descriptor] = (lib_u8)limit;
    gdt[descriptor + 1u] = (lib_u8)(limit >> 8);
    if (limit_segment == 0u && expdown) gdt[descriptor + 5u] = 0x96u;
    return x86_core_base_machine_memory_write(state->machine, 0x0300u, gdt,
        sizeof(gdt)) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_patch_registers(state->machine, &segment) == LIB_STATUS_OK;
}

lib_bool ibmpc_hardware_test_board_base_support_instruction_segments_same(
    const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return lib_memory_compare(&before->es, &after->es, sizeof(before->es)) == 0 &&
        lib_memory_compare(&before->cs, &after->cs, sizeof(before->cs)) == 0 &&
        lib_memory_compare(&before->ss, &after->ss, sizeof(before->ss)) == 0 &&
        lib_memory_compare(&before->ds, &after->ds, sizeof(before->ds)) == 0 &&
        lib_memory_compare(&before->fs, &after->fs, sizeof(before->fs)) == 0 &&
        lib_memory_compare(&before->gs, &after->gs, sizeof(before->gs)) == 0;
}
