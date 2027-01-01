#include "exe-nxvm/config_interface.h"
#include "exe-nxvm/product_interface.h"
#include "lib/types/memory_interface.h"

int main(int argc, char **argv)
{
    const nxvm_backend_descriptor *backend = nxvm_backend_query();
    exe_nxvm_config config;
    lib_status status = exe_nxvm_config_load(&config, argc, argv);
    lib_i32 result = status == LIB_STATUS_OK ? exe_nxvm_product_launch(backend, &config, __DATE__ " " __TIME__) : 2;
    lib_release(config.document);
    return result;
}
