#ifndef APP_NES_CORE_CPU_H
#define APP_NES_CORE_CPU_H

#include "core/machine.h"

lib_bool app_nes_core_cpu_flag_is_set(const app_nes_core_machine *machine, lib_u8 flag);
void app_nes_core_cpu_set_nz(app_nes_core_machine *machine, lib_u8 value);

#endif
