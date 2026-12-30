#ifndef NXVM_PRODUCT_COMPOSITION_INI_INTERFACE_H
#define NXVM_PRODUCT_COMPOSITION_INI_INTERFACE_H
#include "lib/types/scalar_interface.h"

#include "nxvm-product/composition/request_interface.h"

/* Join a directory and a literal file name. Inputs are terminated, distinct
 * from the output. Insufficient space leaves the destination unchanged. */
lib_bool nxvm_product_composition_ini_join(lib_u8 *destination, lib_size capacity,
    const lib_u8 *directory, const lib_u8 *value);

typedef struct nxvm_product_composition_settings {
    const char *memory;
    const char *path[2u * NXVM_PRODUCT_COMPOSITION_REQUEST_MEDIA_SLOT_COUNT];
    const char *mode[2u * NXVM_PRODUCT_COMPOSITION_REQUEST_MEDIA_SLOT_COUNT];
} nxvm_product_composition_settings;

/* Values borrow the validated document until apply returns. */
lib_status nxvm_product_composition_ini_set(nxvm_product_composition_settings *settings,
    const char *key, const char *value);
lib_status nxvm_product_composition_ini_apply(const nxvm_product_composition_settings *settings,
    const char *name, const char *anchor, nxvm_product_composition_request *out_request);

#endif
