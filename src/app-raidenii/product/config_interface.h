#ifndef APP_RAIDENII_PRODUCT_CONFIG_INTERFACE_H
#define APP_RAIDENII_PRODUCT_CONFIG_INTERFACE_H

#include "exe-nxvm/nxvm_backend_interface.h"
#include "app-raidenii/machine/configuration_interface.h"

typedef struct app_raidenii_product_config {
    /* Borrowed from the host only until image construction completes. */
    const char *directory;
    const char *image_paths[APP_RAIDENII_MACHINE_IMAGE_COUNT];
} app_raidenii_product_config;

lib_bool app_raidenii_product_config_parse(const nxvm_backend_request *request,
    app_raidenii_product_config *out_config);

#endif
