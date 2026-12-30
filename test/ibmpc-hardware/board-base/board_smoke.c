#include "ibmpc-hardware/board-base/xt_binding_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/test_interface.h"

/* The complete board links without any App, firmware or media inputs. */
static lib_i32 ibmpc_hardware_test_board_base_check_board(ibmpc_hardware_board_base_keyboard_topology keyboard,
    ibmpc_hardware_chips_pit825x_personality pit)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 1000000u},
        .shared_pit_personality = pit,
        .keyboard_topology = keyboard,
        .keyboard_binding = &ibmpc_hardware_board_base_xt_binding,
        .keyboard_settings = &(const ibmpc_hardware_board_xt_ppi_keyboard_config) {0x60u, 0x61u, 0x62u, 0x63u, 1u, 0x0du, 0x02u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    lib_u32 value = 0u;
    lib_u8 scan_set = 0u;
    lib_i32 failed = 1;

    lib_test_assert(ibmpc_hardware_board_base_plan_create(&config, &plan) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board) == LIB_STATUS_OK);
    lib_test_assert(machine != LIB_NULL && board != LIB_NULL);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_keyboard_get_native_scan_set(board, &scan_set) == LIB_STATUS_OK);
    lib_test_assert(scan_set == (keyboard == IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI ?
        IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_SCAN_SET_1 : IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_SCAN_SET_2));
    /* CR is not CE until the next input clock; pit_ports owns the exact count
     * assertion. This matrix proves board route installation and reset. */
    if (x86_core_base_machine_bus_write(machine, 0x43u, 0x34u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x40u, 18u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x40u, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(machine, 0x43u, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x40u, &value) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x40u, &value) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

lib_i32 main(void)
{
    return ibmpc_hardware_test_board_base_check_board(IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254) |
        ibmpc_hardware_test_board_base_check_board(IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_8042, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253) |
        ibmpc_hardware_test_board_base_check_board(IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8254) |
        ibmpc_hardware_test_board_base_check_board(IBMPC_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI, IBMPC_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253);
}
