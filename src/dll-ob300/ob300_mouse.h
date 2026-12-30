#ifndef DLL_OB300_MOUSE_H
#define DLL_OB300_MOUSE_H

#include "ibmpc-hardware/board-base/board_profile_interface.h"

typedef struct dll_ob300_mouse {
    ibmpc_hardware_board_base_pic_irq_source *irq;
    lib_i16 arm_x;
    lib_i16 arm_y;
    lib_i16 x;
    lib_i16 y;
    lib_u8 buttons;
    lib_u8 control;
    lib_bool sensing;
} dll_ob300_mouse;

lib_status dll_ob300_mouse_install(dll_ob300_mouse *mouse,
    const ibmpc_hardware_board_base_profile_services *services);
void dll_ob300_mouse_reset(dll_ob300_mouse *mouse);
/* True while a merged stroke still needs another guest sample. */
lib_bool dll_ob300_mouse_receive(dll_ob300_mouse *mouse, lib_i32 dx, lib_i32 dy, lib_u32 buttons);

#endif
