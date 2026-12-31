#include "exe-nxvm/config_interface.h"
#include "exe-nxvm/product_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/os_text_interface.h"

#define EXE_NXVM_WIDE_PATH_CAPACITY 32768

/* Pin the selected file during loading. The installed directory is trusted,
 * but neither a reparse point nor loader redirection may select another DLL. */
static HMODULE exe_nxvm_module(const char *directory, const char *name)
{
    WCHAR path[EXE_NXVM_WIDE_PATH_CAPACITY], actual[EXE_NXVM_WIDE_PATH_CAPACITY];
    const int prefix = lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, directory, -1, path, EXE_NXVM_WIDE_PATH_CAPACITY);
    if (!prefix || !lib_win32_multi_byte_to_wide_char(LIB_WIN32_CP_UTF8,
        LIB_WIN32_MB_ERR_INVALID_CHARS, name, -1, path + prefix - 1,
        EXE_NXVM_WIDE_PATH_CAPACITY - prefix + 1)) return LIB_NULL;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, LIB_NULL,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, LIB_NULL);
    if (file == INVALID_HANDLE_VALUE) return LIB_NULL;
    HMODULE module = LIB_NULL;
    BY_HANDLE_FILE_INFORMATION info;
    if (GetFileInformationByHandle(file, &info)) {
        if (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
            SetLastError(ERROR_ACCESS_DENIED);
        else
            /* The Windows image loader rejects a foreign machine type. */
            module = LoadLibraryExW(path, LIB_NULL,
                LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    }
    const DWORD error = GetLastError();
    CloseHandle(file);
    if (!module) {
        SetLastError(error);
        return LIB_NULL;
    }
    const DWORD length = GetModuleFileNameW(module, actual, EXE_NXVM_WIDE_PATH_CAPACITY);
    if (!length || length >= EXE_NXVM_WIDE_PATH_CAPACITY) return LIB_NULL;
    const lib_i32 comparison = CompareStringOrdinal(path, -1, actual, -1, TRUE);
    if (comparison == CSTR_EQUAL) return module;
    if (comparison) SetLastError(ERROR_ACCESS_DENIED);
    return LIB_NULL;
}

static lib_i32 exe_nxvm_launch(exe_nxvm_config *config)
{
    HMODULE module = exe_nxvm_module(config->directory, config->backend);
    if (!module) {
        const DWORD error = GetLastError();
        lib_c_fprintf(lib_c_stderr, "nxvm: cannot load [common] backend=%s (Win32 %lu, %u-bit host, %s).\n",
            config->backend, (unsigned long)error, (unsigned)(8u * sizeof(void *)),
            __DATE__ " " __TIME__);
        if (error == ERROR_BAD_EXE_FORMAT)
            lib_c_fprintf(lib_c_stderr, "Invalid image or bitness mismatch. Match the DLL to the EXE width.\n");
        return 3;
    }
    FARPROC entry = GetProcAddress(module, "nxvm_backend_query");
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
    return result;
}
