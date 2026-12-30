#ifndef NXVM_PC_BACKEND_INTERFACE_H
#define NXVM_PC_BACKEND_INTERFACE_H

#include "nxvm_backend_interface.h"
#include "nxvm-product/composition/startup_interface.h"
#include "nxvm-product/composition/ini_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"

static inline lib_i32 nxvm_pc_backend_run(const char *name, const nxvm_backend_request *launch,
    const char *stamp, const nxvm_product_composition_machine_binding *binding)
{
    nxvm_product_composition_settings settings = {0};
    nxvm_product_composition_request request;
    if (launch->argc != 1) return 2;
    for (lib_size i = 0; i < launch->count; ++i) {
        const nxvm_backend_pair *pair = &launch->pairs[i];
        if (lib_text_compare(pair->section, "machine") ||
            (pair->key && nxvm_product_composition_ini_set(&settings, pair->key, pair->value))) {
            lib_c_fprintf(lib_c_stderr, "%s: nxvm.ini [%s] %s%s%.256s is not supported.\n",
                name, pair->section, pair->key ? pair->key : "",
                pair->key ? "=" : "", pair->key ? pair->value : "");
            return 2;
        }
    }
    if (nxvm_product_composition_ini_apply(&settings, launch->ini_path, launch->ini_path,
            &request) != LIB_STATUS_OK) return 2;
    request.console_control = launch->console_control == 1;
    request.window = launch->display == 1;
    request.full_screen = launch->initial_full_screen == 1;
    return nxvm_product_composition_run(name, &request, stamp, binding);
}

#endif
