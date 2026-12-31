#include "app-raidenii/product/composition_interface.h"
#include "app-raidenii/product/config_interface.h"
#include "lib/types/file_interface.h"

static lib_i32 app_raidenii_product_launch(const nxvm_backend_request *request)
{
    app_raidenii_product_config config;
    if (!app_raidenii_product_config_parse(request, &config)) {
        lib_c_fprintf(lib_c_stderr, "Raiden II: invalid arguments or [raidenii] image paths in nxvm.ini.\n");
        return 2;
    }
    return app_raidenii_product_run(&config, request->product);
}

NXVM_BACKEND_DEFINE("Raiden II", app_raidenii_product_launch)
