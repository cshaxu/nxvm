#ifndef RUNOS_PRODUCT_CONTROLS_H
#define RUNOS_PRODUCT_CONTROLS_H

#include "emulator/product/composition_interface.h"

extern const char runos_build_timestamp[];

lib_status runos_configure_control(void *context, emulator_machine *machine,
    emulator_session_options *out);
lib_status runos_configure_ui(void *context, emulator_ui_options *out);

#endif
