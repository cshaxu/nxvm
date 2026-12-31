#ifndef APP_RAIDENII_MACHINE_CONFIGURATION_INTERFACE_H
#define APP_RAIDENII_MACHINE_CONFIGURATION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "app-raidenii/core/board_interface.h"

enum { APP_RAIDENII_MACHINE_IMAGE_PATH_CAPACITY = 1024u };

/* Ordered inputs consumed by the one Machine-owned Board materialization
 * transaction. Product configuration maps named INI keys onto these roles;
 * Core never sees paths or external-file identity. */
typedef enum app_raidenii_machine_image {
    APP_RAIDENII_MACHINE_IMAGE_PROGRAM_EVEN = 0,
    APP_RAIDENII_MACHINE_IMAGE_PROGRAM_ODD,
    APP_RAIDENII_MACHINE_IMAGE_SOUND_PROGRAM,
    APP_RAIDENII_MACHINE_IMAGE_CHARACTERS,
    APP_RAIDENII_MACHINE_IMAGE_BACKGROUND_1,
    APP_RAIDENII_MACHINE_IMAGE_BACKGROUND_2,
    APP_RAIDENII_MACHINE_IMAGE_SPRITES_1,
    APP_RAIDENII_MACHINE_IMAGE_SPRITES_2,
    APP_RAIDENII_MACHINE_IMAGE_SPRITES_3,
    APP_RAIDENII_MACHINE_IMAGE_SPRITES_4,
    APP_RAIDENII_MACHINE_IMAGE_SAMPLES_1,
    APP_RAIDENII_MACHINE_IMAGE_SAMPLES_2,
    APP_RAIDENII_MACHINE_IMAGE_COUNT
} app_raidenii_machine_image;

typedef struct app_raidenii_machine_images app_raidenii_machine_images;

/* The anchor is a file path or a directory ending with a separator.
 * Relative image paths use its containing directory.
 * The Machine owns every successfully read candidate byte span. */
lib_status app_raidenii_machine_images_load(const char *anchor,
    const char *const image_paths[APP_RAIDENII_MACHINE_IMAGE_COUNT],
    app_raidenii_machine_images **out_images);
void app_raidenii_machine_images_destroy(app_raidenii_machine_images *images);
lib_status app_raidenii_machine_images_board_config(const app_raidenii_machine_images *images,
    app_raidenii_core_board_config *out_config);

#endif
