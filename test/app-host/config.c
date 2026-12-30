#include "app-host/config_interface.h"
#include "lib/base/process_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#undef NDEBUG
#include "lib/types/test_interface.h"

static const char *app_host_test_directory;
static const char *app_host_test_path;
static const char *app_host_test_document;
static lib_size app_host_test_queries;

lib_status lib_base_process_executable_directory(char *output, lib_size capacity)
{
    ++app_host_test_queries;
    if (!app_host_test_directory) return LIB_STATUS_IO_ERROR;
    lib_size size = lib_text_length(app_host_test_directory) + 1u;
    lib_test_assert(size <= capacity);
    lib_memory_copy(output, app_host_test_directory, size);
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_read_text(const char *path, lib_size maximum, char **out)
{
    lib_test_assert(!lib_text_compare(path, app_host_test_path));
    if (!app_host_test_document) {
        *out = LIB_NULL;
        return LIB_STATUS_IO_ERROR;
    }
    lib_size bytes = lib_text_length(app_host_test_document);
    lib_test_assert(bytes <= maximum);
    *out = lib_allocate(bytes + 1u);
    lib_test_assert(*out);
    lib_memory_copy(*out, app_host_test_document, bytes + 1u);
    return LIB_STATUS_OK;
}

static void app_host_test_valid(void)
{
    static const struct {
        const char *directory;
        const char *path;
    } roots[] = {
        {"C:\\", "C:\\nxvm.ini"}, {"/", "/nxvm.ini"},
        {"\\\\server\\share\\", "\\\\server\\share\\nxvm.ini"},
        {"C:\\apps", "C:\\apps\\nxvm.ini"}
    };
    app_host_config config;
    char *argv[] = {"host", "opaque"};
    app_host_test_document =
        "\xef\xbb\xbf; comment\r\n[empty]\n[vm]\nbackend = \"custom.DLL\"\n"
        "console_control=0\ndisplay=console\ninitial_full_screen=1\n"
        "[extension]\nbackend=\"custom # data\"\n[other]\nbackend=\n";
    for (lib_size i = 0; i < sizeof(roots) / sizeof(roots[0]); ++i) {
        app_host_test_directory = roots[i].directory;
        app_host_test_path = roots[i].path;
        lib_test_assert(app_host_config_load(&config, 2, argv) == LIB_STATUS_OK);
        const nxvm_backend_request *request = &config.request;
        lib_test_assert(app_host_test_queries == i + 1u);
        lib_test_assert(!lib_text_compare(request->ini_path, roots[i].path));
        lib_size prefix = lib_text_length(roots[i].path) - (sizeof("nxvm.ini") - 1u);
        lib_test_assert(lib_text_length(request->directory) == prefix &&
            !lib_text_compare_n(request->directory, roots[i].path, prefix));
        lib_test_assert(request->argc == 2 && request->argv == argv);
        lib_test_assert(!lib_text_compare(config.backend, "custom.DLL"));
        lib_test_assert(request->console_control == 0 && request->display == 0 &&
            request->initial_full_screen == 1);
        const nxvm_backend_pair *pairs = request->pairs;
        lib_test_assert(request->count == 5u && !lib_text_compare(pairs[0].section, "empty"));
        lib_test_assert(!pairs[0].key && !pairs[0].value && !pairs[1].key && !pairs[3].key);
        lib_test_assert(!lib_text_compare(pairs[2].section, "extension") &&
            !lib_text_compare(pairs[2].key, "backend") &&
            !lib_text_compare(pairs[2].value, "custom # data") &&
            !lib_text_compare(pairs[4].section, "other") && !pairs[4].value[0]);
        lib_release(config.document);
    }
    app_host_test_document = "[vm]\nbackend=unlisted.dll";
    lib_test_assert(app_host_config_load(&config, 1, argv) == LIB_STATUS_OK);
    lib_test_assert(!config.request.count && config.request.console_control == -1 &&
        config.request.display == -1 && config.request.initial_full_screen == -1);
    lib_release(config.document);
}

static void app_host_test_invalid(void)
{
    static const char *const invalid[] = {
        "", "backend=x.dll", "[vm]\n", "[vm]\nbackend=x", "[vm]\nbackend=.dll",
        "[vm]\nbackend=../x.dll", "[vm]\nbackend=dir\\x.dll", "[vm]\nbackend=C:x.dll",
        "[vm]\nbackend=x.dll\n[vm]", "[vm]\nbackend=x.dll\nbackend=x.dll",
        "[vm]\nbackend=x.dll\nengine=auto", "[vm]\nbackend=x.dll\ndisplay=raster",
        "[vm]\nbackend=x.dll\ndisplay=window\ndisplay=console",
        "[vm]\nbackend=x.dll\nconsole_control=yes",
        "[vm]\nbackend=x.dll\ninitial_full_screen=2",
        "[vm]\nbackend=x.dll\n[extension]\n[a]\n[extension]",
        "[vm]\nbackend=x.dll\n[a]\nk=1\nk=2", "[vm]\nbackend=x.dll\n[broken",
        "[vm]\nbackend=x.dll\n[a]\nk=\xff"
    };
    app_host_config config;
    char *argv[] = {"host"};
    app_host_test_directory = "C:\\apps";
    app_host_test_path = "C:\\apps\\nxvm.ini";
    for (lib_size i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        app_host_test_document = invalid[i];
        lib_test_assert(app_host_config_load(&config, 1, argv) == LIB_STATUS_INVALID_ARGUMENT);
        lib_release(config.document);
    }
    app_host_test_document = LIB_NULL;
    lib_test_assert(app_host_config_load(&config, 1, argv) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!config.document);
    app_host_test_directory = LIB_NULL;
    lib_test_assert(app_host_config_load(&config, 1, argv) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!config.document);
}

int main(void)
{
    app_host_test_valid();
    app_host_test_invalid();
    return 0;
}
