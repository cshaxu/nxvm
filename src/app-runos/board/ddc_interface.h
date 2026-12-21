#ifndef RUNOS_BOARD_DDC_H
#define RUNOS_BOARD_DDC_H

#include "lib/types/types_interface.h"

typedef struct runos_ddc {
    lib_u8 phase;
    lib_u8 next;
    lib_u8 bits;
    lib_u8 data;
    lib_u8 offset;
    lib_bool clock;
    lib_bool line;
    lib_bool low;
} runos_ddc;

void runos_ddc_drive(runos_ddc *bus, lib_bool clock, lib_bool line);

lib_u32 runos_ddc_gpio(const runos_ddc *bus, lib_u32 value, lib_u32 lane);

#endif
