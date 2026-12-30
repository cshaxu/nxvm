#include "product/composition.h"
#include "lib/types/file_interface.h"

static lib_i32 dll_nes_product_launch(const nxvm_backend_request *request)
{
    dll_nes_product_startup_config config;
    if (!dll_nes_product_config_parse(request, &config)) {
        lib_c_fprintf(lib_c_stderr, "NES: invalid arguments or [machine] rom in nxvm.ini.\n");
        return 2;
    }
    return dll_nes_product_composition_run(&config, request->product);
}

NXVM_BACKEND_DEFINE("Nintendo Entertainment System", dll_nes_product_launch)
