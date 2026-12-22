/* Copyright 2012-2014 Neko. */

#ifndef X86_NXVM_MACHINE_FDD_PRIVATE_H
#define X86_NXVM_MACHINE_FDD_PRIVATE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "x86-nxvm/board-base/media_interface.h"
#include "lib/storage/medium_interface.h"
#include "x86-nxvm/machine/media/fdd_interface.h"

typedef struct {
    lib_u16 ncyl;    /* configured number of cylinders */
    lib_u16 nhead;   /* configured number of heads */
    lib_u16 nsector; /* configured sectors per track */
    lib_u16 nbyte;   /* configured bytes per sector */
} t_fdd_data;

typedef struct {
    lib_bool flagReadOnly;  /* write protect status */
    lib_bool flagDiskExist; /* medium presence */

    lib_storage_medium *medium;      /* sole owner of file or overlay bytes */
    lib_u8 *address_marks; /* one Deleted-Data flag per logical sector */
    lib_u32 media_generation; /* advances on every insert/remove/create */
} t_fdd_connect;

struct t_fdd {
    x86_nxvm_board_media_geometry geometry;
    t_fdd_data data;
    t_fdd_connect connect;
};

lib_status x86_nxvm_machine_fdd_initialize_with_geometry(t_fdd *fdd,
    const x86_nxvm_board_media_geometry *geometry);
void x86_nxvm_machine_fdd_finalize(t_fdd *fdd);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
