#ifndef NXVM_PRODUCT_INI_INTERFACE_H
#define NXVM_PRODUCT_INI_INTERFACE_H
#include "lib/types/scalar_interface.h"

#include "nxvm-product/composition/request_interface.h"

/* Parse one code-owned document or load one App-selected INI. Paths are resolved
 * only against the INI directory; firmware is intentionally absent. */
lib_status nxvm_product_ini_parse(const lib_u8 *directory, const lib_u8 *name,
    lib_u8 *document, nxvm_product_request *out_request);
lib_status nxvm_product_ini_load(const lib_u8 *path, nxvm_product_request *out_request);

#endif
