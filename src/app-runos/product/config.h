#ifndef RUNOS_PRODUCT_CONFIG_H
#define RUNOS_PRODUCT_CONFIG_H

#include "../board/boot_order_interface.h"
#include "lib/storage/medium_interface.h"

typedef struct runos_config {
    lib_storage_medium_mode mode;
    runos_boot_order order;
    lib_bool acpi, initial_full_screen;
    enum { RUNOS_SCSI_UNSET, RUNOS_SCSI_PCSCSI, RUNOS_SCSI_LSI } controller;
} runos_config;

/* Startup only. Empty UTF-8 output on success selects diskless boot. */
lib_status runos_config_disk(char *path, lib_size capacity, runos_config *config);
lib_status runos_config_kit(lib_u8 **out);

#endif
