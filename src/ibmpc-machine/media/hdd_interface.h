/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_MACHINE_MEDIA_HDD_INTERFACE_H
#define IBMPC_MACHINE_MEDIA_HDD_INTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/board-base/media_interface.h"
#include "lib/storage/medium_interface.h"

typedef struct ibmpc_machine_media_hdd ibmpc_machine_media_hdd;

lib_size ibmpc_machine_media_hdd_image_size(const ibmpc_machine_media_hdd *hdd);
lib_size ibmpc_machine_media_hdd_raw_byte_count(const ibmpc_machine_media_hdd *hdd);
lib_u32 ibmpc_machine_media_hdd_cylinders(const ibmpc_machine_media_hdd *hdd);
lib_bool ibmpc_machine_media_hdd_has_media(const ibmpc_machine_media_hdd *hdd);
/* Same ownership, failure and serialization contract as the FDD object. */
lib_status ibmpc_machine_media_hdd_allocate(ibmpc_machine_media_hdd **out_hdd);
void ibmpc_machine_media_hdd_destroy(ibmpc_machine_media_hdd **hdd);
void ibmpc_machine_media_hdd_reset(ibmpc_machine_media_hdd *hdd);
lib_status ibmpc_machine_media_hdd_create(ibmpc_machine_media_hdd *hdd, lib_u16 cylinders);
lib_status ibmpc_machine_media_hdd_replace_bytes(ibmpc_machine_media_hdd *hdd, const void *bytes,
    lib_size raw_byte_count);
lib_status ibmpc_machine_media_hdd_insert(ibmpc_machine_media_hdd *hdd, const char *file_name,
    lib_storage_medium_mode mode);
lib_status ibmpc_machine_media_hdd_set_geometry(ibmpc_machine_media_hdd *hdd, lib_u32 cylinders,
    lib_u16 heads, lib_u16 sectors_per_track);
lib_status ibmpc_machine_media_hdd_remove(ibmpc_machine_media_hdd *hdd);
const ibmpc_hardware_board_base_media_provider *ibmpc_machine_media_hdd_media_provider(void);

#ifdef __cplusplus
}
#endif

#endif
