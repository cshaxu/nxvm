#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/firmware_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "../absent_memory_fixture.h"

static lib_status ibmpc_hardware_test_board_base_composition_reset_rom_configure(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    static const lib_u8 halt[] = {0xf4u};
    static const lib_u8 reset_jump[] = {
        0xeau, 0x00u, 0x00u, 0x00u, 0xf0u,
        0x90u, 0x90u, 0x90u, 0x90u, 0x90u, 0x90u, 0x90u,
        0x90u, 0x90u, 0x90u, 0x90u
    };

    (void)opaque;
    if (x86_core_base_machine_firmware_register_immutable_rom(firmware, 0x000f0000u,
            halt, sizeof(halt)) != LIB_STATUS_OK) return LIB_STATUS_INTERNAL_ERROR;
    return x86_core_base_machine_firmware_register_immutable_rom(firmware, 0x000ffff0u,
        reset_jump, sizeof(reset_jump));
}

static lib_status ibmpc_hardware_test_board_base_composition_reset_rom_reset(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    (void)opaque;
    (void)firmware;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_firmware_provider ibmpc_hardware_test_board_base_composition_reset_rom_provider = {
    ibmpc_hardware_test_board_base_composition_reset_rom_configure, ibmpc_hardware_test_board_base_composition_reset_rom_reset, LIB_NULL
};

static lib_i32 ibmpc_hardware_test_board_base_composition_reset_rom_run(x86_core_base_cpu_profile profile)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = 0x00100000u,
        .cpu_profile = profile,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const x86_core_base_machine_run_budget budget = {4u, 0u};
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_state cpu;
    const ibmpc_hardware_board_base_absent_memory_config absent_memory = {
        0x00100000u, 0x00f00000u, 0xffu
    };
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_configure_absent_memory(board,
        &absent_memory) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bind_firmware_provider(machine,
        &ibmpc_hardware_test_board_base_composition_reset_rom_provider, LIB_NULL) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_run(machine, budget, &result) !=
        LIB_STATUS_OK;
    failed |= !failed && result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
    failed |= !failed && (result.executed != 2u ||
        x86_core_base_machine_get_cpu_state(machine, &cpu) != LIB_STATUS_OK ||
        cpu.cs != 0xf000u || cpu.eip != 1u);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "reset-rom profile=%d run-reason=%d detail=%08x pc=%08x\n",
            (int)profile, (int)result.reason, (unsigned int)result.detail,
            (unsigned int)result.linear_pc);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_absent_fallback_run(void)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const ibmpc_hardware_board_base_absent_memory_config absent = {
        0x000a0000u, 2u, 0xffu
    };
    const lib_u8 rom_byte = 0x5au;
    lib_size attempts = 0u;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_u8 byte = 0xaau;
    lib_i32 failed = 0;

    if (ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK) return 1;
    failed |= ibmpc_hardware_test_board_base_absent_memory_registration_failure(board, &absent,
        &attempts) != LIB_STATUS_NO_MEMORY || attempts != 1u ||
        ibmpc_hardware_test_board_base_absent_memory_is_configured(board) ||
        x86_core_base_machine_memory_inspect(machine, absent.physical_start,
            &byte, 1u) != LIB_STATUS_OK || byte != 0u;
    failed |= ibmpc_hardware_board_base_configure_absent_memory(board, &absent) !=
        LIB_STATUS_OK || !ibmpc_hardware_test_board_base_absent_memory_is_configured(board);
    failed |= x86_core_base_machine_register_immutable_rom_mapping(machine,
        absent.physical_start, &rom_byte, 1u) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_inspect(machine,
        absent.physical_start, (void *)&byte, 1u) != LIB_STATUS_OK ||
        byte != rom_byte;
    byte = 0u;
    failed |= x86_core_base_machine_memory_inspect(machine,
        absent.physical_start + 1u, (void *)&byte, 1u) != LIB_STATUS_OK ||
        byte != absent.read_value;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status ibmpc_hardware_test_board_base_composition_policy_configure(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    static const lib_u8 source[16] = {0xeau};
    static const lib_u8 high[16] = {0xccu};
    const lib_u32 mode = *(const lib_u32 *)opaque;
    lib_status status = x86_core_base_machine_firmware_register_immutable_rom(firmware,
        0x000ffff0u, source, mode == 0u ? 14u : mode == 1u ? 15u : 16u);

    if (status != LIB_STATUS_OK) return status;
    if (mode == 2u) return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        0xfffffff0u, high, sizeof(high));
    if (mode == 3u) return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        0x000efffeu, source, 4u);
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_reset_rom_policy(lib_u32 mode)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_firmware_provider provider = {
        ibmpc_hardware_test_board_base_composition_policy_configure, ibmpc_hardware_test_board_base_composition_reset_rom_reset, LIB_NULL
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = 1;

    if (ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_bind_firmware_provider(machine, &provider, &mode) !=
            LIB_STATUS_OK) goto done;
    if (mode == 0u) {
        if (x86_core_base_machine_immutable_rom_mapping_contains(machine, 0xfffffff0u, 1u)) goto done;
    } else {
        if (!x86_core_base_machine_immutable_rom_mapping_contains(machine,
                0xfffffff0u, mode == 1u ? 15u : 16u)) goto done;
        if (mode == 1u &&
            (!x86_core_base_machine_immutable_rom_mapping_contains(machine, 0xfffffff0u, 15u) ||
             x86_core_base_machine_immutable_rom_mapping_contains(machine, 0xfffffff0u, 16u))) goto done;
        if (mode == 3u &&
            (!x86_core_base_machine_immutable_rom_mapping_contains(machine, 0xffff0000u, 2u) ||
             x86_core_base_machine_immutable_rom_mapping_contains(machine, 0xffff0002u, 1u))) goto done;
    }
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_reset_alias_without_rom(x86_core_base_cpu_profile profile)
{
    static const lib_u8 halt[] = { 0xf4u };
    const ibmpc_hardware_board_base_config config = {
        .cpu_profile = profile
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_state cpu;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x000ffff0u, halt,
            sizeof(halt)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        result.executed != 1u ||
        x86_core_base_machine_get_cpu_state(machine, &cpu) != LIB_STATUS_OK || cpu.eip != 0xfff1u;

    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    for (lib_u32 mode = 0u; mode < 4u; ++mode) {
        if (ibmpc_hardware_test_board_base_composition_reset_rom_policy(mode)) return 1;
    }
    if (ibmpc_hardware_test_board_base_composition_reset_rom_run(X86_CORE_BASE_CPU_PROFILE_80286) ||
        ibmpc_hardware_test_board_base_composition_reset_rom_run(X86_CORE_BASE_CPU_PROFILE_80386) ||
        ibmpc_hardware_test_board_base_composition_reset_rom_run(X86_CORE_BASE_CPU_PROFILE_80486SX) ||
        ibmpc_hardware_test_board_base_composition_absent_fallback_run() || ibmpc_hardware_test_board_base_composition_reset_alias_without_rom(X86_CORE_BASE_CPU_PROFILE_80386) ||
        ibmpc_hardware_test_board_base_composition_reset_alias_without_rom(X86_CORE_BASE_CPU_PROFILE_80486SX)) return 1;
    lib_c_printf("%s\n", "RESET-ROM-ALIAS:OK");
    return 0;
}
