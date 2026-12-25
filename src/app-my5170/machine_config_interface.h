#ifndef APP_MY5170_PROFILE_INTERFACE_H
#define APP_MY5170_PROFILE_INTERFACE_H

#include "nxvm-hardware/board-base/pc_at_profile_interface.h"

#define APP_MY5170_SESSION_OPTION_MEMORY 0x02u
const nxvm_hardware_board_base_pc_at_descriptor *
app_my5170_model_339_descriptor_get(void);
lib_status app_my5170_plan_create_memory(lib_size memory_bytes,
    nxvm_hardware_board_base_pc_at_plan_snapshot *out_profile);

#endif
