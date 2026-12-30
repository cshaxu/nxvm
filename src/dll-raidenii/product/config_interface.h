#ifndef DLL_RAIDENII_PRODUCT_CONFIG_INTERFACE_H
#define DLL_RAIDENII_PRODUCT_CONFIG_INTERFACE_H

#include "emulator/session/presentation_interface.h"
#include "nxvm_backend_interface.h"
#include "dll-raidenii/machine/configuration_interface.h"

typedef struct dll_raidenii_product_config {
    /* Borrowed from the host only until image construction completes. */
    const char *ini_path;
    const char *image_paths[DLL_RAIDENII_MACHINE_IMAGE_COUNT];
    kvm_types_session_selection display;
    lib_bool console_control;
    lib_bool initial_full_screen;
} dll_raidenii_product_config;

lib_bool dll_raidenii_product_config_parse(const nxvm_backend_request *request,
    dll_raidenii_product_config *out_config);

#endif
