#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "lib/base/process_interface.h"
#include "lib/storage/file_interface.h"
#include "app-myraidenii/product/config_interface.h"

static const char *app_myraidenii_test_product_directory;
static lib_size app_myraidenii_test_product_directory_queries;
static const char *app_myraidenii_test_product_expected_path;
static lib_status app_myraidenii_test_product_read_status = LIB_STATUS_OK;
static lib_bool app_myraidenii_test_product_invalid_text = LIB_FALSE;

lib_status lib_base_process_executable_directory(char *output, lib_size capacity)
{
    lib_size length = lib_text_length(app_myraidenii_test_product_directory);

    ++app_myraidenii_test_product_directory_queries;
    lib_test_assert(length < capacity);
    lib_memory_copy(output, app_myraidenii_test_product_directory, length + 1u);
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_read_text(const char *path, lib_size maximum,
    char **out_bytes)
{
    static const char text[] =
        "program_even=even.bin\nprogram_odd=odd.bin\nsound_program=sound.bin\n"
        "characters=chars.bin\nbackground_1=bg1.bin\nbackground_2=bg2.bin\n"
        "sprites_1=spr1.bin\nsprites_2=spr2.bin\nsprites_3=spr3.bin\n"
        "sprites_4=spr4.bin\nsamples_1=pcm1.bin\nsamples_2=pcm2.bin\n";

    lib_test_assert(lib_text_compare(path, app_myraidenii_test_product_expected_path) == 0);
    if (app_myraidenii_test_product_read_status != LIB_STATUS_OK) {
        *out_bytes = LIB_NULL;
        return app_myraidenii_test_product_read_status;
    }
    lib_test_assert(maximum >= sizeof(text));
    *out_bytes = lib_allocate(sizeof(text));
    lib_test_assert(*out_bytes != LIB_NULL);
    lib_memory_copy(*out_bytes, text, sizeof(text));
    if (app_myraidenii_test_product_invalid_text) (*out_bytes)[1] = '\0';
    return LIB_STATUS_OK;
}

int main(void)
{
    char valid[] =
        "; selected external inputs\r\nprogram_even = \"even.bin\"\r\n"
        "program_odd=odd.bin\r\nsound_program=sound.bin\r\ncharacters=chars.bin\r\n"
        "background_1=bg1.bin\r\nbackground_2=bg2.bin\r\nsprites_1=spr1.bin\r\n"
        "sprites_2=spr2.bin\r\nsprites_3=spr3.bin\r\nsprites_4=spr4.bin\r\n"
        "samples_1=pcm1.bin\r\nsamples_2=pcm2.bin\r\ndisplay=console\r\n"
        "console_control=0\r\n";
    char missing_image[] =
        "program_even=even.bin\nprogram_odd=odd.bin\nsound_program=sound.bin\n"
        "characters=chars.bin\nbackground_1=bg1.bin\nbackground_2=bg2.bin\n"
        "sprites_1=spr1.bin\nsprites_2=spr2.bin\nsprites_3=spr3.bin\n"
        "sprites_4=spr4.bin\nsamples_1=pcm1.bin\n";
    char duplicate_image[] =
        "program_even=even.bin\nprogram_even=again.bin\n";
    char invalid_display[] = "display=raster\n";
    char duplicate_display[] = "display=window\ndisplay=console\n";
    app_myraidenii_product_config config;
    char *argv[] = {"myraidenii"};
    static const char *const directories[] = {"C:\\", "/", "\\\\server\\share\\", "C:\\apps"};
    static const char *const expected[] = {"C:\\myraidenii.ini", "/myraidenii.ini",
        "\\\\server\\share\\myraidenii.ini", "C:\\apps\\myraidenii.ini"};

    lib_test_assert(app_myraidenii_product_config_load_text(valid, &config));
    lib_test_assert(config.display == KVM_TYPES_SESSION_CONSOLE &&
        config.console_control == LIB_FALSE);
    lib_test_assert(lib_text_compare((const char *)config.image_paths[
        APP_MYRAIDENII_MACHINE_IMAGE_SPRITES_4], "spr4.bin") == 0);
    lib_test_assert(!app_myraidenii_product_config_load_text(missing_image,
        &config));
    lib_test_assert(!app_myraidenii_product_config_load_text(duplicate_image, &config));
    lib_test_assert(!app_myraidenii_product_config_load_text(invalid_display, &config));
    lib_test_assert(!app_myraidenii_product_config_load_text(duplicate_display, &config));
    for (lib_size index = 0u; index < sizeof(directories) / sizeof(directories[0]); ++index) {
        app_myraidenii_test_product_directory = directories[index];
        app_myraidenii_test_product_expected_path = expected[index];
        lib_test_assert(app_myraidenii_product_config_load(1, argv, &config) == LIB_STATUS_OK);
        lib_test_assert(app_myraidenii_test_product_directory_queries == index + 1u);
        lib_test_assert(lib_text_compare(config.ini_path, expected[index]) == 0);
    }
    app_myraidenii_test_product_read_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(app_myraidenii_product_config_load(1, argv, &config) == LIB_STATUS_IO_ERROR);
    app_myraidenii_test_product_read_status = LIB_STATUS_OK;
    app_myraidenii_test_product_invalid_text = LIB_TRUE;
    lib_test_assert(app_myraidenii_product_config_load(1, argv, &config) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(app_myraidenii_product_config_load(2, argv, &config) == LIB_STATUS_INVALID_ARGUMENT);
    return 0;
}
