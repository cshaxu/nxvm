#ifndef DLL_RAIDENII_CORE_SPRITE_BUFFER_INTERFACE_H
#define DLL_RAIDENII_CORE_SPRITE_BUFFER_INTERFACE_H

#include "lib/types/scalar_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dll_raidenii_core_sprite_buffer dll_raidenii_core_sprite_buffer;

enum {
    DLL_RAIDENII_CORE_SPRITE_BUFFER_BYTES = 0x1000u
};

/* Owns the selected board's live object RAM and its display-latched copy.
 * The Board performs bus routing; a later Video consumer reads only the
 * latched copy. */
lib_status dll_raidenii_core_sprite_buffer_create(dll_raidenii_core_sprite_buffer **out_buffer);
void dll_raidenii_core_sprite_buffer_destroy(dll_raidenii_core_sprite_buffer *buffer);
void dll_raidenii_core_sprite_buffer_reset(dll_raidenii_core_sprite_buffer *buffer);

lib_status dll_raidenii_core_sprite_buffer_read(const dll_raidenii_core_sprite_buffer *buffer,
    lib_size offset, void *out_data, lib_size bytes);
lib_status dll_raidenii_core_sprite_buffer_write(dll_raidenii_core_sprite_buffer *buffer,
    lib_size offset, const void *data, lib_size bytes);
lib_status dll_raidenii_core_sprite_buffer_latch(dll_raidenii_core_sprite_buffer *buffer);
lib_status dll_raidenii_core_sprite_buffer_latched_copy(
    const dll_raidenii_core_sprite_buffer *buffer, lib_size offset,
    void *out_data, lib_size bytes);

#ifdef __cplusplus
}
#endif

#endif
