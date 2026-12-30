#include "ibmpc-hardware/board-base/xt_binding_interface.h"
#include "lib/types/file_interface.h"
#include "../board_binding_fixture_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

static lib_i32 ibmpc_hardware_test_board_base_composition_ram_create_success(lib_size memory_bytes)
{
    ibmpc_hardware_board_base_config config = { .memory_bytes = memory_bytes };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_size installed_bytes = 0u;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK;
    failed |= machine == LIB_NULL || board == LIB_NULL;
    failed |= !failed && x86_core_base_machine_get_memory_bytes(machine, &installed_bytes) !=
        LIB_STATUS_OK;
    failed |= !failed && installed_bytes != (memory_bytes == 0u ?
        (16u * 1024u * 1024u) : memory_bytes);
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ram_create_failure(lib_size memory_bytes)
{
    ibmpc_hardware_board_base_config config = { .memory_bytes = memory_bytes };
    lib_size attempts = 0u;
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    ibmpc_hardware_board_base_state *board = (ibmpc_hardware_board_base_state *)(lib_uptr)1u;
    lib_status status = ibmpc_hardware_test_board_base_constructor_failure(
        &config, &machine, &board, &attempts);

    return status != LIB_STATUS_NO_MEMORY || machine != LIB_NULL || board != LIB_NULL ||
        attempts != 1u;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_configuration_board_publication(void)
{
    const ibmpc_hardware_board_base_config configurations[] = {
        {0},
        {.auxiliary_pit_present = LIB_TRUE, .auxiliary_pit_base_port = 0x48u},
        {.keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI,
            .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
            .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x60u, 0x61u, 0x62u, 0x63u, 1u, 0u, 0u},
            .dma_controller_count = 1u, .pic_topology = IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE}
    };
    lib_i32 failed = 0;

    for (lib_size i = 0u; i < sizeof(configurations) / sizeof(configurations[0]); ++i) {
        x86_core_base_machine_context *machine = LIB_NULL;
        ibmpc_hardware_board_base_state *board = LIB_NULL;
        x86_core_base_machine_attachment expected;
        lib_status status = ibmpc_hardware_test_board_base_binding_create(&configurations[i], &machine, &expected);
        if (status == LIB_STATUS_OK) board = expected.context;

        failed |= status != LIB_STATUS_OK || machine == LIB_NULL || board == LIB_NULL;
        if (status == LIB_STATUS_OK && machine != LIB_NULL && board != LIB_NULL) {
            failed |= expected.context == (void *)machine;
        }
        x86_core_base_machine_destroy(machine);
    }
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_ram_create_preflight(void)
{
    ibmpc_hardware_board_base_config config = {0};
    x86_core_base_machine_clock_ratio *ratios[] = {
        &config.clock_plan.provider, &config.clock_plan.dma,
        &config.clock_plan.pit, &config.clock_plan.auxiliary_pit,
        &config.clock_plan.rtc, &config.clock_plan.vadp,
        &config.clock_plan.kbc
    };
    lib_i32 failed = 0;

    for (lib_size i = 0u; i < sizeof(ratios) / sizeof(ratios[0]); ++i) {
        lib_size attempts = 0u;
        x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
        ibmpc_hardware_board_base_state *board = (ibmpc_hardware_board_base_state *)(lib_uptr)1u;
        ratios[i]->numerator = 1u;
        failed |= ibmpc_hardware_test_board_base_constructor_failure(&config,
            &machine, &board, &attempts) != LIB_STATUS_INVALID_ARGUMENT;
        failed |= machine != LIB_NULL || board != LIB_NULL || attempts != 0u;
        if (machine != LIB_NULL && machine != (x86_core_base_machine_context *)(lib_uptr)1u)
            x86_core_base_machine_destroy(machine);
        ratios[i]->numerator = 0u;
    }
    {
        x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
        ibmpc_hardware_board_base_state *board = (ibmpc_hardware_board_base_state *)(lib_uptr)1u;
        failed |= ibmpc_hardware_board_base_create(LIB_NULL, &machine, &board) !=
            LIB_STATUS_INVALID_ARGUMENT;
        failed |= machine != LIB_NULL || board != LIB_NULL;
        board = (ibmpc_hardware_board_base_state *)(lib_uptr)1u;
        failed |= ibmpc_hardware_board_base_create(&config, LIB_NULL, &board) !=
            LIB_STATUS_INVALID_ARGUMENT;
        failed |= board != LIB_NULL;
    }
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_test_board_base_composition_ram_create_success(0u);
    failed |= ibmpc_hardware_test_board_base_composition_ram_create_success((2u * 1024u * 1024u));
    failed |= ibmpc_hardware_test_board_base_composition_ram_create_failure(0u);
    failed |= ibmpc_hardware_test_board_base_composition_ram_create_failure((2u * 1024u * 1024u));
    failed |= ibmpc_hardware_test_board_base_composition_ram_create_preflight();
    failed |= ibmpc_hardware_test_board_base_composition_configuration_board_publication();
    if (failed) return 1;
    lib_c_printf("%s\n", "RAM-CREATE:OK");
    lib_c_printf("%s\n", "CONFIG-BOARD-PUBLICATION:OK");
    return 0;
}
