#include "app-utils/ini_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "app-myraidenii/product/config_interface.h"

#include "lib/base/process_interface.h"
#include "lib/storage/file_interface.h"

typedef struct myraidenii_product_image_key {
    const char *name;
    myraidenii_machine_image image;
} myraidenii_product_image_key;

static const myraidenii_product_image_key myraidenii_product_image_keys[] = {
    {"program_even", MYRAIDENII_MACHINE_IMAGE_PROGRAM_EVEN},
    {"program_odd", MYRAIDENII_MACHINE_IMAGE_PROGRAM_ODD},
    {"sound_program", MYRAIDENII_MACHINE_IMAGE_SOUND_PROGRAM},
    {"characters", MYRAIDENII_MACHINE_IMAGE_CHARACTERS},
    {"background_1", MYRAIDENII_MACHINE_IMAGE_BACKGROUND_1},
    {"background_2", MYRAIDENII_MACHINE_IMAGE_BACKGROUND_2},
    {"sprites_1", MYRAIDENII_MACHINE_IMAGE_SPRITES_1},
    {"sprites_2", MYRAIDENII_MACHINE_IMAGE_SPRITES_2},
    {"sprites_3", MYRAIDENII_MACHINE_IMAGE_SPRITES_3},
    {"sprites_4", MYRAIDENII_MACHINE_IMAGE_SPRITES_4},
    {"samples_1", MYRAIDENII_MACHINE_IMAGE_SAMPLES_1},
    {"samples_2", MYRAIDENII_MACHINE_IMAGE_SAMPLES_2}
};

static lib_bool myraidenii_product_config_image(const char *key,
    myraidenii_machine_image *out_image)
{
    for (lib_size index = 0u; index < sizeof(myraidenii_product_image_keys) /
            sizeof(myraidenii_product_image_keys[0]); ++index) {
        if (!lib_text_compare(key, myraidenii_product_image_keys[index].name)) {
            *out_image = myraidenii_product_image_keys[index].image;
            return LIB_TRUE;
        }
    }
    return LIB_FALSE;
}

static lib_bool myraidenii_product_config_complete(const myraidenii_product_config *config)
{
    for (lib_size image = 0u; image < MYRAIDENII_MACHINE_IMAGE_COUNT; ++image) {
        if (config->image_paths[image][0] == '\0') return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_bool myraidenii_product_config_load_text(char *text,
    myraidenii_product_config *out_config)
{
    const char *key, *value;
    lib_bool display_seen = LIB_FALSE;
    lib_bool console_control_seen = LIB_FALSE;
    myraidenii_product_config candidate = {
        .display = KVM_TYPES_SESSION_WINDOW,
        .console_control = LIB_TRUE};

    if (text == LIB_NULL || out_config == LIB_NULL) return LIB_FALSE;
    app_utils_ini_kind kind;
    while ((kind = app_utils_ini_next(&text, &key, &value)) != APP_UTILS_INI_END) {
        myraidenii_machine_image image;
        if (kind != APP_UTILS_INI_PAIR) return LIB_FALSE;
        if (myraidenii_product_config_image(key, &image)) {
            lib_size length = lib_text_length(value);
            if (candidate.image_paths[image][0] || !length ||
                length >= sizeof(candidate.image_paths[image])) return LIB_FALSE;
            lib_memory_copy(candidate.image_paths[image], value, length + 1u);
        } else if (!lib_text_compare(key, "display")) {
            if (display_seen) return LIB_FALSE;
            if (!lib_text_compare(value, "window"))
                candidate.display = KVM_TYPES_SESSION_WINDOW;
            else if (!lib_text_compare(value, "console"))
                candidate.display = KVM_TYPES_SESSION_CONSOLE;
            else return LIB_FALSE;
            display_seen = LIB_TRUE;
        } else if (!lib_text_compare(key, "console_control")) {
            if (console_control_seen) return LIB_FALSE;
            if (!lib_text_compare(value, "0"))
                candidate.console_control = LIB_FALSE;
            else if (!lib_text_compare(value, "1"))
                candidate.console_control = LIB_TRUE;
            else return LIB_FALSE;
            console_control_seen = LIB_TRUE;
        } else return LIB_FALSE;
    }
    if (!myraidenii_product_config_complete(&candidate)) return LIB_FALSE;
    *out_config = candidate;
    return LIB_TRUE;
}

lib_status myraidenii_product_config_load(lib_i32 argc, char **argv,
    myraidenii_product_config *out_config)
{
    lib_u8 directory[MYRAIDENII_PRODUCT_PATH_CAPACITY];
    lib_u8 path[MYRAIDENII_PRODUCT_PATH_CAPACITY];
    char *bytes;
    lib_status status;
    lib_bool result;

    if (out_config == LIB_NULL || argc != 1 || argv == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_base_process_executable_directory((char *)directory, sizeof(directory));
    if (status != LIB_STATUS_OK) return status;
    status = lib_base_process_adjacent((char *)path, sizeof(path), "myraidenii.ini");
    if (status != LIB_STATUS_OK) return status;
    status = lib_storage_file_read_text((const char *)path, 24u * 1024u, &bytes);
    if (status != LIB_STATUS_OK) return status;
    result = myraidenii_product_config_load_text(bytes, out_config);
    lib_release(bytes);
    if (result != LIB_FALSE)
        lib_memory_copy(out_config->ini_directory, directory, sizeof(directory));
    return result ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT;
}
