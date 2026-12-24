#ifndef NXVM_HARDWARE_ADAPTER_MOUSE_MAPPER_INTERFACE_H
#define NXVM_HARDWARE_ADAPTER_MOUSE_MAPPER_INTERFACE_H
#include "lib/types/scalar_interface.h"


typedef struct nxvm_hardware_adapter_mouse_report {
    lib_i16 delta_x;
    lib_i16 delta_y;
    lib_u8 buttons;
} nxvm_hardware_adapter_mouse_report;

/* Saturate host motion before reversing Y. The PS/2 device owns packet
 * encoding and guest-visible state. */
lib_status nxvm_hardware_adapter_mouse_map_host_relative(lib_i32 host_delta_x,
    lib_i32 host_delta_y, lib_u8 host_buttons,
    nxvm_hardware_adapter_mouse_report *out_report);

#endif
