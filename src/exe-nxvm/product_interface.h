#ifndef EXE_NXVM_PRODUCT_INTERFACE_H
#define EXE_NXVM_PRODUCT_INTERFACE_H

#include "exe-nxvm/config_interface.h"

lib_i32 exe_nxvm_product_launch(const nxvm_backend_descriptor *backend,
    exe_nxvm_config *config, const char *build_timestamp);

#endif
