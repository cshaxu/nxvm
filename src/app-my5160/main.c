#include "nxvm-product/composition/startup_interface.h"
#include "app-my5160/product_binding_interface.h"

#define APP_MY5160_PRODUCT_NAME "My5160"

lib_i32 main(void)
{
    return nxvm_product_composition_run(APP_MY5160_PRODUCT_NAME, APP_MY5160_PRODUCT_INI_NAME,
        __DATE__ " " __TIME__, &vm_app_machine);
}
