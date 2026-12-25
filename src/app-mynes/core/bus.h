#ifndef APP_MYNES_CORE_BUS_H
#define APP_MYNES_CORE_BUS_H

#include "core/machine.h"

lib_status app_mynes_core_bus_read(app_mynes_core_machine *machine, lib_u16 address, lib_u8 *out_value);
lib_status app_mynes_core_bus_write(app_mynes_core_machine *machine, lib_u16 address, lib_u8 value);
void app_mynes_core_bus_trace_reset(app_mynes_core_machine *machine);

#endif
