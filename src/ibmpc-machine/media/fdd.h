/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_MACHINE_MEDIA_FDD_H
#define IBMPC_MACHINE_MEDIA_FDD_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/board-base/media_interface.h"
#include "lib/storage/medium_interface.h"
#include "ibmpc-machine/media/fdd_interface.h"

typedef struct {
    lib_u16 ncyl;    /* configured number of cylinders */
    lib_u16 nhead;   /* configured number of heads */
    lib_u16 nsector; /* configured sectors per track */
    lib_u16 nbyte;   /* configured bytes per sector */
} ibmpc_machine_media_fdd_data;

typedef struct {
    lib_bool flagReadOnly;  /* write protect status */
    lib_bool flagDiskExist; /* medium presence */

    lib_storage_medium *medium;      /* sole owner of file or overlay bytes */
    lib_u8 *address_marks; /* one Deleted-Data flag per logical sector */
    lib_u32 media_generation; /* advances on every insert/remove/create */
} ibmpc_machine_media_fdd_connect;

struct ibmpc_machine_media_fdd {
    ibmpc_hardware_board_base_media_geometry geometry;
    ibmpc_machine_media_fdd_data data;
    ibmpc_machine_media_fdd_connect connect;
};

lib_status ibmpc_machine_media_fdd_initialize_with_geometry(ibmpc_machine_media_fdd *fdd,
    const ibmpc_hardware_board_base_media_geometry *geometry);
void ibmpc_machine_media_fdd_finalize(ibmpc_machine_media_fdd *fdd);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
