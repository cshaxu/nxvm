#ifndef EMULATOR_PRODUCT_COMPOSITION_INTERFACE_H
#define EMULATOR_PRODUCT_COMPOSITION_INTERFACE_H
#include "lib/types/scalar_interface.h"


#include "emulator/session/session_interface.h"
#include "emulator/session/presentation_interface.h"
#include "emulator/product/machine_interface.h"

/* Product-specific code supplies concrete machine and command/UI policy. The
 * App provides its complete opening identity text; Emulator Product owns its
 * stable monitor formatting, including the build line. */
/* The product receives this opaque-machine borrow while emulator_product_run()
 * owns the composition. It must not retain or use it after that function
 * returns. */
typedef lib_status (*emulator_product_configure_control)(void *context,
    emulator_machine *machine, emulator_session_options *out_options);
typedef lib_status (*emulator_product_configure_ui)(void *context,
    emulator_presentation_options *out_options);

typedef struct emulator_product_definition {
    const char *banner;
    const char *build_timestamp;
    emulator_product_machine machine;
    void *context;
    emulator_product_configure_control configure_control;
    emulator_product_configure_ui configure_ui;
} emulator_product_definition;

lib_i32 emulator_product_run(const emulator_product_definition *definition);

#endif
