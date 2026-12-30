/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_RB5C396_RB5C396_H
#define IBMPC_HARDWARE_CHIPS_RB5C396_RB5C396_H

#include "ibmpc-hardware/chips/rb5c396/rb5c396_interface.h"

struct ibmpc_hardware_chips_rb5c396_device {
    lib_u8 index;
    lib_u8 registers[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT][IBMPC_HARDWARE_CHIPS_RB5C396_REGISTER_COUNT];
    ibmpc_hardware_chips_rb5c396_slot_inputs inputs[IBMPC_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
};

#endif
