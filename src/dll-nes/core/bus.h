#ifndef DLL_NES_CORE_BUS_H
#define DLL_NES_CORE_BUS_H

#include "core/machine.h"

lib_status dll_nes_core_bus_read(dll_nes_core_machine *machine, lib_u16 address, lib_u8 *out_value);
lib_status dll_nes_core_bus_write(dll_nes_core_machine *machine, lib_u16 address, lib_u8 value);
void dll_nes_core_bus_trace_reset(dll_nes_core_machine *machine);

#endif
