#ifndef NXVM_MACHINE_RUNTIME_INPUT_INTERFACE_H
#define NXVM_MACHINE_RUNTIME_INPUT_INTERFACE_H

#include "nxvm-machine/runtime/construction_interface.h"

typedef enum nxvm_machine_runtime_floppy_format {
    NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_PROFILE_DEFAULT,
    NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_360K,
    NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_720K,
    NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_1200K,
    NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K
} nxvm_machine_runtime_floppy_format;

#define NXVM_MACHINE_RUNTIME_TEXT_GLYPH_ROW_PLANE_BYTES (2u * 1024u)
#define NXVM_MACHINE_RUNTIME_TEXT_CHARACTER_GENERATOR_BYTES \
    (4u * NXVM_MACHINE_RUNTIME_TEXT_GLYPH_ROW_PLANE_BYTES)

/* Construction values and runtime media requests contain no machine identity.
 * The composition root supplies one constructor; byte views are borrowed only
 * during preparation and copied by the selected Profile before publication. */
typedef struct nxvm_machine_runtime_config {
    lib_size memory_bytes;
    const char *floppy_image[NXVM_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT];
    const char *fixed_disk_image[NXVM_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT];
    lib_storage_medium_mode floppy_mode[NXVM_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT];
    lib_storage_medium_mode fixed_disk_mode[NXVM_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT];
    lib_size bios_count;
    nxvm_machine_runtime_floppy_format floppy_format;
    lib_i32 create_fdd;
    lib_u16 create_hdd_cylinders;
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
} nxvm_machine_runtime_config;

typedef struct nxvm_machine_runtime_asset_bytes {
    const lib_u8 *data;
    lib_size bytes;
} nxvm_machine_runtime_asset_bytes;

typedef struct nxvm_machine_runtime_assets {
    nxvm_machine_runtime_asset_bytes bios[2];
    nxvm_machine_runtime_asset_bytes video;
    nxvm_machine_runtime_asset_bytes cmos_seed;
    nxvm_machine_runtime_asset_bytes font;
} nxvm_machine_runtime_assets;

#endif
