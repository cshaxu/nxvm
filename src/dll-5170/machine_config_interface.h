#ifndef DLL_5170_PROFILE_INTERFACE_H
#define DLL_5170_PROFILE_INTERFACE_H

#include "ibmpc-hardware/board-base/pc_at_profile_interface.h"

#define DLL_5170_SESSION_OPTION_MEMORY 0x02u
const ibmpc_hardware_board_base_pc_at_descriptor *
dll_5170_model_339_descriptor_get(void);
lib_status dll_5170_plan_create_memory(lib_size memory_bytes,
    ibmpc_hardware_board_base_pc_at_plan_snapshot *out_profile);

#endif
