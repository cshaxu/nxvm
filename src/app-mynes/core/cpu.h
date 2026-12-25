#ifndef APP_MYNES_CORE_CPU_H
#define APP_MYNES_CORE_CPU_H

#include "core/machine.h"

lib_bool app_mynes_core_cpu_flag_is_set(const app_mynes_core_machine *machine, lib_u8 flag);
void app_mynes_core_cpu_set_nz(app_mynes_core_machine *machine, lib_u8 value);

#endif
