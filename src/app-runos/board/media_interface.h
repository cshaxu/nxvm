#ifndef RUNOS_BOARD_MEDIA_H
#define RUNOS_BOARD_MEDIA_H

#include "../storage/vhd_interface.h"
#include "x86-nxvm/board-base/media_interface.h"

/* Borrow the disk until the registry and its Machine have been destroyed. */
lib_status runos_media_create(runos_vhd *disk, x86_nxvm_board_media_registry **out);

#endif
