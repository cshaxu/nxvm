/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_RB5C396_RB5C396_H
#define NXVM_HARDWARE_CHIPS_RB5C396_RB5C396_H

#include "nxvm-hardware/chips/rb5c396/rb5c396_interface.h"

struct nxvm_hardware_chips_rb5c396_device {
    lib_u8 index;
    lib_u8 registers[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT][NXVM_HARDWARE_CHIPS_RB5C396_REGISTER_COUNT];
    nxvm_hardware_chips_rb5c396_slot_inputs inputs[NXVM_HARDWARE_CHIPS_RB5C396_SLOT_COUNT];
};

#endif
