#ifndef RUNOS_FIRMWARE_FWCFG_H
#define RUNOS_FIRMWARE_FWCFG_H

#include "x86-core-base/machine/port_interface.h"

/* The one RunOS instance borrows the pinned VGA image through teardown. */
lib_status runos_fwcfg_install(x86_core_machine *machine, const lib_u8 *vga, lib_size bytes);
void runos_fwcfg_reset(void);
lib_u32 runos_fwcfg_vga_bytes(void);

#endif
