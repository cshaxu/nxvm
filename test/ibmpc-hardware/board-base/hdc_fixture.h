#include "lib/types/test_interface.h"
#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_HDC_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_HDC_FIXTURE_H
#include "ibmpc-hardware/board-base/hdc.h"

static inline void ibmpc_hardware_test_board_base_hdc_port_write(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 value)
{
    if (x86_core_base_machine_bus_write(machine, port, value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

static inline lib_u32 ibmpc_hardware_test_board_base_hdc_port_read(x86_core_base_machine_context *machine, lib_u16 port)
{
    lib_u32 value;
    if (x86_core_base_machine_bus_read(machine, port, &value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return value;
}

static inline ibmpc_hardware_chips_hdc_observation ibmpc_hardware_test_board_base_hdc_observe(const ibmpc_hardware_board_base_hdc *hdc)
{
    ibmpc_hardware_chips_hdc_observation result = {0};
    if (hdc != LIB_NULL)
        (void)ibmpc_hardware_chips_hdc_capture(hdc->chip, &result);
    return result;
}

static inline void ibmpc_hardware_test_board_base_hdc_service(ibmpc_hardware_board_base_hdc *hdc)
{
    lib_u64 due;
    if (ibmpc_hardware_board_base_hdc_next_due_tick(hdc, &due) == LIB_STATUS_OK)
        ibmpc_hardware_board_base_hdc_advance_at(hdc, due);
}
#endif
