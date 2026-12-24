#include "lib/types/test_interface.h"
#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_HDC_FIXTURE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_HDC_FIXTURE_H
#include "nxvm-hardware/board-base/hdc.h"

static inline void nxvm_hardware_test_board_base_hdc_port_write(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 value)
{
    if (x86_core_base_machine_bus_write(machine, port, value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

static inline lib_u32 nxvm_hardware_test_board_base_hdc_port_read(x86_core_base_machine_context *machine, lib_u16 port)
{
    lib_u32 value;
    if (x86_core_base_machine_bus_read(machine, port, &value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return value;
}

static inline nxvm_hardware_chips_hdc_observation nxvm_hardware_test_board_base_hdc_observe(const nxvm_hardware_board_base_hdc *hdc)
{
    nxvm_hardware_chips_hdc_observation result = {0};
    if (hdc != LIB_NULL)
        (void)nxvm_hardware_chips_hdc_capture(hdc->chip, &result);
    return result;
}

static inline void nxvm_hardware_test_board_base_hdc_service(nxvm_hardware_board_base_hdc *hdc)
{
    lib_u64 due;
    if (nxvm_hardware_board_base_hdc_next_due_tick(hdc, &due) == LIB_STATUS_OK)
        nxvm_hardware_board_base_hdc_advance_at(hdc, due);
}
#endif
