/* Copyright 2012-2014 Neko. */

#ifndef NXVM_MACHINE_MEDIA_HDD_INTERFACE_H
#define NXVM_MACHINE_MEDIA_HDD_INTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "nxvm-hardware/board-base/media_interface.h"
#include "lib/storage/medium_interface.h"

typedef struct nxvm_machine_media_hdd nxvm_machine_media_hdd;

lib_size nxvm_machine_media_hdd_image_size(const nxvm_machine_media_hdd *hdd);
lib_size nxvm_machine_media_hdd_raw_byte_count(const nxvm_machine_media_hdd *hdd);
lib_u32 nxvm_machine_media_hdd_cylinders(const nxvm_machine_media_hdd *hdd);
lib_bool nxvm_machine_media_hdd_has_media(const nxvm_machine_media_hdd *hdd);
/* Same ownership, failure and serialization contract as the FDD object. */
lib_status nxvm_machine_media_hdd_allocate(nxvm_machine_media_hdd **out_hdd);
void nxvm_machine_media_hdd_destroy(nxvm_machine_media_hdd **hdd);
void nxvm_machine_media_hdd_reset(nxvm_machine_media_hdd *hdd);
lib_status nxvm_machine_media_hdd_create(nxvm_machine_media_hdd *hdd, lib_u16 cylinders);
lib_status nxvm_machine_media_hdd_replace_bytes(nxvm_machine_media_hdd *hdd, const void *bytes,
    lib_size raw_byte_count);
lib_status nxvm_machine_media_hdd_insert(nxvm_machine_media_hdd *hdd, const char *file_name,
    lib_storage_medium_mode mode);
lib_status nxvm_machine_media_hdd_set_geometry(nxvm_machine_media_hdd *hdd, lib_u32 cylinders,
    lib_u16 heads, lib_u16 sectors_per_track);
lib_status nxvm_machine_media_hdd_remove(nxvm_machine_media_hdd *hdd);
const nxvm_hardware_board_base_media_provider *nxvm_machine_media_hdd_media_provider(void);

#ifdef __cplusplus
}
#endif

#endif
