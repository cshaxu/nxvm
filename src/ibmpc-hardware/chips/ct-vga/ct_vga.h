/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_CT_VGA_CT_VGA_H
#define IBMPC_HARDWARE_CHIPS_CT_VGA_CT_VGA_H

#include "ibmpc-hardware/chips/ct-vga/ct_vga_interface.h"

struct ibmpc_hardware_chips_ct_vga_device {
    ibmpc_hardware_chips_ct_vga_variant variant;
    lib_u8 extension_index;
    lib_u8 extensions[IBMPC_HARDWARE_CHIPS_CT_VGA_EXTENSION_REGISTER_COUNT];
    lib_u8 vram[IBMPC_HARDWARE_CHIPS_CT_VGA_VRAM_BYTES];
    lib_u8 sequencer_index;
    lib_u8 graphics_index;
    lib_u8 crtc_index;
    lib_u8 attribute_index;
    lib_bool attribute_data;
    lib_u8 sequencer[5];
    lib_u8 graphics[9];
    lib_u8 crtc[25];
    lib_u8 attribute[21];
    lib_u8 dac[256][3];
    lib_u8 dac_index;
    lib_u8 dac_address;
    lib_u8 dac_component;
    lib_bool dac_read_mode;
    lib_u8 pel_mask;
    lib_u8 misc_output;
    lib_bool vertical_retrace;
    lib_u64 generation;
    lib_u64 captured_generation;
    lib_bool captured;
    lib_bool captured_cursor_visible;
    lib_u8 latches[4];
};

#endif
