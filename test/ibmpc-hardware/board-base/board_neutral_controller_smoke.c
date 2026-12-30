#include "lib/types/test_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"

int main(void)
{
    const ibmpc_hardware_board_base_config configuration = {
        .memory_bytes = 2u * 1024u * 1024u,
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .keyboard_topology = IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_NONE,
        .display_topology = IBMPC_HARDWARE_BOARD_BASE_DISPLAY_TOPOLOGY_NONE,
        .system_facade = IBMPC_HARDWARE_BOARD_BASE_SYSTEM_FACADE_NONE
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    lib_u32 value = 0u;
    lib_u8 scan_set = 0u;
    x86_core_base_machine_attachment_deadline_observation deadline = {0};
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_board_base_plan_create(&configuration, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    /* Standard controller routes remain; forced PC/AT endpoint routes do not. */
    failed |= !failed && (x86_core_base_machine_bus_read(machine, 0x20u, &value) !=
        LIB_STATUS_OK || x86_core_base_machine_bus_read(machine, 0x40u, &value) !=
        LIB_STATUS_OK || x86_core_base_machine_bus_read(machine, 0x60u, &value) !=
        LIB_STATUS_UNSUPPORTED || x86_core_base_machine_bus_read(machine, 0x92u, &value) !=
        LIB_STATUS_UNSUPPORTED || x86_core_base_machine_bus_read(machine, 0x3dau, &value) !=
        LIB_STATUS_UNSUPPORTED);
    failed |= !failed && ibmpc_hardware_board_base_keyboard_get_native_scan_set(board, &scan_set) !=
        LIB_STATUS_UNSUPPORTED;
    /* A neutral board has no VADP.  Its ordinary time callbacks must still
     * serve the controllers it does own without probing a PC display. */
    if (!failed) {
        /* PIT wake edges are board-owned even when a profile has no VADP. */
        failed |= x86_core_base_machine_bus_write(machine, 0x43u, 0x30u) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x40u, 3u) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x40u, 0u) != LIB_STATUS_OK;
        ibmpc_hardware_board_base_deadline_observe(board, 0u, &deadline);
        failed |= deadline.source_ticks == 0u;
        ibmpc_hardware_board_base_after_internal_advance(board, 1u, 1u);
    }

    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);

    /* Explicit system control does not require a PC/AT facade or display. */
    ibmpc_hardware_board_base_config present = configuration;
    present.system_control_port_present = LIB_TRUE;
    machine = LIB_NULL;
    plan = LIB_NULL;
    failed |= !failed && ibmpc_hardware_board_base_plan_create(&present, &plan) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_OK;
    failed |= !failed && (x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK || x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x92u, 2u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x92u, &value) != LIB_STATUS_OK || value != 2u ||
        x86_core_base_machine_bus_read(machine, 0x3dau, &value) != LIB_STATUS_UNSUPPORTED);
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    plan = LIB_NULL;
    machine = LIB_NULL;
    board = LIB_NULL;
    present.system_control_port_present = 2u;
    lib_test_assert(!failed);
    failed |= !failed && ibmpc_hardware_board_base_plan_create(&present, &plan) != LIB_STATUS_OK;
    failed |= !failed && (ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) !=
        LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL || board != LIB_NULL);
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}
