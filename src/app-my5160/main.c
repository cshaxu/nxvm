#include "nxvm_pc_backend_interface.h"
#include "app-my5160/product_binding_interface.h"

#define APP_MY5160_PRODUCT_NAME "My5160"

static lib_i32 app_my5160_launch(const nxvm_backend_request *request)
{
    return nxvm_pc_backend_run(APP_MY5160_PRODUCT_NAME, request,
        __DATE__ " " __TIME__, &vm_app_machine);
}

NXVM_BACKEND_DEFINE("my5160", app_my5160_launch)
