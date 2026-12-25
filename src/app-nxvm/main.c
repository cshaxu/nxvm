/*
 * Author:     Xu Ha
 * Email:      cshaxu@gmail.com
 * Repository: https://github.com/cshaxu/nxvm
 * Start:      01/25/2012
 */
#include "nxvm-product/composition/startup_interface.h"
#include "app-nxvm/product_binding_interface.h"

#define APP_NXVM_PRODUCT_NAME "Neko's x86 Virtual Machine"

lib_i32 main(void)
{
    return nxvm_product_composition_run(APP_NXVM_PRODUCT_NAME, APP_NXVM_PRODUCT_INI_NAME,
        __DATE__ " " __TIME__, &vm_app_machine);
}
