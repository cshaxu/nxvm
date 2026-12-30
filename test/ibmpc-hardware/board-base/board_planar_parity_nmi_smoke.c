#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "x86-core-base/machine/machine_interface.h"

#include "composition/planar_parity_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_planar_parity_shared_memory(void)
{
    ibmpc_hardware_board_base_config config = {0};
    ibmpc_hardware_board_at_planar_parity_config parity = {
        .port = IBMPC_HARDWARE_BOARD_BASE_PC_AT_PORT_B,
        .memory_bytes = 512u * 1024u,
        .refresh_status_source = IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1,
        .refresh_status_toggle_ticks = 0u
    };
    ibmpc_hardware_board_at_planar_parity_observation observation;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_i32 failed = 0;

    config.memory_bytes = 512u * 1024u;
    if (ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK) failed = 1;
    else if (ibmpc_hardware_board_base_configure_planar_parity(board, &parity) != LIB_STATUS_OK) failed = 2;
    else if (x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK) failed = 3;
    else if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK) failed = 4;
    if (!failed) failed |= ibmpc_hardware_test_board_base_composition_planar_parity_memory_fault(machine, board);
    if (!failed) failed |= ibmpc_hardware_board_base_get_planar_parity_observation(board,
        &observation) != LIB_STATUS_OK || !observation.latched ||
        !observation.nmi_signaled;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status ibmpc_hardware_test_board_base_planar_conflict_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *value)
{
    (void)tick;
    (void)owner;
    if (port != IBMPC_HARDWARE_BOARD_BASE_PC_AT_PORT_B) return LIB_STATUS_INVALID_ARGUMENT;
    *value = 0x5au;
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_planar_parity_publication_rollback(void)
{
    const ibmpc_hardware_board_base_config config = {.memory_bytes = 512u * 1024u};
    const ibmpc_hardware_board_at_planar_parity_config parity = {
        .port = IBMPC_HARDWARE_BOARD_BASE_PC_AT_PORT_B, .memory_bytes = 512u * 1024u,
        .refresh_status_source = IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    const x86_core_base_machine_port_route conflict = {
        .address = IBMPC_HARDWARE_BOARD_BASE_PC_AT_PORT_B, .read = ibmpc_hardware_test_board_base_planar_conflict_read,
        .owner = &machine
    };
    lib_i32 failed = 1;

    if (ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_install_port_routes(machine, &conflict, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_planar_parity(board, &parity) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_test_board_base_composition_planar_parity_memory_binding(machine, LIB_NULL) ||
        board->planar_parity != LIB_NULL ||
        x86_core_base_machine_remove_port_routes(machine, &machine) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_planar_parity(board, &parity) != LIB_STATUS_OK ||
        ibmpc_hardware_test_board_base_composition_planar_parity_memory_binding(machine, board->planar_parity) ||
        board->planar_parity == LIB_NULL) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    ibmpc_hardware_board_base_config config = {0};
    ibmpc_hardware_board_at_planar_parity_config parity = {
        .port = IBMPC_HARDWARE_BOARD_BASE_PC_AT_PORT_B,
        .memory_bytes = 512u * 1024u,
        .refresh_status_source = IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1,
        .refresh_status_toggle_ticks = 0u
    };
    ibmpc_hardware_board_base_rtc_cmos_config cmos = {0};
    ibmpc_hardware_board_at_planar_parity_observation observation;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_u32 value = 0u;
    lib_i32 failed = 0;
    const x86_core_base_machine_memory_alias_config reset_alias = {
        0xfffffff0u, 0x000ffff0u, 16u
    };

    config.ticks_per_instruction = 1u;
    cmos.index_port = 0x0070u;
    cmos.data_port = 0x0071u;
    cmos.irq = 8u;
    cmos.nmi_mask_bit = 0x80u;
    cmos.ticks_per_second = 1u;
    failed |= ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_planar_parity(board, &parity) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_configure_rtc_cmos(board, &cmos) != LIB_STATUS_OK ||
        x86_core_base_machine_install_memory_aliases(machine, &reset_alias, 1u,
            LIB_FALSE) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x0061u, &value) != LIB_STATUS_OK ||
        (value & 0x94u) != 0x14u ||
        (ibmpc_hardware_chips_pit825x_advance(board->shared_pit, 18u),
         x86_core_base_machine_bus_read(machine, 0x0061u, &value) != LIB_STATUS_OK) ||
        (value & 0x10u) != 0u ||

        x86_core_base_machine_bus_write(machine, 0x0070u, 0x80u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_report_planar_parity_fault(board) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_get_planar_parity_observation(board, &observation) !=
            LIB_STATUS_OK || !observation.latched || observation.nmi_signaled ||
        x86_core_base_machine_bus_write(machine, 0x0070u, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_get_planar_parity_observation(board, &observation) !=
            LIB_STATUS_OK || !observation.nmi_signaled ||
        x86_core_base_machine_bus_read(machine, 0x0061u, &value) != LIB_STATUS_OK ||
        (value & 0x84u) != 0x84u ||
        x86_core_base_machine_bus_write(machine, 0x0061u, 0xc4u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x0061u, &value) != LIB_STATUS_OK ||
        (value & 0xc0u) != 0x80u ||
        x86_core_base_machine_bus_write(machine, 0x0061u, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x0061u, 0x04u) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_get_planar_parity_observation(board, &observation) !=
            LIB_STATUS_OK || observation.latched || observation.nmi_signaled ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_get_planar_parity_observation(board, &observation) !=
            LIB_STATUS_OK || !observation.enabled || observation.latched;
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    failed |= ibmpc_hardware_test_board_base_planar_parity_shared_memory() || ibmpc_hardware_test_board_base_composition_planar_parity_unbound_reconfigure() ||
        ibmpc_hardware_test_board_base_planar_parity_publication_rollback();
    if (failed) return 1;
    lib_c_printf("PLANAR-MEMORY-PARITY:OK\n");
    return 0;
}
