/* Copyright 2012-2014 Neko. */

#ifndef NXVM_MACHINE_MEDIA_FDD_H
#define NXVM_MACHINE_MEDIA_FDD_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "nxvm-hardware/board-base/media_interface.h"
#include "lib/storage/medium_interface.h"
#include "nxvm-machine/media/fdd_interface.h"

typedef struct {
    lib_u16 ncyl;    /* configured number of cylinders */
    lib_u16 nhead;   /* configured number of heads */
    lib_u16 nsector; /* configured sectors per track */
    lib_u16 nbyte;   /* configured bytes per sector */
} nxvm_machine_media_fdd_data;

typedef struct {
    lib_bool flagReadOnly;  /* write protect status */
    lib_bool flagDiskExist; /* medium presence */

    lib_storage_medium *medium;      /* sole owner of file or overlay bytes */
    lib_u8 *address_marks; /* one Deleted-Data flag per logical sector */
    lib_u32 media_generation; /* advances on every insert/remove/create */
} nxvm_machine_media_fdd_connect;

struct nxvm_machine_media_fdd {
    nxvm_hardware_board_base_media_geometry geometry;
    nxvm_machine_media_fdd_data data;
    nxvm_machine_media_fdd_connect connect;
};

lib_status nxvm_machine_media_fdd_initialize_with_geometry(nxvm_machine_media_fdd *fdd,
    const nxvm_hardware_board_base_media_geometry *geometry);
void nxvm_machine_media_fdd_finalize(nxvm_machine_media_fdd *fdd);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
