#ifndef DLL_RUNOS_BOARD_MEDIA_INTERFACE_H
#define DLL_RUNOS_BOARD_MEDIA_INTERFACE_H

#include "../storage/vhd_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"

enum { DLL_RUNOS_BOARD_KIT_ID = 2, DLL_RUNOS_BOARD_KIT_BYTES = 1440 * 1024 };

/* Both buffers are borrowed until registry and Machine teardown. */
lib_status dll_runos_board_media_create(dll_runos_storage_vhd *disk, lib_u8 *kit, ibmpc_hardware_board_base_media_registry **out);

#endif
