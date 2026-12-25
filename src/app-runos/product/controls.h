#ifndef APP_RUNOS_PRODUCT_CONTROLS_H
#define APP_RUNOS_PRODUCT_CONTROLS_H

#include "emulator/product/composition_interface.h"

extern const struct app_runos_product_identity {
    const char *banner;
    const char *build_timestamp;
} app_runos_product_info;

lib_status app_runos_product_configure(void *context, emulator_machine *machine,
    emulator_session_options *out);

#endif
