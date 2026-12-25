#ifndef APP_MYPC110_INKING_INTERFACE_H
#define APP_MYPC110_INKING_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "nxvm-hardware/chips/vl82c420/vl82c420_interface.h"

typedef struct app_mypc110_inking_point {
    lib_u8 x, y;
    lib_bool down;
} app_mypc110_inking_point;

/* L2 bounded receiver: consecutive motion samples coalesce, while pen
 * transitions stay ordered until the guest acknowledges the packet. */
typedef struct app_mypc110_inking {
    nxvm_hardware_board_base_pic_irq_source *irq;
    nxvm_hardware_board_base_pic_bus *pic_master;
    nxvm_hardware_board_base_pic_bus *pic_slave;
    nxvm_hardware_chips_vl82c420_device *configuration;
    lib_u16 base;
    lib_u8 control;
    lib_u8 packet[3];
    lib_u8 position;
    lib_bool pending;
    app_mypc110_inking_point waiting[8];
    lib_u8 waiting_count;
} app_mypc110_inking;

lib_status app_mypc110_inking_install_routes(x86_core_base_machine_context *machine,
    app_mypc110_inking *inking, lib_u16 base);
void app_mypc110_inking_reset(app_mypc110_inking *inking);
lib_status app_mypc110_inking_sample(app_mypc110_inking *inking,
    lib_u8 x, lib_u8 y, lib_bool down);

#endif
