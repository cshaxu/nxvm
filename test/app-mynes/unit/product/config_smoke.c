#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "product/config.h"
#include "lib/base/process_interface.h"
#include "lib/storage/file_interface.h"

static const char *config_directory;
static const char *expected_config_path;

lib_status lib_base_process_executable_directory(char *output, lib_size capacity)
{
    lib_size length = lib_text_length(config_directory);
    lib_test_assert(length < capacity);
    lib_memory_copy(output, config_directory, length + 1u);
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_read_text(const char *path, lib_size limit,
    char **bytes)
{
    static const char config_text[] = "rom=fixture.nes\n";
    lib_test_assert(lib_text_compare(path, expected_config_path) == 0);
    lib_test_assert(limit >= sizeof(config_text));
    *bytes = lib_allocate(sizeof(config_text));
    lib_test_assert(*bytes != LIB_NULL);
    lib_memory_copy(*bytes, config_text, sizeof(config_text));
    return LIB_STATUS_OK;
}

int main(void)
{
    app_startup_config config;
    char valid[] = "; startup configuration\r\nrom = fixture.nes\r\ndisplay = console\r\nconsole_control = 0\r\n";
    char window[] = "rom = fixture.nes\ndisplay = window\nconsole_control = 1\n";
    char default_window[] = "rom = fixture.nes\n";
    char invalid_display[] = "display = raster\n";
    char retired_video[] = "video = window\n";
    char invalid_key[] = "set = anything\n";
    char invalid_console_control[] = "console_control = yes\n";
    char quoted_with_comment[] =
        "ordinary heading\nrom = \"fixture game.nes\" ; local path\n"
        "display = console # presentation\n";

    lib_test_assert(app_config_load_text(valid, &config));
    lib_test_assert(lib_text_compare((const char *)config.rom_path, "fixture.nes") == 0);
    lib_test_assert(config.display == KVM_TYPES_SESSION_CONSOLE && !config.console_control);
    lib_test_assert(app_config_load_text(window, &config));
    lib_test_assert(lib_text_compare((const char *)config.rom_path, "fixture.nes") == 0 &&
        config.display == KVM_TYPES_SESSION_WINDOW && config.console_control);
    lib_test_assert(app_config_load_text(default_window, &config));
    lib_test_assert(lib_text_compare((const char *)config.rom_path, "fixture.nes") == 0 &&
        config.display == KVM_TYPES_SESSION_WINDOW && config.console_control);
    lib_test_assert(!app_config_load_text(invalid_display, &config));
    lib_test_assert(!app_config_load_text(retired_video, &config));
    lib_test_assert(lib_text_compare((const char *)config.rom_path, "fixture.nes") == 0 &&
        config.display == KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(!app_config_load_text(invalid_key, &config));
    lib_test_assert(lib_text_compare((const char *)config.rom_path, "fixture.nes") == 0 &&
        config.display == KVM_TYPES_SESSION_WINDOW);
    lib_test_assert(!app_config_load_text(invalid_console_control,
        &config));
    lib_test_assert(app_config_load_text(quoted_with_comment,
        &config));
    lib_test_assert(lib_text_compare((const char *)config.rom_path, "fixture game.nes") == 0 &&
        config.display == KVM_TYPES_SESSION_CONSOLE);
    {
        static const char *const directories[] = {"C:\\", "/", "\\\\server\\share\\", "C:\\apps"};
        static const char *const expected[] = {"C:\\mynes.ini", "/mynes.ini",
            "\\\\server\\share\\mynes.ini", "C:\\apps\\mynes.ini"};
        char *argv[] = {"mynes"};
        for (lib_size index = 0u; index < sizeof(directories) / sizeof(directories[0]); ++index) {
            config_directory = directories[index];
            expected_config_path = expected[index];
            lib_test_assert(app_config_parse(1, argv, &config));
        }
    }
    return 0;
}
