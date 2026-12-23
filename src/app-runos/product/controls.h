#ifndef RUNOS_PRODUCT_CONTROLS_H
#define RUNOS_PRODUCT_CONTROLS_H

#include "emulator/product/composition_interface.h"

extern const struct runos_product_identity {
    const char *banner;
    const char *build_timestamp;
} runos_identity;

lib_status runos_configure(void *context, emulator_machine *machine,
    emulator_session_options *out);

#endif
