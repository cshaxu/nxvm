#include "nxvm-product/composition/startup_interface.h"
#include "app-my5170/product_binding_interface.h"

#define APP_MY5170_PRODUCT_NAME "My5170"

lib_i32 main(void)
{
    return nxvm_product_composition_run(APP_MY5170_PRODUCT_NAME, APP_MY5170_PRODUCT_INI_NAME,
        __DATE__ " " __TIME__, &vm_app_machine);
}
