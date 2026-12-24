#ifndef NXVM_ADAPTER_MOUSE_MAPPER_H
#define NXVM_ADAPTER_MOUSE_MAPPER_H
#include "lib/types/scalar_interface.h"


typedef struct nxvm_adapter_mouse_report {
    lib_i16 delta_x;
    lib_i16 delta_y;
    lib_u8 buttons;
} nxvm_adapter_mouse_report;

/* Pure conversion translates host-relative coordinates into PS/2 convention. The
 * KBC remains the sole owner of packet bytes and guest-visible state. */
lib_status nxvm_adapter_mouse_map_host_relative(lib_i16 host_delta_x,
    lib_i16 host_delta_y, lib_u8 host_buttons,
    nxvm_adapter_mouse_report *out_report);

#endif
