#include "exe-nxvm/config_interface.h"
#include "exe-nxvm/product_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/base/process_interface.h"
#include "lib/console/console_interface.h"

static lib_i32 exe_nxvm_launch(exe_nxvm_config *config)
{
    char path[EXE_NXVM_PATH_CAPACITY];
    const lib_i32 length = lib_c_snprintf(path, sizeof(path), "%s%s",
        config->directory, config->backend);
    if (length < 0 || (lib_size)length >= sizeof(path)) {
        lib_c_fprintf(lib_c_stderr, "nxvm: backend path too long: %s\n", config->backend);
        return 3;
    }
    lib_base_process_entry entry;
    lib_u32 error;
    const lib_status status = lib_base_process_module(path, "nxvm_backend_query", &entry, &error);
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "nxvm: cannot load [common] backend=%s (error %u, %u-bit host, %s).\n",
            config->backend, (unsigned)error, (unsigned)(8u * sizeof(void *)),
            __DATE__ " " __TIME__);
        if (status == LIB_STATUS_UNSUPPORTED)
            lib_c_fprintf(lib_c_stderr, "Invalid image or bitness mismatch. Match the DLL to the EXE width.\n");
        return 3;
    }
    nxvm_backend_query_fn query;
    lib_memory_copy(&query, &entry, sizeof(query));
    const nxvm_backend_descriptor *backend = query ? query() : LIB_NULL;
    if (!backend || backend->size != sizeof(*backend) ||
        lib_memory_compare(backend->abi, NXVM_BACKEND_ABI, sizeof(NXVM_BACKEND_ABI)) ||
        !backend->build_timestamp || !*backend->build_timestamp ||
        !backend->identity || !*backend->identity || !backend->launch) {
        lib_c_fprintf(lib_c_stderr, "nxvm: incompatible backend %s (expected ABI %s, %s)\n",
            config->backend, NXVM_BACKEND_ABI, __DATE__ " " __TIME__);
        return 4;
    }
    /* The process owns the module reference until exit, even on a failed join. */
    const lib_i32 result = exe_nxvm_product_launch(backend, config, __DATE__ " " __TIME__);
    if (result)
        lib_c_fprintf(lib_c_stderr, "nxvm: %s returned exit code %d. Configuration: %s\n",
            config->backend, (int)result, config->ini_path);
    return result;
}

int main(int argc, char **argv)
{
    exe_nxvm_config config;
    lib_i32 result = 2;
    if (exe_nxvm_config_load(&config, argc, argv) == LIB_STATUS_OK)
        result = exe_nxvm_launch(&config);
    lib_release(config.document);
    if (result && lib_console_is_interactive_and_unshared()) {
        lib_c_fprintf(lib_c_stderr, "Press Enter to close.\n");
        lib_c_fflush(lib_c_stderr);
        lib_console_wait_line();
    }
    return result;
}
