#ifndef DLL_NES_PRODUCT_CONFIG_H
#define DLL_NES_PRODUCT_CONFIG_H

#include "nxvm_backend_interface.h"

#define DLL_NES_PRODUCT_CONFIG_PATH_CAPACITY 1024u

typedef struct dll_nes_product_startup_config {
    lib_u8 rom_path[DLL_NES_PRODUCT_CONFIG_PATH_CAPACITY];
    lib_bool console_control;
    lib_bool initial_full_screen;
} dll_nes_product_startup_config;

lib_bool dll_nes_product_config_parse(const nxvm_backend_request *request,
    dll_nes_product_startup_config *out_config);

#endif
