#include "app-mypc110/product_binding_interface.h"
#include "app-mypc110/product_context.h"
#include "nxvm_pc_backend_interface.h"

#ifndef APP_MYPC110_PRODUCT_NAME
#error "MyPC110 build must select one fixed product name."
#endif

static lib_i32 app_mypc110_launch(const nxvm_backend_request *request)
{
    app_mypc110_product_context context = {0};
    nxvm_product_composition_machine_binding binding = app_mypc110_machine;
    app_mypc110_product_cards_initialize(&context.cards);
    binding.context = &context;
    return nxvm_pc_backend_run(APP_MYPC110_PRODUCT_NAME, request,
        __DATE__ " " __TIME__, &binding);
}

NXVM_BACKEND_DEFINE("mypc110", app_mypc110_launch)
