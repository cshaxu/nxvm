#ifndef IBMPC_MACHINE_RUNTIME_INPUT_INTERFACE_H
#define IBMPC_MACHINE_RUNTIME_INPUT_INTERFACE_H

#include "ibmpc-machine/runtime/construction_interface.h"

typedef enum ibmpc_machine_runtime_floppy_format {
    IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_PROFILE_DEFAULT,
    IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_360K,
    IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_720K,
    IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1200K,
    IBMPC_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K
} ibmpc_machine_runtime_floppy_format;

#define IBMPC_MACHINE_RUNTIME_TEXT_GLYPH_ROW_PLANE_BYTES (2u * 1024u)
#define IBMPC_MACHINE_RUNTIME_TEXT_CHARACTER_GENERATOR_BYTES \
    (4u * IBMPC_MACHINE_RUNTIME_TEXT_GLYPH_ROW_PLANE_BYTES)

/* Construction values and runtime media requests contain no machine identity.
 * The composition root supplies one constructor; byte views are borrowed only
 * during preparation and copied by the selected Profile before publication. */
typedef struct ibmpc_machine_runtime_config {
    lib_size memory_bytes;
    const char *floppy_image[IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT];
    const char *fixed_disk_image[IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT];
    lib_storage_medium_mode floppy_mode[IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT];
    lib_storage_medium_mode fixed_disk_mode[IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT];
    lib_size bios_count;
    ibmpc_machine_runtime_floppy_format floppy_format;
    lib_i32 create_fdd;
    lib_u16 create_hdd_cylinders;
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
} ibmpc_machine_runtime_config;

typedef struct ibmpc_machine_runtime_asset_bytes {
    const lib_u8 *data;
    lib_size bytes;
} ibmpc_machine_runtime_asset_bytes;

typedef struct ibmpc_machine_runtime_assets {
    ibmpc_machine_runtime_asset_bytes bios[2];
    ibmpc_machine_runtime_asset_bytes video;
    ibmpc_machine_runtime_asset_bytes cmos_seed;
    ibmpc_machine_runtime_asset_bytes font;
} ibmpc_machine_runtime_assets;

#endif
