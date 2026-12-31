/*
 * Author:     Xu Ha
 * Email:      cshaxu@gmail.com
 * Repository: https://github.com/cshaxu/nxvm
 * Start:      01/25/2012
 */
#include "ibmpc-machine/backend/pc_interface.h"
#include "app-default/product_binding_interface.h"

static lib_i32 app_default_launch(const nxvm_backend_request *request)
{
    return ibmpc_machine_backend_pc_run(request, "default", &vm_app_machine);
}

NXVM_BACKEND_DEFINE("Default", app_default_launch)
