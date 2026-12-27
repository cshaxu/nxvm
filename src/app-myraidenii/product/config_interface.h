#ifndef APP_MYRAIDENII_PRODUCT_CONFIG_INTERFACE_H
#define APP_MYRAIDENII_PRODUCT_CONFIG_INTERFACE_H

#include "emulator/session/presentation_interface.h"
#include "lib/types/scalar_interface.h"
#include "app-myraidenii/machine/configuration_interface.h"

typedef struct app_myraidenii_product_config {
    /* The adjacent INI file anchors all relative image paths. */
    char ini_path[APP_MYRAIDENII_MACHINE_IMAGE_PATH_CAPACITY];
    lib_u8 image_paths[APP_MYRAIDENII_MACHINE_IMAGE_COUNT][APP_MYRAIDENII_MACHINE_IMAGE_PATH_CAPACITY];
    kvm_types_session_selection display;
    lib_bool console_control;
} app_myraidenii_product_config;

/* Consumes a mutable NUL-terminated buffer in place. Parses MyRaidenII's fixed adjacent INI grammar. Every runtime image role is
 * required; file opening, relative-path resolution and content validation are
 * deliberately deferred to the composition transaction. */
lib_bool app_myraidenii_product_config_load_text(char *text,
    app_myraidenii_product_config *out_config);
lib_status app_myraidenii_product_config_load(lib_i32 argc, char **argv,
    app_myraidenii_product_config *out_config);

#endif
