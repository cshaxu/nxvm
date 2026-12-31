#ifndef APP_PC110_INKING_INTERFACE_H
#define APP_PC110_INKING_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "ibmpc-hardware/chips/vl82c420/vl82c420_interface.h"

typedef struct app_pc110_inking_point {
    lib_u8 x, y;
    lib_bool down;
} app_pc110_inking_point;

/* L2 bounded receiver: consecutive motion samples coalesce, while pen
 * transitions stay ordered until the guest acknowledges the packet. */
typedef struct app_pc110_inking {
    ibmpc_hardware_board_base_pic_irq_source *irq;
    ibmpc_hardware_board_base_pic_bus *pic_master;
    ibmpc_hardware_board_base_pic_bus *pic_slave;
    ibmpc_hardware_chips_vl82c420_device *configuration;
    lib_u16 base;
    lib_u8 control;
    lib_u8 packet[3];
    lib_u8 position;
    lib_bool pending;
    app_pc110_inking_point waiting[8];
    lib_u8 waiting_count;
} app_pc110_inking;

lib_status app_pc110_inking_install_routes(x86_core_base_machine_context *machine,
    app_pc110_inking *inking, lib_u16 base);
void app_pc110_inking_reset(app_pc110_inking *inking);
lib_status app_pc110_inking_sample(app_pc110_inking *inking,
    lib_u8 x, lib_u8 y, lib_bool down);

#endif
