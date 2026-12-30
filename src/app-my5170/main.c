#include "nxvm_pc_backend_interface.h"
#include "app-my5170/product_binding_interface.h"

#define APP_MY5170_PRODUCT_NAME "My5170"

static lib_i32 app_my5170_launch(const nxvm_backend_request *request)
{
    return nxvm_pc_backend_run(APP_MY5170_PRODUCT_NAME, request,
        __DATE__ " " __TIME__, &vm_app_machine);
}

NXVM_BACKEND_DEFINE("my5170", app_my5170_launch)
