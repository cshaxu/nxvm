#ifndef APP_MYRAIDENII_CORE_SPRITE_BUFFER_INTERFACE_H
#define APP_MYRAIDENII_CORE_SPRITE_BUFFER_INTERFACE_H

#include "lib/types/scalar_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct app_myraidenii_core_sprite_buffer app_myraidenii_core_sprite_buffer;

enum {
    APP_MYRAIDENII_CORE_SPRITE_BUFFER_BYTES = 0x1000u
};

/* Owns the selected board's live object RAM and its display-latched copy.
 * The Board performs bus routing; a later Video consumer reads only the
 * latched copy. */
lib_status app_myraidenii_core_sprite_buffer_create(app_myraidenii_core_sprite_buffer **out_buffer);
void app_myraidenii_core_sprite_buffer_destroy(app_myraidenii_core_sprite_buffer *buffer);
void app_myraidenii_core_sprite_buffer_reset(app_myraidenii_core_sprite_buffer *buffer);

lib_status app_myraidenii_core_sprite_buffer_read(const app_myraidenii_core_sprite_buffer *buffer,
    lib_size offset, void *out_data, lib_size bytes);
lib_status app_myraidenii_core_sprite_buffer_write(app_myraidenii_core_sprite_buffer *buffer,
    lib_size offset, const void *data, lib_size bytes);
lib_status app_myraidenii_core_sprite_buffer_latch(app_myraidenii_core_sprite_buffer *buffer);
lib_status app_myraidenii_core_sprite_buffer_latched_copy(
    const app_myraidenii_core_sprite_buffer *buffer, lib_size offset,
    void *out_data, lib_size bytes);

#ifdef __cplusplus
}
#endif

#endif
