#include "app-mypc110/product_binding_interface.h"
#include "app-mypc110/product_context.h"
#include "nxvm-product/composition/startup_interface.h"

#define APP_PRODUCT_INI_NAME "mypc110.ini"

#ifndef MYPC110_PRODUCT_NAME
#error "MyPC110 build must select one fixed product name."
#endif

lib_i32 main(void)
{
    mypc110_product_context context = {0};
    nxvm_product_composition_machine_binding binding = vm_app_machine;
    mypc110_product_cards_initialize(&context.cards);
    binding.context = &context;
    return nxvm_product_composition_run(MYPC110_PRODUCT_NAME, APP_PRODUCT_INI_NAME,
        __DATE__ " " __TIME__, &binding);
}
