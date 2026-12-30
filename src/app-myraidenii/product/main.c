#include "app-myraidenii/product/composition_interface.h"
#include "app-myraidenii/product/config_interface.h"
#include "lib/types/file_interface.h"

static lib_i32 app_myraidenii_product_launch(const nxvm_backend_request *request)
{
    app_myraidenii_product_config config;
    if (!app_myraidenii_product_config_parse(request, &config)) {
        lib_c_fprintf(lib_c_stderr, "MyRaidenII: invalid arguments or [machine] image paths in nxvm.ini.\n");
        return 2;
    }
    return app_myraidenii_product_run(&config, __DATE__ " " __TIME__);
}

NXVM_BACKEND_DEFINE("myraidenii", app_myraidenii_product_launch)
