/* Copyright 2012-2014 Neko. */

#ifndef IBMPC_MACHINE_MEDIA_HDD_H
#define IBMPC_MACHINE_MEDIA_HDD_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"

#include "ibmpc-hardware/board-base/media_interface.h"
#include "lib/storage/medium_interface.h"
#include "ibmpc-machine/media/hdd_interface.h"


typedef struct {
    lib_u32 ncyl;            /* compatibility CHS cylinders; LBA capacity is authoritative */
    lib_u16 nhead;   /* heads per cylinder */
    lib_u16 nsector; /* sectors per track */
    lib_u16 nbyte;   /* bytes per sector */
} ibmpc_machine_media_hdd_data;

typedef struct ibmpc_machine_media_hdd_ecc_record {
    lib_u64 sector;
    lib_u8 ecc[4];
    struct ibmpc_machine_media_hdd_ecc_record *next;
} ibmpc_machine_media_hdd_ecc_record;

typedef struct ibmpc_machine_media_hdd_track {
    ibmpc_hardware_board_base_media_track format;
    struct ibmpc_machine_media_hdd_track *next;
} ibmpc_machine_media_hdd_track;

typedef struct {
    lib_bool flagReadOnly;  /* write protect status */
    lib_bool flagDiskExist; /* medium presence */

    lib_storage_medium *medium;      /* sole owner of file or overlay bytes */
    ibmpc_machine_media_hdd_ecc_record *records; /* supplied ECC, installed-lease lifetime */
    ibmpc_machine_media_hdd_track *tracks; /* formatted IDs and bad flags, same lease */
    lib_size raw_byte_count; /* exact bytes read from the backing image */
    lib_size virtual_byte_count; /* guest-visible rounded sector capacity */
    lib_u32 media_generation; /* advances on create, insert, remove, format */
    lib_u32 geometry_cylinders;
    lib_u16 geometry_heads;
    lib_u16 geometry_sectors_per_track;
} ibmpc_machine_media_hdd_connect;

struct ibmpc_machine_media_hdd {
    ibmpc_machine_media_hdd_data data;
    ibmpc_machine_media_hdd_connect connect;
};

void ibmpc_machine_media_hdd_initialize(ibmpc_machine_media_hdd *hdd);
void ibmpc_machine_media_hdd_finalize(ibmpc_machine_media_hdd *hdd);

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
