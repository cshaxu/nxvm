#include "ibmpc-machine/backend/pc_interface.h"
#include "dll-5170/product_binding_interface.h"

static lib_i32 dll_5170_launch(const nxvm_backend_request *request)
{
    return ibmpc_machine_backend_pc_run(request, "5170", &vm_app_machine);
}

NXVM_BACKEND_DEFINE("IBM PC AT 5170", dll_5170_launch)
