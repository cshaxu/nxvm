#include "app-host/config_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/os_text_interface.h"

#define APP_HOST_WIDE_PATH_CAPACITY 32768

/* Pin the selected file during loading. The installed directory is trusted,
 * but neither a reparse point nor loader redirection may select another DLL. */
static HMODULE app_host_module(const char *directory, const char *name)
{
    WCHAR path[APP_HOST_WIDE_PATH_CAPACITY], actual[APP_HOST_WIDE_PATH_CAPACITY];
    const int prefix = lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, directory, -1, path, APP_HOST_WIDE_PATH_CAPACITY);
    if (!prefix || !lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, name, -1, path + prefix - 1,
        APP_HOST_WIDE_PATH_CAPACITY - prefix + 1)) return LIB_NULL;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, LIB_NULL,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, LIB_NULL);
    if (file == INVALID_HANDLE_VALUE) return LIB_NULL;
    HMODULE module = LIB_NULL;
    BY_HANDLE_FILE_INFORMATION info;
    if (GetFileInformationByHandle(file, &info) &&
        !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        /* The Windows image loader rejects a foreign machine type. */
        module = LoadLibraryExW(path, LIB_NULL,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    }
    CloseHandle(file);
    if (!module) return LIB_NULL;
    const DWORD length = GetModuleFileNameW(module, actual, APP_HOST_WIDE_PATH_CAPACITY);
    if (!length || length >= APP_HOST_WIDE_PATH_CAPACITY ||
        CompareStringOrdinal(path, -1, actual, -1, TRUE) != CSTR_EQUAL) return LIB_NULL;
    return module;
}

static lib_i32 app_host_launch(const app_host_config *config)
{
    HMODULE module = app_host_module(config->directory, config->backend);
    if (!module) {
        lib_c_fprintf(lib_c_stderr, "nxvm: cannot load %s (%s)\n",
            config->backend, __DATE__ " " __TIME__);
        return 3;
    }
    FARPROC entry = GetProcAddress(module, "nxvm_backend_query");
    nxvm_backend_query_fn query;
    lib_memory_copy(&query, &entry, sizeof(query));
    const nxvm_backend_descriptor *backend = query ? query() : LIB_NULL;
    if (!backend || backend->size != sizeof(*backend) || backend->abi != NXVM_BACKEND_ABI ||
        !backend->identity || !*backend->identity || !backend->launch) {
        lib_c_fprintf(lib_c_stderr, "nxvm: incompatible backend %s (%s)\n",
            config->backend, __DATE__ " " __TIME__);
        return 4;
    }
    /* The process owns the module reference until exit, even on a failed join. */
    return backend->launch(&config->request);
}

int main(int argc, char **argv)
{
    app_host_config config;
    lib_i32 result = 2;
    if (app_host_config_load(&config, argc, argv) == LIB_STATUS_OK)
        result = app_host_launch(&config);
    else lib_c_fprintf(lib_c_stderr, "nxvm: invalid or unreadable nxvm.ini\n");
    lib_release(config.document);
    return result;
}
