#ifndef DLL_RAIDENII_MACHINE_CONFIGURATION_INTERFACE_H
#define DLL_RAIDENII_MACHINE_CONFIGURATION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "dll-raidenii/core/board_interface.h"

enum { DLL_RAIDENII_MACHINE_IMAGE_PATH_CAPACITY = 1024u };

/* Ordered inputs consumed by the one Machine-owned Board materialization
 * transaction. Product configuration maps named INI keys onto these roles;
 * Core never sees paths or external-file identity. */
typedef enum dll_raidenii_machine_image {
    DLL_RAIDENII_MACHINE_IMAGE_PROGRAM_EVEN = 0,
    DLL_RAIDENII_MACHINE_IMAGE_PROGRAM_ODD,
    DLL_RAIDENII_MACHINE_IMAGE_SOUND_PROGRAM,
    DLL_RAIDENII_MACHINE_IMAGE_CHARACTERS,
    DLL_RAIDENII_MACHINE_IMAGE_BACKGROUND_1,
    DLL_RAIDENII_MACHINE_IMAGE_BACKGROUND_2,
    DLL_RAIDENII_MACHINE_IMAGE_SPRITES_1,
    DLL_RAIDENII_MACHINE_IMAGE_SPRITES_2,
    DLL_RAIDENII_MACHINE_IMAGE_SPRITES_3,
    DLL_RAIDENII_MACHINE_IMAGE_SPRITES_4,
    DLL_RAIDENII_MACHINE_IMAGE_SAMPLES_1,
    DLL_RAIDENII_MACHINE_IMAGE_SAMPLES_2,
    DLL_RAIDENII_MACHINE_IMAGE_COUNT
} dll_raidenii_machine_image;

typedef struct dll_raidenii_machine_images dll_raidenii_machine_images;

/* The anchor is a file path or a directory ending with a separator.
 * Relative image paths use its containing directory.
 * The Machine owns every successfully read candidate byte span. */
lib_status dll_raidenii_machine_images_load(const char *anchor,
    const char *const image_paths[DLL_RAIDENII_MACHINE_IMAGE_COUNT],
    dll_raidenii_machine_images **out_images);
void dll_raidenii_machine_images_destroy(dll_raidenii_machine_images *images);
lib_status dll_raidenii_machine_images_board_config(const dll_raidenii_machine_images *images,
    dll_raidenii_core_board_config *out_config);

#endif
