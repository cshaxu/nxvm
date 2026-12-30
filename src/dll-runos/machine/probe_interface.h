#ifndef DLL_RUNOS_MACHINE_PROBE_INTERFACE_H
#define DLL_RUNOS_MACHINE_PROBE_INTERFACE_H

#include "x86-core-base/machine/machine_interface.h"

lib_status dll_runos_machine_map_probe(x86_core_base_machine_context *machine, const lib_u8 image[4096]);
lib_status dll_runos_machine_map_boot(x86_core_base_machine_context *machine);
lib_status dll_runos_machine_probe(x86_core_base_machine_context *machine);

lib_status dll_runos_machine_finish_machine(x86_core_base_machine_context **machine);

#endif
