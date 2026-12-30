#include "dll-pc110/product_binding_interface.h"
#include "dll-pc110/product_context.h"
#include "ibmpc-machine/backend/pc_interface.h"

static lib_i32 dll_pc110_launch(const nxvm_backend_request *request)
{
    dll_pc110_product_context context = {0};
    ibmpc_machine_backend_machine_binding binding = dll_pc110_machine;
    dll_pc110_product_cards_initialize(&context.cards);
    binding.context = &context;
    return ibmpc_machine_backend_pc_run(request, "pc110", &binding);
}

NXVM_BACKEND_DEFINE("IBM Palm Top PC 110", dll_pc110_launch)
