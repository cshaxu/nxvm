#include "dll-raidenii/product/composition_interface.h"
#include "dll-raidenii/product/config_interface.h"
#include "lib/types/file_interface.h"

static lib_i32 dll_raidenii_product_launch(const nxvm_backend_request *request)
{
    dll_raidenii_product_config config;
    if (!dll_raidenii_product_config_parse(request, &config)) {
        lib_c_fprintf(lib_c_stderr, "Raiden II: invalid arguments or [raidenii] image paths in nxvm.ini.\n");
        return 2;
    }
    return dll_raidenii_product_run(&config, request->product);
}

NXVM_BACKEND_DEFINE("Raiden II", dll_raidenii_product_launch)
