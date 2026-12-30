#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "product/config.h"

int main(void)
{
    static const char *const names[] = {
        "C:\\nxvm.ini", "/nxvm.ini", "\\\\server\\share\\nxvm.ini", "C:\\apps\\nxvm.ini"};
    static const char *const expected[] = {
        "C:\\fixture game.nes", "/fixture game.nes",
        "\\\\server\\share\\fixture game.nes", "C:\\apps\\fixture game.nes"};
    nxvm_backend_pair pairs[] = {
        {"nes", LIB_NULL, LIB_NULL},
        {"nes", "rom", "fixture game.nes"}};
    nxvm_backend_request request = {
        .argc = 1, .pairs = pairs, .count = 2,
        .display = -1, .console_control = -1, .initial_full_screen = -1};
    dll_nes_product_startup_config config;
    for (lib_size i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        request.ini_path = names[i];
        lib_test_assert(dll_nes_product_config_parse(&request, &config));
        lib_test_assert(!lib_text_compare((const char *)config.rom_path, expected[i]));
        lib_test_assert(config.display == KVM_TYPES_SESSION_WINDOW && config.console_control &&
            !config.initial_full_screen);
    }
    request.display = 0;
    request.console_control = 0;
    pairs[1].value = "D:\\game.nes";
    lib_test_assert(dll_nes_product_config_parse(&request, &config));
    lib_test_assert(!lib_text_compare((const char *)config.rom_path, "D:\\game.nes"));
    lib_test_assert(config.display == KVM_TYPES_SESSION_CONSOLE && !config.console_control);
    pairs[1].value = "D:game.nes";
    lib_test_assert(!dll_nes_product_config_parse(&request, &config));
    pairs[1].value = "d:";
    lib_test_assert(!dll_nes_product_config_parse(&request, &config));
    pairs[1].value = "";
    lib_test_assert(!dll_nes_product_config_parse(&request, &config));
    char oversized[DLL_NES_PRODUCT_CONFIG_PATH_CAPACITY + 1u] = {0};
    for (lib_size i = 0; i + 1u < sizeof(oversized); ++i) oversized[i] = 'a';
    pairs[1].value = oversized;
    lib_test_assert(!dll_nes_product_config_parse(&request, &config));
    oversized[sizeof(oversized) - 2u] = '\0';
    lib_test_assert(!dll_nes_product_config_parse(&request, &config));
    pairs[1].value = "window";
    const char *foreign[] = {"display", "console_control", "video", "set"};
    for (lib_size i = 0; i < sizeof(foreign) / sizeof(foreign[0]); ++i) {
        pairs[1].key = foreign[i];
        lib_test_assert(!dll_nes_product_config_parse(&request, &config));
        lib_test_assert(!lib_text_compare((const char *)config.rom_path, "D:\\game.nes"));
    }
    pairs[1].key = "rom";
    pairs[1].value = "D:\\game.nes";
    pairs[0] = (nxvm_backend_pair){"other", "ignored", "invalid"};
    lib_test_assert(dll_nes_product_config_parse(&request, &config));
    lib_test_assert(!lib_text_compare((const char *)config.rom_path, "D:\\game.nes"));
    request.count = 0;
    request.display = 1;
    request.console_control = 1;
    request.initial_full_screen = 1;
    lib_test_assert(dll_nes_product_config_parse(&request, &config));
    lib_test_assert(!config.rom_path[0] && config.display == KVM_TYPES_SESSION_WINDOW &&
        config.console_control && config.initial_full_screen);
    request.argc = 2;
    lib_test_assert(!dll_nes_product_config_parse(&request, &config));
    return 0;
}
