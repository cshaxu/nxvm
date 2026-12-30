#ifndef IBMPC_HARDWARE_CHIPS_VL82C420_VL82C420_H
#define IBMPC_HARDWARE_CHIPS_VL82C420_VL82C420_H

#include "ibmpc-hardware/chips/vl82c420/vl82c420_interface.h"

struct ibmpc_hardware_chips_vl82c420_device {
    lib_u8 scamp[128];
    lib_u8 block2[256];
    lib_u8 eced[256];
    lib_u8 selected[3];
    lib_u8 unlock_progress;
    lib_bool block2_unlocked;
    lib_bool smi_armed;
    lib_bool smi_asserted;
    lib_bool resume_button_asserted;
    lib_bool resume_smi_pending;
};

#endif
