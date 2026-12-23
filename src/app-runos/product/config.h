#ifndef RUNOS_PRODUCT_CONFIG_H
#define RUNOS_PRODUCT_CONFIG_H

#include "lib/storage/medium_interface.h"

/* Startup only. Empty UTF-8 output on success selects diskless boot. */
lib_status runos_config_disk(char *path, lib_size capacity, lib_storage_medium_mode *mode, lib_bool *acpi,
    lib_bool *initial_full_screen);
lib_status runos_config_kit(lib_u8 **out);

#endif
