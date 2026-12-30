#ifndef EXE_NXVM_PRODUCT_INTERFACE_H
#define EXE_NXVM_PRODUCT_INTERFACE_H

#include "nxvm_backend_interface.h"

lib_i32 exe_nxvm_product_launch(const nxvm_backend_descriptor *backend,
    nxvm_backend_request *request, const char *build_timestamp);

#endif
