/*
 * Author:     Xu Ha
 * Email:      cshaxu@gmail.com
 * Repository: https://github.com/cshaxu/nxvm
 * Start:      01/25/2012
 */
#include "nxvm_pc_backend_interface.h"
#include "app-nxvm/product_binding_interface.h"

#define APP_NXVM_PRODUCT_NAME "Neko's x86 Virtual Machine"

static lib_i32 app_nxvm_launch(const nxvm_backend_request *request)
{
    return nxvm_pc_backend_run(APP_NXVM_PRODUCT_NAME, request,
        __DATE__ " " __TIME__, &vm_app_machine);
}

NXVM_BACKEND_DEFINE("nxvm", app_nxvm_launch)
