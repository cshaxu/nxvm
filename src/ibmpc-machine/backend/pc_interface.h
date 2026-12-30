#ifndef IBMPC_MACHINE_BACKEND_PC_INTERFACE_H
#define IBMPC_MACHINE_BACKEND_PC_INTERFACE_H

#include "ibmpc-machine/backend/startup_interface.h"
#include "ibmpc-machine/backend/ini_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"

static inline lib_i32 ibmpc_machine_backend_pc_run(const nxvm_backend_request *launch,
    const ibmpc_machine_backend_machine_binding *binding)
{
    ibmpc_machine_backend_settings settings = {0};
    ibmpc_machine_backend_request request;
    if (launch->argc != 1) return 2;
    for (lib_size i = 0; i < launch->count; ++i) {
        const nxvm_backend_pair *pair = &launch->pairs[i];
        if (lib_text_compare(pair->section, "machine") ||
            (pair->key && ibmpc_machine_backend_ini_set(&settings, pair->key, pair->value))) {
            lib_c_fprintf(lib_c_stderr, "%s: nxvm.ini [%s] %s%s%.256s is not supported.\n",
                launch->product->machine, pair->section, pair->key ? pair->key : "",
                pair->key ? "=" : "", pair->key ? pair->value : "");
            return 2;
        }
    }
    if (ibmpc_machine_backend_ini_apply(&settings, launch->ini_path, launch->ini_path,
            &request) != LIB_STATUS_OK) return 2;
    request.console_control = launch->console_control == 1;
    request.window = launch->display == 1;
    request.full_screen = launch->initial_full_screen == 1;
    return ibmpc_machine_backend_run(launch->product, &request, binding);
}

#endif
