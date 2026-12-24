#ifndef RUNOS_BOARD_MEDIA_H
#define RUNOS_BOARD_MEDIA_H

#include "../storage/vhd_interface.h"
#include "nxvm-hardware/board-base/media_interface.h"

enum { RUNOS_KIT_ID = 2, RUNOS_KIT_BYTES = 1440 * 1024 };

/* Both buffers are borrowed until registry and Machine teardown. */
lib_status runos_media_create(runos_vhd *disk, lib_u8 *kit, nxvm_hardware_board_base_media_registry **out);

#endif
