#ifndef NXVM_PRODUCT_COMPOSITION_STARTUP_INTERFACE_H
#define NXVM_PRODUCT_COMPOSITION_STARTUP_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "nxvm-product/composition/factory_interface.h"


/* Compose the caller-selected configuration name beside its executable. */
lib_status nxvm_product_composition_ini_executable_path(const char *name, lib_u8 *path,
    lib_size capacity);

lib_i32 nxvm_product_composition_run(const char *name, const nxvm_product_composition_request *request,
    const char *build_timestamp, const nxvm_product_composition_machine_binding *binding);

#endif
