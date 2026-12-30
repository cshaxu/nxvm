/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_MACHINE_MEDIA_FDD_INTERFACE_H
#define IBMPC_MACHINE_MEDIA_FDD_INTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/board-base/media_interface.h"
#include "lib/storage/medium_interface.h"

typedef struct ibmpc_machine_media_fdd ibmpc_machine_media_fdd;

lib_size ibmpc_machine_media_fdd_image_size(const ibmpc_machine_media_fdd *fdd);
lib_bool ibmpc_machine_media_fdd_has_media(const ibmpc_machine_media_fdd *fdd);
/* Caller owns the opaque object; provider contexts borrow it until destruction.
 * Allocate into an empty slot. Failure leaves that slot unchanged.
 * Calls are serialized by the stopped/paused Machine owner. */
lib_status ibmpc_machine_media_fdd_allocate(const ibmpc_hardware_board_base_media_geometry *geometry,
    ibmpc_machine_media_fdd **out_fdd);
void ibmpc_machine_media_fdd_destroy(ibmpc_machine_media_fdd **fdd);
void ibmpc_machine_media_fdd_reset(ibmpc_machine_media_fdd *fdd);
void ibmpc_machine_media_fdd_create_for(ibmpc_machine_media_fdd *fdd);
lib_status ibmpc_machine_media_fdd_replace_bytes(ibmpc_machine_media_fdd *fdd, const void *bytes,
    lib_size byte_count);
lib_status ibmpc_machine_media_fdd_insert_for(ibmpc_machine_media_fdd *fdd, const char *file_name,
    lib_storage_medium_mode mode);
lib_status ibmpc_machine_media_fdd_remove_for(ibmpc_machine_media_fdd *fdd);
const ibmpc_hardware_board_base_media_provider *ibmpc_machine_media_fdd_media_provider(void);

#ifdef __cplusplus
}
#endif

#endif
