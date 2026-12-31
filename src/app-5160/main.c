#include "ibmpc-machine/backend/pc_interface.h"
#include "app-5160/product_binding_interface.h"

static lib_i32 app_5160_launch(const nxvm_backend_request *request)
{
    return ibmpc_machine_backend_pc_run(request, "5160", &vm_app_machine);
}

NXVM_BACKEND_DEFINE("IBM PC XT 5160", app_5160_launch)
