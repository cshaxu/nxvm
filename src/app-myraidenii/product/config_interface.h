#ifndef APP_MYRAIDENII_PRODUCT_CONFIG_INTERFACE_H
#define APP_MYRAIDENII_PRODUCT_CONFIG_INTERFACE_H

#include "emulator/session/presentation_interface.h"
#include "nxvm_backend_interface.h"
#include "app-myraidenii/machine/configuration_interface.h"

typedef struct app_myraidenii_product_config {
    /* Borrowed from the host only until image construction completes. */
    const char *ini_path;
    const char *image_paths[APP_MYRAIDENII_MACHINE_IMAGE_COUNT];
    kvm_types_session_selection display;
    lib_bool console_control;
    lib_bool initial_full_screen;
} app_myraidenii_product_config;

lib_bool app_myraidenii_product_config_parse(const nxvm_backend_request *request,
    app_myraidenii_product_config *out_config);

#endif
