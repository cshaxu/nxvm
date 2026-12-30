#include "lib/types/file_interface.h"
#include "lib/types/text_interface.h"
#include "app-myraidenii/product/config_interface.h"

typedef struct app_myraidenii_product_image_key {
    const char *name;
    app_myraidenii_machine_image image;
} app_myraidenii_product_image_key;

static const app_myraidenii_product_image_key app_myraidenii_product_image_keys[] = {
    {"program_even", APP_MYRAIDENII_MACHINE_IMAGE_PROGRAM_EVEN},
    {"program_odd", APP_MYRAIDENII_MACHINE_IMAGE_PROGRAM_ODD},
    {"sound_program", APP_MYRAIDENII_MACHINE_IMAGE_SOUND_PROGRAM},
    {"characters", APP_MYRAIDENII_MACHINE_IMAGE_CHARACTERS},
    {"background_1", APP_MYRAIDENII_MACHINE_IMAGE_BACKGROUND_1},
    {"background_2", APP_MYRAIDENII_MACHINE_IMAGE_BACKGROUND_2},
    {"sprites_1", APP_MYRAIDENII_MACHINE_IMAGE_SPRITES_1},
    {"sprites_2", APP_MYRAIDENII_MACHINE_IMAGE_SPRITES_2},
    {"sprites_3", APP_MYRAIDENII_MACHINE_IMAGE_SPRITES_3},
    {"sprites_4", APP_MYRAIDENII_MACHINE_IMAGE_SPRITES_4},
    {"samples_1", APP_MYRAIDENII_MACHINE_IMAGE_SAMPLES_1},
    {"samples_2", APP_MYRAIDENII_MACHINE_IMAGE_SAMPLES_2}
};

static lib_bool app_myraidenii_product_config_image(const char *key,
    app_myraidenii_machine_image *out_image)
{
    for (lib_size index = 0u; index < sizeof(app_myraidenii_product_image_keys) /
            sizeof(app_myraidenii_product_image_keys[0]); ++index) {
        if (!lib_text_compare(key, app_myraidenii_product_image_keys[index].name)) {
            *out_image = app_myraidenii_product_image_keys[index].image;
            return LIB_TRUE;
        }
    }
    return LIB_FALSE;
}

lib_bool app_myraidenii_product_config_parse(const nxvm_backend_request *request,
    app_myraidenii_product_config *out_config)
{
    if (request->argc != 1) return LIB_FALSE;
    app_myraidenii_product_config config = {
        .ini_path = request->ini_path,
        .display = request->display == 0 ? KVM_TYPES_SESSION_CONSOLE : KVM_TYPES_SESSION_WINDOW,
        .console_control = request->console_control != 0,
        .initial_full_screen = request->initial_full_screen == 1
    };
    lib_size images = 0;
    for (lib_size i = 0; i < request->count; ++i) {
        const nxvm_backend_pair *pair = &request->pairs[i];
        if (lib_text_compare(pair->section, "machine")) {
            lib_c_fprintf(lib_c_stderr, "MyRaidenII: unsupported [%s].\n", pair->section);
            return LIB_FALSE;
        }
        if (!pair->key) continue;
        app_myraidenii_machine_image image;
        if (!app_myraidenii_product_config_image(pair->key, &image) || !*pair->value) {
            lib_c_fprintf(lib_c_stderr, "MyRaidenII: [machine] %s=%.256s: unknown key or empty image path.\n",
                pair->key, pair->value);
            return LIB_FALSE;
        }
        config.image_paths[image] = pair->value;
        ++images;
    }
    /* The frontend rejects duplicate keys before dispatch. */
    if (images != APP_MYRAIDENII_MACHINE_IMAGE_COUNT) {
        for (lib_size i = 0; i < APP_MYRAIDENII_MACHINE_IMAGE_COUNT; ++i) {
            const app_myraidenii_product_image_key *key = &app_myraidenii_product_image_keys[i];
            if (!config.image_paths[key->image])
                lib_c_fprintf(lib_c_stderr, "MyRaidenII: missing [machine] %s.\n", key->name);
        }
        return LIB_FALSE;
    }
    *out_config = config;
    return LIB_TRUE;
}
