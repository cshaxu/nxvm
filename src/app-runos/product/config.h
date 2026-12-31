#ifndef APP_RUNOS_PRODUCT_CONFIG_H
#define APP_RUNOS_PRODUCT_CONFIG_H

#include "exe-nxvm/nxvm_backend_interface.h"
#include "../board/boot_order_interface.h"
#include "../network/link_interface.h"
#include "lib/storage/medium_interface.h"

typedef struct app_runos_product_config {
    lib_u32 memory_mib, vram_mib;
    lib_storage_medium_mode mode;
    app_runos_board_boot_order order;
    app_runos_network_options network;
    lib_bool acpi;
    enum { APP_RUNOS_PRODUCT_SCSI_UNSET, APP_RUNOS_PRODUCT_SCSI_PCSCSI, APP_RUNOS_PRODUCT_SCSI_LSI } controller;
} app_runos_product_config;

/* Startup only. Empty UTF-8 output on success selects diskless boot. */
lib_status app_runos_product_config_disk(const nxvm_backend_request *request, char *path,
    lib_size capacity, app_runos_product_config *config);
lib_status app_runos_product_config_kit(lib_u8 **out);

#endif
