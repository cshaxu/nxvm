#include "lib/types/memory_interface.h"
#include "dll-raidenii/core/sprite_buffer_interface.h"

struct dll_raidenii_core_sprite_buffer {
    lib_u8 live[DLL_RAIDENII_CORE_SPRITE_BUFFER_BYTES];
    lib_u8 latched[DLL_RAIDENII_CORE_SPRITE_BUFFER_BYTES];
};

static lib_bool dll_raidenii_core_sprite_buffer_range_is_valid(lib_size offset,
    lib_size bytes)
{
    return bytes != 0u && offset <= DLL_RAIDENII_CORE_SPRITE_BUFFER_BYTES &&
        bytes <= DLL_RAIDENII_CORE_SPRITE_BUFFER_BYTES - offset;
}

lib_status dll_raidenii_core_sprite_buffer_create(dll_raidenii_core_sprite_buffer **out_buffer)
{
    dll_raidenii_core_sprite_buffer *buffer;

    if (out_buffer == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_buffer = LIB_NULL;
    buffer = lib_allocate_zero(1u, sizeof(*buffer));
    if (buffer == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    *out_buffer = buffer;
    return LIB_STATUS_OK;
}

void dll_raidenii_core_sprite_buffer_destroy(dll_raidenii_core_sprite_buffer *buffer)
{
    lib_release(buffer);
}

void dll_raidenii_core_sprite_buffer_reset(dll_raidenii_core_sprite_buffer *buffer)
{
    if (buffer == LIB_NULL) return;
    lib_memory_set(buffer->live, 0, sizeof(buffer->live));
    lib_memory_set(buffer->latched, 0, sizeof(buffer->latched));
}

lib_status dll_raidenii_core_sprite_buffer_read(const dll_raidenii_core_sprite_buffer *buffer,
    lib_size offset, void *out_data, lib_size bytes)
{
    if (buffer == LIB_NULL || out_data == LIB_NULL ||
        !dll_raidenii_core_sprite_buffer_range_is_valid(offset, bytes)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_memory_copy(out_data, buffer->live + offset, bytes);
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_sprite_buffer_write(dll_raidenii_core_sprite_buffer *buffer,
    lib_size offset, const void *data, lib_size bytes)
{
    if (buffer == LIB_NULL || data == LIB_NULL ||
        !dll_raidenii_core_sprite_buffer_range_is_valid(offset, bytes)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_memory_copy(buffer->live + offset, data, bytes);
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_sprite_buffer_latch(dll_raidenii_core_sprite_buffer *buffer)
{
    if (buffer == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_copy(buffer->latched, buffer->live, sizeof(buffer->latched));
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_sprite_buffer_latched_copy(
    const dll_raidenii_core_sprite_buffer *buffer, lib_size offset,
    void *out_data, lib_size bytes)
{
    if (buffer == LIB_NULL || out_data == LIB_NULL ||
        !dll_raidenii_core_sprite_buffer_range_is_valid(offset, bytes)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_memory_copy(out_data, buffer->latched + offset, bytes);
    return LIB_STATUS_OK;
}
