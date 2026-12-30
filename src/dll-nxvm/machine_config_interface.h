#ifndef DLL_NXVM_DEFAULT_PROFILE_INTERFACE_H
#define DLL_NXVM_DEFAULT_PROFILE_INTERFACE_H

#include "ibmpc-hardware/board-base/pc_at_profile_interface.h"

#define DLL_NXVM_DEFAULT_AT_SESSION_OPTION_CPU_FPU 0x01u
#define DLL_NXVM_DEFAULT_AT_SESSION_OPTION_MEMORY 0x02u
#define DLL_NXVM_DEFAULT_AT_SESSION_OPTION_FLOPPY 0x04u

typedef struct dll_nxvm_default_at_request {
    lib_u32 requested_options;
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
    lib_size memory_bytes;
    lib_u8 floppy_cmos_type;
} dll_nxvm_default_at_request;

const ibmpc_hardware_board_base_pc_at_descriptor *
dll_nxvm_default_pc_at_descriptor_get(void);
lib_status dll_nxvm_default_at_plan_create(
    const dll_nxvm_default_at_request *request,
    ibmpc_hardware_board_base_pc_at_plan_snapshot *out_profile);

#endif
