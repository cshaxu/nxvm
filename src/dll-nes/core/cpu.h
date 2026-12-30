#ifndef DLL_NES_CORE_CPU_H
#define DLL_NES_CORE_CPU_H

#include "core/machine.h"

lib_bool dll_nes_core_cpu_flag_is_set(const dll_nes_core_machine *machine, lib_u8 flag);
void dll_nes_core_cpu_set_nz(dll_nes_core_machine *machine, lib_u8 value);

#endif
