#ifndef RUNOS_BOARD_ATA_H
#define RUNOS_BOARD_ATA_H

#include "x86-nxvm/board-base/machine_board_interface.h"

#define RUNOS_ATA_MEDIA_ID 1u

/* Use the same nonempty VHD extent for media queries and CMOS. */
x86_nxvm_board_media_geometry runos_ata_geometry(lib_u32 sectors);
void runos_ata_configure(x86_nxvm_board_plan_topology *topology, lib_u32 sectors);

/* After setting the topology, bind the frozen registry for the Board lifetime. */
lib_status runos_ata_attach(x86_nxvm_board_plan *plan, x86_nxvm_board_media_registry *registry);

#endif
