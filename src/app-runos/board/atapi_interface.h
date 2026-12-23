#ifndef RUNOS_ATAPI_INTERFACE_H
#define RUNOS_ATAPI_INTERFACE_H

#include "../storage/optical_interface.h"
#include "pci_interface.h"

/* One packet transaction on the secondary channel. The selected unit
 * owns its signature, sense data and removal policy across selections. */
typedef struct runos_cd_unit {
    lib_u8 error, reason, sector, status;
    lib_u16 count;
    lib_u8 key, asc;
    lib_bool locked, unloaded;
} runos_cd_unit;

typedef struct runos_atapi {
    runos_optical drives[2];
    lib_size units;
    x86_nxvm_board_pic_irq_source *irq;
    runos_cd_unit unit[2];
    lib_u8 control, select, features;
    lib_bool pending, packet, dma;
    lib_u8 cdb[12];
    lib_u32 cursor, end, length, limit;
    lib_u8 data[1024u * 1024u];
} runos_atapi;

void runos_atapi_reset(runos_atapi *cd);
lib_status runos_atapi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value);
lib_status runos_atapi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value);
void runos_atapi_complete(runos_atapi *cd, lib_bool success);

#endif
