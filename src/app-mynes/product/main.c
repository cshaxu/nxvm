#include "product/composition.h"
#include "lib/types/file_interface.h"

static lib_i32 app_mynes_product_launch(const nxvm_backend_request *request)
{
    app_mynes_product_startup_config config;
    if (!app_mynes_product_config_parse(request, &config)) {
        lib_c_fprintf(lib_c_stderr, "MyNES: invalid arguments or [machine] rom in nxvm.ini.\n");
        return 2;
    }
    return app_mynes_product_composition_run(&config, __DATE__ " " __TIME__);
}

NXVM_BACKEND_DEFINE("mynes", app_mynes_product_launch)
