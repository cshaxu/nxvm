#ifndef RUNOS_STORAGE_VHD_H
#define RUNOS_STORAGE_VHD_H

#include "lib/storage/medium_interface.h"

#define RUNOS_VHD_SECTOR_BYTES 512u

typedef struct runos_vhd {
    lib_storage_medium *medium;
    lib_u32 sectors;
    /* Single read window owned by this lease, never a write buffer. */
    lib_u32 first, count;
    lib_u8 window[64][RUNOS_VHD_SECTOR_BYTES];
} runos_vhd;

/* Read-only geometry and boot signature probe before creating the Machine. */
lib_status runos_vhd_probe(const char *path, lib_u32 *sectors, lib_bool *signed_sector);

/* One serialized owner. Pass a zero-initialized or closed disk and a UTF-8
 * path. A failed open leaves no lease. Close consumes it even on error. */
lib_status runos_vhd_open(const char *path, lib_storage_medium_mode mode, runos_vhd *disk);
lib_status runos_vhd_close(runos_vhd *disk);

/* On an open disk, transfer one complete sector at a zero-based LBA.
 * Supply a 512-byte buffer. Direct writes flush. Overlay writes last until close. */
lib_status runos_vhd_read(runos_vhd *disk, lib_u32 lba, void *sector);
lib_status runos_vhd_write(runos_vhd *disk, lib_u32 lba, const void *sector);

#endif
