#ifndef RUNOS_PRODUCT_CONTROLS_H
#define RUNOS_PRODUCT_CONTROLS_H

#include "emulator/product/composition_interface.h"

extern const struct runos_product_identity {
    const char *banner;
    const char *build_timestamp;
} runos_identity;

lib_status runos_configure_control(void *context, emulator_machine *machine,
    emulator_session_options *out);
lib_status runos_configure_ui(void *context, emulator_presentation_options *out);

#endif
