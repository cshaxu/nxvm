#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_KBC_IRQ_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_KBC_IRQ_FIXTURE_H
#include "ibmpc-hardware/board-base/pic_bus_interface.h"

typedef struct ibmpc_hardware_test_board_base_kbc_irq_wiring {
    ibmpc_hardware_board_base_pic_irq_source *keyboard;
    ibmpc_hardware_board_base_pic_irq_source *auxiliary;
} ibmpc_hardware_test_board_base_kbc_irq_wiring;

static void ibmpc_hardware_test_board_base_kbc_irq_output(void *context, lib_bool auxiliary, lib_bool asserted)
{
    ibmpc_hardware_test_board_base_kbc_irq_wiring *wiring = context;
    ibmpc_hardware_board_base_pic_irq_source *source = auxiliary ? wiring->auxiliary : wiring->keyboard;
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(source);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(source);
}

static lib_status ibmpc_hardware_test_board_base_kbc_bind_irq(ibmpc_hardware_test_board_base_kbc_irq_wiring *wiring,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave)
{
    lib_status status = ibmpc_hardware_board_base_pic_irq_source_bind(&wiring->keyboard, master, slave, 1u);
    if (status == LIB_STATUS_OK)
        status = ibmpc_hardware_board_base_pic_irq_source_bind(&wiring->auxiliary, master, slave, 12u);
    return status;
}
#endif
