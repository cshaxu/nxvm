#ifndef APP_RUNOS_STORAGE_VHD_INTERFACE_H
#define APP_RUNOS_STORAGE_VHD_INTERFACE_H

#include "lib/storage/medium_interface.h"

#define APP_RUNOS_STORAGE_VHD_SECTOR_BYTES 512u

typedef struct app_runos_storage_vhd {
    lib_storage_medium *medium;
    lib_u32 sectors;
    lib_bool overlay;
    /* Single read window owned by this lease, never a write buffer. */
    lib_u32 first, count;
    lib_u8 window[64][APP_RUNOS_STORAGE_VHD_SECTOR_BYTES];
} app_runos_storage_vhd;

/* Read-only geometry and boot signature probe before creating the Machine. */
lib_status app_runos_storage_vhd_probe(const char *path, lib_u32 *sectors);

/* One serialized owner. Pass a zero-initialized or closed disk and a UTF-8
 * path. A failed open leaves no lease. Close consumes it even on error. */
lib_status app_runos_storage_vhd_open(const char *path, lib_storage_medium_mode mode, app_runos_storage_vhd *disk);
lib_status app_runos_storage_vhd_close(app_runos_storage_vhd *disk);

/* On an open disk, transfer one complete sector at a zero-based LBA.
 * Supply a 512-byte buffer. Direct writes flush. Overlay writes last until close. */
lib_status app_runos_storage_vhd_read(app_runos_storage_vhd *disk, lib_u32 lba, void *sector);
lib_status app_runos_storage_vhd_write(app_runos_storage_vhd *disk, lib_u32 lba, const void *sector);

/* Optional fixed-media DMA prefix, counted in whole sectors. One
 * synchronous lease. Untransferred records use the sector interface. */
lib_u32 app_runos_storage_vhd_transfer(void *context, lib_u64 lba, lib_u32 count, lib_u8 *data, lib_bool read);

#endif
