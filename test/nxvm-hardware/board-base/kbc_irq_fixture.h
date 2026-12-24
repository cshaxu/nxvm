#ifndef NXVM_HARDWARE_TEST_BOARD_BASE_KBC_IRQ_FIXTURE_H
#define NXVM_HARDWARE_TEST_BOARD_BASE_KBC_IRQ_FIXTURE_H
#include "nxvm-hardware/board-base/pic_bus_interface.h"

typedef struct nxvm_hardware_test_board_base_kbc_irq_wiring {
    nxvm_hardware_board_base_pic_irq_source *keyboard;
    nxvm_hardware_board_base_pic_irq_source *auxiliary;
} nxvm_hardware_test_board_base_kbc_irq_wiring;

static void nxvm_hardware_test_board_base_kbc_irq_output(void *context, lib_bool auxiliary, lib_bool asserted)
{
    nxvm_hardware_test_board_base_kbc_irq_wiring *wiring = context;
    nxvm_hardware_board_base_pic_irq_source *source = auxiliary ? wiring->auxiliary : wiring->keyboard;
    if (asserted) nxvm_hardware_board_base_pic_irq_source_assert(source);
    else nxvm_hardware_board_base_pic_irq_source_deassert(source);
}

static lib_status nxvm_hardware_test_board_base_kbc_bind_irq(nxvm_hardware_test_board_base_kbc_irq_wiring *wiring,
    nxvm_hardware_board_base_pic_bus *master, nxvm_hardware_board_base_pic_bus *slave)
{
    lib_status status = nxvm_hardware_board_base_pic_irq_source_bind(&wiring->keyboard, master, slave, 1u);
    if (status == LIB_STATUS_OK)
        status = nxvm_hardware_board_base_pic_irq_source_bind(&wiring->auxiliary, master, slave, 12u);
    return status;
}
#endif
