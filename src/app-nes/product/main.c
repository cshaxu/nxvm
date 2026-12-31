#include "product/composition.h"
#include "lib/types/file_interface.h"

static lib_i32 app_nes_product_launch(const nxvm_backend_request *request)
{
    app_nes_product_startup_config config;
    if (!app_nes_product_config_parse(request, &config)) {
        lib_c_fprintf(lib_c_stderr, "NES: invalid arguments or [nes] rom in nxvm.ini.\n");
        return 2;
    }
    return app_nes_product_composition_run(&config, request->product);
}

NXVM_BACKEND_DEFINE("Nintendo Entertainment System", app_nes_product_launch)
