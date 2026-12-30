#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "app-myraidenii/product/config_interface.h"

int main(void)
{
    nxvm_backend_pair pairs[] = {
        {"machine", LIB_NULL, LIB_NULL},
        {"machine", "program_even", "even.bin"},
        {"machine", "program_odd", "odd.bin"},
        {"machine", "sound_program", "sound.bin"},
        {"machine", "characters", "chars.bin"},
        {"machine", "background_1", "bg1.bin"},
        {"machine", "background_2", "bg2.bin"},
        {"machine", "sprites_1", "spr1.bin"},
        {"machine", "sprites_2", "spr2.bin"},
        {"machine", "sprites_3", "spr3.bin"},
        {"machine", "sprites_4", "spr4.bin"},
        {"machine", "samples_1", "pcm1.bin"},
        {"machine", "samples_2", "pcm2.bin"}
    };
    nxvm_backend_request request = {
        .argc = 1, .pairs = pairs, .count = sizeof(pairs) / sizeof(pairs[0]),
        .display = -1, .console_control = -1, .initial_full_screen = -1};
    app_myraidenii_product_config config;
    static const char *const names[] = {"C:\\nxvm.ini", "/nxvm.ini",
        "\\\\server\\share\\nxvm.ini", "C:\\apps\\nxvm.ini"};
    for (lib_size i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        request.ini_path = names[i];
        lib_test_assert(app_myraidenii_product_config_parse(&request, &config));
        lib_test_assert(config.ini_path == names[i]);
        lib_test_assert(config.display == KVM_TYPES_SESSION_WINDOW &&
            config.console_control && !config.initial_full_screen);
        lib_test_assert(config.image_paths[APP_MYRAIDENII_MACHINE_IMAGE_SPRITES_4] == pairs[10].value);
    }
    request.display = 0;
    request.console_control = 0;
    request.initial_full_screen = 1;
    lib_test_assert(app_myraidenii_product_config_parse(&request, &config));
    lib_test_assert(config.display == KVM_TYPES_SESSION_CONSOLE &&
        !config.console_control && config.initial_full_screen);
    request.argc = 2;
    lib_test_assert(!app_myraidenii_product_config_parse(&request, &config));
    request.argc = 1;
    --request.count;
    lib_test_assert(!app_myraidenii_product_config_parse(&request, &config));
    ++request.count;
    pairs[0].section = "myraidenii.machine";
    lib_test_assert(!app_myraidenii_product_config_parse(&request, &config));
    pairs[0].section = "machine";
    pairs[1].key = "display";
    lib_test_assert(!app_myraidenii_product_config_parse(&request, &config));
    pairs[1].key = "program_even";
    pairs[1].value = "";
    lib_test_assert(!app_myraidenii_product_config_parse(&request, &config));
    lib_test_assert(!lib_text_compare(config.ini_path, "C:\\apps\\nxvm.ini"));
    return 0;
}
