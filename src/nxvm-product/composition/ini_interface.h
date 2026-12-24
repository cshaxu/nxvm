#ifndef NXVM_PRODUCT_COMPOSITION_INI_INTERFACE_H
#define NXVM_PRODUCT_COMPOSITION_INI_INTERFACE_H
#include "lib/types/scalar_interface.h"

#include "nxvm-product/composition/request_interface.h"

/* Join a directory and a literal file name. Inputs are terminated, distinct
 * from the output. Insufficient space leaves the destination unchanged. */
lib_bool nxvm_product_composition_ini_join(lib_u8 *destination, lib_size capacity,
    const lib_u8 *directory, const lib_u8 *value);

/* Parse one code-owned document or load one App-selected INI. Paths are resolved
 * only against the INI directory; firmware is intentionally absent. */
lib_status nxvm_product_composition_ini_parse(const lib_u8 *directory, const lib_u8 *name,
    lib_u8 *document, nxvm_product_composition_request *out_request);
lib_status nxvm_product_composition_ini_load(const lib_u8 *path, nxvm_product_composition_request *out_request);

#endif
