#include "lib/types/test.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"

static lib_status configure(void *owner, x86_core_machine_firmware_context *firmware)
{
    /* Reset vector to F000:0000. Disable interrupts, then halt. */
    static const lib_u8 jump[] = {0xea, 0, 0, 0, 0xf0};
    lib_u8 image[65536] = {0xfa, 0xf4};
    (void)owner;
    lib_memory_copy(image + 0xfff0u, jump, sizeof(jump));
    return x86_core_machine_firmware_register_immutable_rom(firmware,
        0xf0000u, image, sizeof(image));
}

static lib_status reset(void *owner, x86_core_machine_firmware_context *firmware)
{
    (void)owner;
    return x86_core_machine_firmware_port_write(firmware, 0x92u, 2u);
}

static void exercise(x86_nxvm_board_config config, lib_u32 capability)
{
    static const x86_core_machine_firmware_provider firmware = {configure, reset, LIB_NULL};
    x86_core_machine *machine = LIB_NULL;
    x86_nxvm_board_state *board = LIB_NULL;
    x86_core_machine_run_result result;
    x86_core_cpu_state cpu;
    lib_u32 mask;
    lib_status status = x86_nxvm_board_create(&config, &machine, &board);
    if (!(x86_core_machine_execution_capabilities() & capability)) {
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED && machine == LIB_NULL &&
            board == LIB_NULL);
        return;
    }
    lib_test_assert(status == LIB_STATUS_OK && board != LIB_NULL && machine != LIB_NULL);
    lib_test_assert(x86_core_machine_bind_firmware_provider(machine, &firmware,
        LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_observe_address_clear_mask(machine, &mask) ==
        LIB_STATUS_OK && mask == 0u);
    lib_test_assert(x86_core_machine_run(machine,
        (x86_core_machine_run_budget){.ticks = 25000000u}, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(x86_core_machine_get_cpu_state(machine, &cpu) == LIB_STATUS_OK &&
        cpu.cs == 0xf000u && cpu.cs_base == 0xf0000u && cpu.eip == 2u && cpu.halted);
    lib_test_assert(x86_core_machine_destroy(machine) == LIB_STATUS_OK);
}

int main(void)
{
    x86_nxvm_board_config config = {
        .memory_bytes = 0x200000u, .ticks_per_instruction = 1u,
        .time_axis = {X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 25000000u}
    };
    exercise(config, X86_CORE_MACHINE_CAP_INSTRUCTION_BUDGET);
    config.retirement_time_contract = X86_CORE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    config.ticks_per_instruction = 0u;
    exercise(config, X86_CORE_MACHINE_CAP_HOST_SERVICE);
    return 0;
}
