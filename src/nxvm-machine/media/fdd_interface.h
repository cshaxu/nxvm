/* Copyright 2012-2014 Neko. */

#ifndef NXVM_MACHINE_MEDIA_FDD_INTERFACE_H
#define NXVM_MACHINE_MEDIA_FDD_INTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "nxvm-hardware/board-base/media_interface.h"
#include "lib/storage/medium_interface.h"

typedef struct nxvm_machine_media_fdd nxvm_machine_media_fdd;

lib_size nxvm_machine_media_fdd_image_size(const nxvm_machine_media_fdd *fdd);
lib_bool nxvm_machine_media_fdd_has_media(const nxvm_machine_media_fdd *fdd);
/* Caller owns the opaque object; provider contexts borrow it until destruction.
 * Allocate into an empty slot. Failure leaves that slot unchanged.
 * Calls are serialized by the stopped/paused Machine owner. */
lib_status nxvm_machine_media_fdd_allocate(const nxvm_hardware_board_base_media_geometry *geometry,
    nxvm_machine_media_fdd **out_fdd);
void nxvm_machine_media_fdd_destroy(nxvm_machine_media_fdd **fdd);
void nxvm_machine_media_fdd_reset(nxvm_machine_media_fdd *fdd);
void nxvm_machine_media_fdd_create_for(nxvm_machine_media_fdd *fdd);
lib_status nxvm_machine_media_fdd_replace_bytes(nxvm_machine_media_fdd *fdd, const void *bytes,
    lib_size byte_count);
lib_status nxvm_machine_media_fdd_insert_for(nxvm_machine_media_fdd *fdd, const char *file_name,
    lib_storage_medium_mode mode);
lib_status nxvm_machine_media_fdd_remove_for(nxvm_machine_media_fdd *fdd);
const nxvm_hardware_board_base_media_provider *nxvm_machine_media_fdd_media_provider(void);

#ifdef __cplusplus
}
#endif

#endif
