#ifndef NXVM_PRODUCT_COMPOSITION_STARTUP_INTERFACE_H
#define NXVM_PRODUCT_COMPOSITION_STARTUP_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "nxvm-product/composition/factory_interface.h"


/* Compose the caller-selected configuration name beside its executable. */
lib_status nxvm_product_composition_ini_executable_path(const char *name, lib_u8 *path,
    lib_size capacity);

/* NXVM-family loader passed into the shared Product entry. */
lib_status nxvm_product_composition_ini_load_request(const char *name,
    nxvm_product_composition_request *out_request);

/* NXVM-family startup owns its common INI grammar, opening identity and fixed
 * machine adapter; shared Product receives completed machine, presentation and
 * banner values. */
lib_i32 nxvm_product_composition_run(const char *name, const char *ini_name,
    const char *build_timestamp, const nxvm_product_composition_machine_binding *binding);

#endif
