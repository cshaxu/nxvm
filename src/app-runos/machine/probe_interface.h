#ifndef RUNOS_MACHINE_PROBE_H
#define RUNOS_MACHINE_PROBE_H

#include "x86-core-base/machine/machine_interface.h"

lib_status runos_map_probe(x86_core_base_machine_context *machine, const lib_u8 image[4096]);
lib_status runos_map_boot(x86_core_base_machine_context *machine);
lib_status runos_probe(x86_core_base_machine_context *machine);

lib_status runos_finish_machine(x86_core_base_machine_context **machine);

#endif
