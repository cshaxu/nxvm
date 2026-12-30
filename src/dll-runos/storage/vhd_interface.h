#ifndef DLL_RUNOS_STORAGE_VHD_INTERFACE_H
#define DLL_RUNOS_STORAGE_VHD_INTERFACE_H

#include "lib/storage/medium_interface.h"

#define DLL_RUNOS_STORAGE_VHD_SECTOR_BYTES 512u

typedef struct dll_runos_storage_vhd {
    lib_storage_medium *medium;
    lib_u32 sectors;
    /* Single read window owned by this lease, never a write buffer. */
    lib_u32 first, count;
    lib_u8 window[64][DLL_RUNOS_STORAGE_VHD_SECTOR_BYTES];
} dll_runos_storage_vhd;

/* Read-only geometry and boot signature probe before creating the Machine. */
lib_status dll_runos_storage_vhd_probe(const char *path, lib_u32 *sectors);

/* One serialized owner. Pass a zero-initialized or closed disk and a UTF-8
 * path. A failed open leaves no lease. Close consumes it even on error. */
lib_status dll_runos_storage_vhd_open(const char *path, lib_storage_medium_mode mode, dll_runos_storage_vhd *disk);
lib_status dll_runos_storage_vhd_close(dll_runos_storage_vhd *disk);

/* On an open disk, transfer one complete sector at a zero-based LBA.
 * Supply a 512-byte buffer. Direct writes flush. Overlay writes last until close. */
lib_status dll_runos_storage_vhd_read(dll_runos_storage_vhd *disk, lib_u32 lba, void *sector);
lib_status dll_runos_storage_vhd_write(dll_runos_storage_vhd *disk, lib_u32 lba, const void *sector);

#endif
