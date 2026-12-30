#ifndef DLL_RUNOS_BOARD_ATA_H
#define DLL_RUNOS_BOARD_ATA_H

#include "ibmpc-hardware/board-base/machine_board_interface.h"

#define DLL_RUNOS_BOARD_ATA_MEDIA_ID 1u

/* Use the same nonempty VHD extent for media queries and CMOS. */
ibmpc_hardware_board_base_media_geometry dll_runos_board_ata_geometry(lib_u32 sectors);
void dll_runos_board_ata_configure(ibmpc_hardware_board_base_plan_topology *topology, lib_u32 sectors);

/* After setting the topology, bind the frozen registry for the Board lifetime. */
lib_status dll_runos_board_ata_attach(ibmpc_hardware_board_base_plan *plan, ibmpc_hardware_board_base_media_registry *registry);

#endif
