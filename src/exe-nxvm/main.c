#include "exe-nxvm/config_interface.h"
#include "exe-nxvm/product_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/base/process_interface.h"
#ifdef _WIN32
#include "lib/types/os_text_interface.h"
#endif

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
    else lib_c_fprintf(lib_c_stderr, "nxvm: invalid or unreadable nxvm.ini\n");
    lib_release(config.document);
#ifdef _WIN32
    /* Keep a private console visible on failure without blocking pipes or shells. */
    if (result) {
        STARTUPINFOW startup = {0};
        GetStartupInfoW(&startup);
        DWORD pid, mode, count;
        HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
        if (!((startup.dwFlags & STARTF_USESHOWWINDOW) && startup.wShowWindow == SW_HIDE) &&
            GetConsoleProcessList(&pid, 1) == 1 && pid == GetCurrentProcessId() &&
            GetConsoleMode(input, &mode) && (mode & ENABLE_LINE_INPUT) &&
            GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode) &&
            GetConsoleMode(GetStdHandle(STD_ERROR_HANDLE), &mode)) {
            WCHAR line[2];
            lib_c_fprintf(lib_c_stderr, "Press Enter to close.\n");
            lib_c_fflush(lib_c_stderr);
            (void)ReadConsoleW(input, line, 2, &count, LIB_NULL);
        }
    }
#endif
    return result;
}
