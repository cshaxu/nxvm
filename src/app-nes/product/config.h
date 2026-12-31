#ifndef APP_NES_PRODUCT_CONFIG_H
#define APP_NES_PRODUCT_CONFIG_H

#include "exe-nxvm/nxvm_backend_interface.h"

#define APP_NES_PRODUCT_CONFIG_PATH_CAPACITY 1024u

typedef struct app_nes_product_startup_config {
    lib_u8 rom_path[APP_NES_PRODUCT_CONFIG_PATH_CAPACITY];
} app_nes_product_startup_config;

lib_bool app_nes_product_config_parse(const nxvm_backend_request *request,
    app_nes_product_startup_config *out_config);

#endif
