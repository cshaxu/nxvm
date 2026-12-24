#include "lib/types/memory_interface.h"
#include "lib/audio/midi/output.h"
#include "lib/types/os_audio_interface.h"
#include "lib/types/os_sync_interface.h"

typedef struct lib_audio_midi_win32_slot {
    lib_win32_midi_header header;
    lib_u8 bytes[LIB_AUDIO_MIDI_SYSEX_MAX_BYTES];
} lib_audio_midi_win32_slot;

typedef struct lib_audio_midi_win32_output {
    lib_audio_midi_output base;
    lib_win32_midi_output handle;
    lib_win32_handle completed;
    lib_win32_handle cancelled;
    lib_audio_midi_win32_slot slots[LIB_AUDIO_MIDI_SYSEX_CAPACITY];
} lib_audio_midi_win32_output;

static lib_status lib_audio_midi_win32_result(lib_win32_mmresult result)
{
    if (result == LIB_WIN32_MM_OK) return LIB_STATUS_OK;
    if (result == LIB_WIN32_MM_NOT_SUPPORTED ||
        result == LIB_WIN32_MIDI_NO_DEVICE || result == LIB_WIN32_MM_BAD_DEVICE)
        return LIB_STATUS_UNSUPPORTED;
    if (result == LIB_WIN32_MM_NO_MEMORY) return LIB_STATUS_NO_MEMORY;
    return LIB_STATUS_IO_ERROR;
}

/* Header flags are owned by WinMM until completion; storage never moves. */
static lib_status lib_audio_midi_win32_reap(lib_audio_midi_win32_output *output,
    lib_u32 *out_free, lib_audio_midi_win32_slot **out_slot)
{
    *out_free = 0;
    for (lib_u32 i = 0; i < LIB_AUDIO_MIDI_SYSEX_CAPACITY; ++i) {
        lib_win32_midi_header *header = &output->slots[i].header;
        if ((header->dwFlags & LIB_WIN32_MIDI_PREPARED) &&
            (!(header->dwFlags & LIB_WIN32_MIDI_IN_QUEUE) ||
             (header->dwFlags & LIB_WIN32_MIDI_DONE))) {
            lib_status status = lib_audio_midi_win32_result(lib_win32_midi_out_unprepare(
                output->handle, header, sizeof(*header)));
            if (status != LIB_STATUS_OK) return status;
            lib_memory_set(header, 0, sizeof(*header));
        }
        if (!(header->dwFlags & LIB_WIN32_MIDI_PREPARED)) {
            if (out_slot && !*out_free) *out_slot = &output->slots[i];
            ++*out_free;
        }
    }
    return LIB_STATUS_OK;
}

lib_status lib_audio_midi_platform_wait(lib_audio_midi_output *base, lib_u32 needed)
{
    lib_audio_midi_win32_output *output = (lib_audio_midi_win32_output *)base;
    lib_win32_handle events[2] = {output->cancelled, output->completed};
    for (;;) {
        lib_u32 available;
        lib_status status = lib_audio_midi_win32_reap(output, &available, LIB_NULL);
        if (status != LIB_STATUS_OK) return status;
        if (available >= needed) return LIB_STATUS_OK;
        lib_win32_dword result = lib_win32_wait_for_multiple_objects(
            2, events, LIB_WIN32_FALSE, LIB_WIN32_INFINITE);
        if (result == LIB_WIN32_WAIT_OBJECT_0) return LIB_STATUS_INVALID_STATE;
        if (result != LIB_WIN32_WAIT_OBJECT_0 + 1)
            return LIB_STATUS_IO_ERROR;
        /* Auto-reset completion plus recheck covers synchronous completion and
         * multiple completions coalesced into one signal, without polling. */
    }
}

lib_status lib_audio_midi_platform_create(lib_audio_midi_output **out_output)
{
    lib_audio_midi_win32_output *output = lib_allocate_zero(1, sizeof(*output));
    if (!output) return LIB_STATUS_NO_MEMORY;
    output->completed = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_FALSE,
        LIB_WIN32_FALSE, LIB_NULL);
    output->cancelled = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_FALSE,
        LIB_WIN32_FALSE, LIB_NULL);
    lib_status status = LIB_STATUS_IO_ERROR;
    if (output->completed && output->cancelled)
        status = lib_audio_midi_win32_result(lib_win32_midi_out_open(&output->handle,
            LIB_WIN32_MIDI_MAPPER, (lib_win32_dword_ptr)output->completed,
            0, LIB_WIN32_CALLBACK_EVENT));
    if (status != LIB_STATUS_OK) {
        if (output->completed) lib_win32_close_handle(output->completed);
        if (output->cancelled) lib_win32_close_handle(output->cancelled);
        lib_release(output);
        return status;
    }
    *out_output = &output->base;
    return LIB_STATUS_OK;
}

lib_status lib_audio_midi_platform_capacity(lib_audio_midi_output *output, lib_u32 *out_free_slots)
{ return lib_audio_midi_win32_reap((lib_audio_midi_win32_output *)output, out_free_slots, LIB_NULL); }

lib_status lib_audio_midi_platform_cancel_wait(lib_audio_midi_output *output)
{
    lib_audio_midi_win32_output *device = (lib_audio_midi_win32_output *)output;
    return lib_win32_set_event(device->cancelled) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_status lib_audio_midi_platform_short(lib_audio_midi_output *output, lib_u32 packed)
{
    lib_audio_midi_win32_output *device = (lib_audio_midi_win32_output *)output;
    return lib_audio_midi_win32_result(lib_win32_midi_out_short(device->handle, packed));
}

lib_status lib_audio_midi_platform_submit(lib_audio_midi_output *base,
    const lib_u8 *bytes, lib_u32 count)
{
    lib_audio_midi_win32_output *output = (lib_audio_midi_win32_output *)base;
    lib_u32 available;
    lib_audio_midi_win32_slot *slot = LIB_NULL;
    lib_status status = lib_audio_midi_win32_reap(output, &available, &slot);
    if (status != LIB_STATUS_OK) return status;
    if (!available) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(slot->bytes, bytes, count);
    slot->header.lpData = (char *)slot->bytes;
    slot->header.dwBufferLength = count;
    status = lib_audio_midi_win32_result(lib_win32_midi_out_prepare(output->handle,
        &slot->header, sizeof(slot->header)));
    if (status == LIB_STATUS_OK)
        status = lib_audio_midi_win32_result(lib_win32_midi_out_long(output->handle,
            &slot->header, sizeof(slot->header)));
    /* Even on failure, a prepared header belongs to this output until
     * unprepare succeeds. Cleanup uses the same reap/reset path. */
    return status;
}

lib_status lib_audio_midi_platform_reset(lib_audio_midi_output *base)
{
    lib_audio_midi_win32_output *output = (lib_audio_midi_win32_output *)base;
    lib_u32 available;
    lib_status status = lib_audio_midi_win32_reap(output, &available, LIB_NULL);
    if (status != LIB_STATUS_OK) return status;
    lib_bool interrupted = available != LIB_AUDIO_MIDI_SYSEX_CAPACITY;
    status = lib_audio_midi_win32_result(lib_win32_midi_out_reset(output->handle));
    if (status != LIB_STATUS_OK) return status;
    status = lib_audio_midi_win32_reap(output, &available, LIB_NULL);
    if (status != LIB_STATUS_OK) return status;
    if (interrupted) {
        const lib_u8 eox = 0xf7;
        /* Reset returns headers but does not send EOX. This is a native
         * transport continuation, not a second public message parser. */
        status = lib_audio_midi_platform_submit(base, &eox, 1);
        if (status != LIB_STATUS_OK) return status;
        status = lib_audio_midi_platform_wait(base, LIB_AUDIO_MIDI_SYSEX_CAPACITY);
    }
    return status;
}

lib_status lib_audio_midi_platform_get_volume(lib_audio_midi_output *base,
    lib_u16 *out_left, lib_u16 *out_right)
{
    lib_audio_midi_win32_output *output = (lib_audio_midi_win32_output *)base;
    lib_win32_dword value;
    lib_status status = lib_audio_midi_win32_result(lib_win32_midi_out_get_volume(output->handle, &value));
    if (status == LIB_STATUS_OK) {
        *out_left = (lib_u16)value;
        *out_right = (lib_u16)(value >> 16);
    }
    return status;
}

lib_status lib_audio_midi_platform_set_volume(lib_audio_midi_output *base,
    lib_u16 left, lib_u16 right)
{
    lib_audio_midi_win32_output *output = (lib_audio_midi_win32_output *)base;
    lib_status status = lib_audio_midi_win32_result(lib_win32_midi_out_set_volume(output->handle,
        (lib_win32_dword)left | ((lib_win32_dword)right << 16)));
    return status;
}

lib_status lib_audio_midi_platform_close(lib_audio_midi_output *base)
{
    lib_audio_midi_win32_output *output = (lib_audio_midi_win32_output *)base;
    lib_status status = lib_audio_midi_win32_result(lib_win32_midi_out_close(output->handle));
    if (status != LIB_STATUS_OK) return status;
    lib_win32_close_handle(output->cancelled);
    lib_win32_close_handle(output->completed);
    lib_release(output);
    return LIB_STATUS_OK;
}
