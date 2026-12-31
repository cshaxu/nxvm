#include "exe-nxvm/config_interface.h"
#include "lib/base/process_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/text_interface.h"
#undef NDEBUG
#include "lib/types/test_interface.h"

#ifdef _WIN32
#define EXE_NXVM_TEST_SUFFIX ".dll"
#define EXE_NXVM_TEST_BACKEND "custom.DLL"
#define EXE_NXVM_TEST_FOREIGN "custom.so"
#else
#define EXE_NXVM_TEST_SUFFIX ".so"
#define EXE_NXVM_TEST_BACKEND "custom.so"
#define EXE_NXVM_TEST_FOREIGN "custom.dll"
#endif

static const char *exe_nxvm_test_directory;
static const char *exe_nxvm_test_path;
static const char *exe_nxvm_test_document;
static lib_size exe_nxvm_test_queries;
static char exe_nxvm_test_diagnostic[128];

int __wrap_fprintf(lib_c_file *file, const char *format, ...)
{
    lib_c_va_list arguments;
    lib_test_assert(file == lib_c_stderr);
    lib_c_va_start(arguments, format);
    int length = lib_c_vsnprintf(exe_nxvm_test_diagnostic, sizeof(exe_nxvm_test_diagnostic), format, arguments);
    lib_c_va_end(arguments);
    return length;
}

lib_status lib_base_process_executable_directory(char *output, lib_size capacity)
{
    ++exe_nxvm_test_queries;
    if (!exe_nxvm_test_directory) return LIB_STATUS_IO_ERROR;
    lib_size size = lib_text_length(exe_nxvm_test_directory) + 1u;
    lib_test_assert(size <= capacity);
    lib_memory_copy(output, exe_nxvm_test_directory, size);
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_read_text(const char *path, lib_size maximum, char **out)
{
    lib_test_assert(!lib_text_compare(path, exe_nxvm_test_path));
    if (!exe_nxvm_test_document) {
        *out = LIB_NULL;
        return LIB_STATUS_IO_ERROR;
    }
    lib_size bytes = lib_text_length(exe_nxvm_test_document);
    lib_test_assert(bytes <= maximum);
    *out = lib_allocate(bytes + 1u);
    lib_test_assert(*out);
    lib_memory_copy(*out, exe_nxvm_test_document, bytes + 1u);
    return LIB_STATUS_OK;
}

static void exe_nxvm_test_valid(void)
{
    static const struct {
        const char *directory;
        const char *path;
    } roots[] = {
        {"C:\\", "C:\\nxvm.ini"}, {"/", "/nxvm.ini"},
        {"\\\\server\\share\\", "\\\\server\\share\\nxvm.ini"},
        {"C:\\apps", "C:\\apps\\nxvm.ini"}
    };
    exe_nxvm_config config;
    char *argv[] = {"host", "opaque"};
    exe_nxvm_test_document =
        "\xef\xbb\xbf; comment\r\n[empty]\n[common]\nbackend = \"" EXE_NXVM_TEST_BACKEND "\"\n"
        "console_control=0\ninitial_full_screen=1\n"
        "[extension]\nbackend=\"custom # data\"\n[other]\nbackend=\n";
    for (lib_size i = 0; i < sizeof(roots) / sizeof(roots[0]); ++i) {
        exe_nxvm_test_directory = roots[i].directory;
        exe_nxvm_test_path = roots[i].path;
        lib_test_assert(exe_nxvm_config_load(&config, 2, argv) == LIB_STATUS_OK);
        const nxvm_backend_request *request = &config.request;
        lib_test_assert(exe_nxvm_test_queries == i + 1u);
        lib_test_assert(!lib_text_compare(config.ini_path, roots[i].path));
        lib_size prefix = lib_text_length(roots[i].path) - (sizeof("nxvm.ini") - 1u);
        lib_test_assert(lib_text_length(request->directory) == prefix &&
            !lib_text_compare_n(request->directory, roots[i].path, prefix));
        lib_test_assert(request->argc == 2 && request->argv == argv);
        lib_test_assert(!lib_text_compare(config.backend, EXE_NXVM_TEST_BACKEND));
        lib_test_assert(config.console_control == 0 &&
            config.initial_full_screen == 1);
        const nxvm_backend_pair *pairs = request->pairs;
        for (lib_size j = 0; j < request->count; ++j)
            lib_test_assert(lib_text_compare(pairs[j].section, "common") != 0);
        lib_test_assert(request->count == 5u && !lib_text_compare(pairs[0].section, "empty"));
        lib_test_assert(!pairs[0].key && !pairs[0].value && !pairs[1].key && !pairs[3].key);
        lib_test_assert(!lib_text_compare(pairs[2].section, "extension") &&
            !lib_text_compare(pairs[2].key, "backend") &&
            !lib_text_compare(pairs[2].value, "custom # data") &&
            !lib_text_compare(pairs[4].section, "other") && !pairs[4].value[0]);
        lib_release(config.document);
    }
    exe_nxvm_test_document = "[common]\nbackend=unlisted" EXE_NXVM_TEST_SUFFIX;
    lib_test_assert(exe_nxvm_config_load(&config, 1, argv) == LIB_STATUS_OK);
    lib_test_assert(!config.request.count && config.console_control == -1 &&
        config.initial_full_screen == -1);
    lib_release(config.document);
}

static void exe_nxvm_test_invalid(void)
{
    static const char *const invalid[] = {
        "[common]\nbackend=" EXE_NXVM_TEST_FOREIGN,
        "", "backend=x" EXE_NXVM_TEST_SUFFIX, "[common]\n", "[common]\nbackend=x", "[common]\nbackend=" EXE_NXVM_TEST_SUFFIX,
        "[common]\nbackend=../x" EXE_NXVM_TEST_SUFFIX, "[common]\nbackend=dir\\x" EXE_NXVM_TEST_SUFFIX, "[common]\nbackend=C:x" EXE_NXVM_TEST_SUFFIX,
        "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\n[common]", "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\nbackend=x" EXE_NXVM_TEST_SUFFIX,
        "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\nengine=auto", "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\ndisplay=console",
        "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\nconsole_control=0\nconsole_control=1",
        "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\nconsole_control=yes",
        "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\ninitial_full_screen=2",
        "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\n[extension]\n[a]\n[extension]",
        "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\n[a]\nk=1\nk=2", "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\n[broken",
        "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\n[a]\nk=\xff"
    };
    exe_nxvm_config config;
    char *argv[] = {"host"};
    exe_nxvm_test_directory = "C:\\apps";
    exe_nxvm_test_path = "C:\\apps\\nxvm.ini";
    for (lib_size i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        exe_nxvm_test_document = invalid[i];
        lib_test_assert(exe_nxvm_config_load(&config, 1, argv) == LIB_STATUS_INVALID_ARGUMENT);
        lib_release(config.document);
    }
    static const struct {
        const char *document;
        const char *diagnostic;
    } cases[] = {
        {"[common]\nbackend=extension" EXE_NXVM_TEST_SUFFIX "\ndisplay=window\n", "nxvm.ini: [common] display=window: unknown option\n"},
        {"[common]\nbackend=extension" EXE_NXVM_TEST_SUFFIX "\n[extension]\n[common]\n", "nxvm.ini: [common] : duplicate section\n"},
        {"[common]\nbackend=a" EXE_NXVM_TEST_SUFFIX "\nbackend=b" EXE_NXVM_TEST_SUFFIX "\n", "nxvm.ini: [common] backend=b" EXE_NXVM_TEST_SUFFIX ": duplicate option\n"},
        {"[common]\nunknown=7\n", "nxvm.ini: [common] unknown=7: unknown option\n"}
    };
    for (lib_size i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        exe_nxvm_test_document = cases[i].document;
        exe_nxvm_test_diagnostic[0] = 0;
        lib_test_assert(exe_nxvm_config_load(&config, 1, argv) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(!lib_text_compare(exe_nxvm_test_diagnostic, cases[i].diagnostic));
        lib_release(config.document);
    }
    const char *const values[] = {"0", "1", "true", "false", "TRUE", "FALSE", "2", "-1", "01", "", "yes", "on"};
    for (lib_size i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        char text[96];
        (void)lib_c_snprintf(text, sizeof(text), "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\nconsole_control=%s\n", values[i]);
        exe_nxvm_test_document = text;
        lib_test_assert(exe_nxvm_config_load(&config, 1, argv) ==
            (i < 2 ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT));
        if (i < 2) lib_test_assert(config.console_control == (lib_i32)i);
        lib_release(config.document);
    }
    char entries[64u + EXE_NXVM_PAIR_CAPACITY * 16u] = "[common]\nbackend=x" EXE_NXVM_TEST_SUFFIX "\n[extension]\n";
    lib_size used = lib_text_length(entries);
    exe_nxvm_test_document = entries;
    /* The section header occupies the first backend pair. */
    for (lib_u32 i = 1; i <= EXE_NXVM_PAIR_CAPACITY; ++i) {
        used += (lib_size)lib_c_snprintf(entries + used, sizeof(entries) - used, "k%u=x\n", i);
        if (i + 1u < EXE_NXVM_PAIR_CAPACITY) continue;
        lib_test_assert(exe_nxvm_config_load(&config, 1, argv) ==
            (i < EXE_NXVM_PAIR_CAPACITY ? LIB_STATUS_OK : LIB_STATUS_LIMIT_EXCEEDED));
        lib_test_assert(config.request.count == EXE_NXVM_PAIR_CAPACITY);
        lib_release(config.document);
    }
    exe_nxvm_test_document = LIB_NULL;
    lib_test_assert(exe_nxvm_config_load(&config, 1, argv) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!config.document);
    exe_nxvm_test_directory = LIB_NULL;
    lib_test_assert(exe_nxvm_config_load(&config, 1, argv) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!config.document);
}

int main(void)
{
    exe_nxvm_test_valid();
    exe_nxvm_test_invalid();
    return 0;
}
