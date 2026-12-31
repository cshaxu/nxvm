#ifndef APP_NES_CORE_BUS_H
#define APP_NES_CORE_BUS_H

#include "core/machine.h"

lib_status app_nes_core_bus_read(app_nes_core_machine *machine, lib_u16 address, lib_u8 *out_value);
lib_status app_nes_core_bus_write(app_nes_core_machine *machine, lib_u16 address, lib_u8 value);
void app_nes_core_bus_trace_reset(app_nes_core_machine *machine);

#endif
