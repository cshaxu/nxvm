#include "exe-nxvm/config_interface.h"
#include "exe-nxvm/product_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/machine_interface.h"

int main(int argc, char **argv)
{
    const nxvm_backend_descriptor *backend = nxvm_backend_query();
    /* The software provider must reject launch before any guest I/O. */
    if (!(x86_core_base_machine_execution_capabilities() & X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE))
        return backend->launch(&(nxvm_backend_request){.argc = argc, .argv = argv});
    exe_nxvm_config config;
    lib_status status = exe_nxvm_config_load(&config, argc, argv);
    lib_i32 result = status == LIB_STATUS_OK ? exe_nxvm_product_launch(backend, &config.request, __DATE__ " " __TIME__) : 2;
    lib_release(config.document);
    return result;
}
