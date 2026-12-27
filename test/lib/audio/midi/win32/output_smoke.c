#include "lib/types/test_interface.h"
#include "lib/types/os_audio_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/audio/midi/output_interface.h"

static lib_u8 lib_audio_midi_win32_test_handles[3];
static lib_bool lib_audio_midi_win32_test_signals[2], lib_audio_midi_win32_test_synchronous, lib_audio_midi_win32_test_fail_wait, lib_audio_midi_win32_test_fail_signal;
static lib_u32 lib_audio_midi_win32_test_event_count, lib_audio_midi_win32_test_closed_events, lib_audio_midi_win32_test_waits, lib_audio_midi_win32_test_short_count, lib_audio_midi_win32_test_long_count, lib_audio_midi_win32_test_resets, lib_audio_midi_win32_test_closes;
static lib_u32 lib_audio_midi_win32_test_eox_count, lib_audio_midi_win32_test_prepared, lib_audio_midi_win32_test_unprepared, lib_audio_midi_win32_test_pending_count;
static lib_u32 lib_audio_midi_win32_test_fail_event;
static lib_win32_midi_header *lib_audio_midi_win32_test_pending[LIB_AUDIO_MIDI_SYSEX_CAPACITY];
static lib_win32_mmresult lib_audio_midi_win32_test_open_error, lib_audio_midi_win32_test_prepare_error, lib_audio_midi_win32_test_long_error, lib_audio_midi_win32_test_short_error;
static lib_win32_mmresult lib_audio_midi_win32_test_reset_error, lib_audio_midi_win32_test_unprepare_error, lib_audio_midi_win32_test_close_error, lib_audio_midi_win32_test_volume_error;
static lib_win32_dword lib_audio_midi_win32_test_volume, lib_audio_midi_win32_test_last_short;

static lib_win32_handle lib_audio_midi_win32_test_event_create(void)
{
    ++lib_audio_midi_win32_test_event_count;
    return lib_audio_midi_win32_test_event_count == lib_audio_midi_win32_test_fail_event ? LIB_NULL : &lib_audio_midi_win32_test_handles[lib_audio_midi_win32_test_event_count - 1];
}

static lib_win32_bool lib_audio_midi_win32_test_event_close(lib_win32_handle handle)
{
    lib_test_assert(handle == &lib_audio_midi_win32_test_handles[0] || handle == &lib_audio_midi_win32_test_handles[1]);
    ++lib_audio_midi_win32_test_closed_events;
    return LIB_WIN32_TRUE;
}

static lib_win32_bool lib_audio_midi_win32_test_event_signal(lib_win32_handle handle)
{
    if (lib_audio_midi_win32_test_fail_signal) return LIB_WIN32_FALSE;
    lib_test_assert(handle == &lib_audio_midi_win32_test_handles[1]);
    lib_audio_midi_win32_test_signals[1] = LIB_TRUE;
    return LIB_WIN32_TRUE;
}

static void lib_audio_midi_win32_test_complete(void)
{
    for (lib_u32 i = 0; i < lib_audio_midi_win32_test_pending_count; ++i) {
        lib_audio_midi_win32_test_pending[i]->dwFlags &= ~LIB_WIN32_MIDI_IN_QUEUE;
        lib_audio_midi_win32_test_pending[i]->dwFlags |= LIB_WIN32_MIDI_DONE;
    }
    lib_audio_midi_win32_test_pending_count = 0;
    lib_audio_midi_win32_test_signals[0] = LIB_TRUE;
}

static lib_audio_midi_output *lib_audio_midi_win32_test_cancel_on_wait;

static lib_win32_dword LIB_WIN32_WINAPI lib_audio_midi_win32_test_cancel(void *output)
{
    lib_test_assert(lib_audio_midi_output_cancel_wait(output) == LIB_STATUS_OK);
    return 0;
}

static lib_win32_dword lib_audio_midi_win32_test_wait_events(lib_win32_dword count,
    const lib_win32_handle *events, lib_win32_bool all, lib_win32_dword timeout)
{
    lib_test_assert(count == 2 && events[0] == &lib_audio_midi_win32_test_handles[1] && events[1] == &lib_audio_midi_win32_test_handles[0]);
    lib_test_assert(!all && timeout == LIB_WIN32_INFINITE);
    ++lib_audio_midi_win32_test_waits;
    if (lib_audio_midi_win32_test_fail_wait) return LIB_WIN32_WAIT_FAILED;
    if (lib_audio_midi_win32_test_cancel_on_wait) {
        lib_test_assert(lib_audio_midi_win32_test_pending_count == 1 &&
            lib_audio_midi_win32_test_pending[0]->dwBufferLength == 1);
        lib_win32_handle thread = lib_win32_create_thread(LIB_NULL, 0,
            lib_audio_midi_win32_test_cancel, lib_audio_midi_win32_test_cancel_on_wait, 0, LIB_NULL);
        lib_test_assert(thread && lib_win32_wait_for_single_object(thread, 2000u) == LIB_WIN32_WAIT_OBJECT_0);
        lib_test_assert(lib_win32_close_handle(thread));
        lib_audio_midi_win32_test_cancel_on_wait = LIB_NULL;
    }
    if (lib_audio_midi_win32_test_signals[1]) { lib_audio_midi_win32_test_signals[1] = LIB_FALSE; return LIB_WIN32_WAIT_OBJECT_0; }
    /* A host completion event, not a producer call, drains the accepted tail. */
    lib_audio_midi_win32_test_complete();
    lib_audio_midi_win32_test_signals[0] = LIB_FALSE;
    return LIB_WIN32_WAIT_OBJECT_0 + 1;
}

static lib_win32_mmresult lib_audio_midi_win32_test_open_output(lib_win32_midi_output *handle,
    lib_win32_uint device, lib_win32_dword_ptr event, lib_win32_dword_ptr instance,
    lib_win32_dword flags)
{
    lib_test_assert(device == LIB_WIN32_MIDI_MAPPER && !instance);
    lib_test_assert(event == (lib_win32_dword_ptr)&lib_audio_midi_win32_test_handles[0] && flags == LIB_WIN32_CALLBACK_EVENT);
    if (!lib_audio_midi_win32_test_open_error) *handle = (lib_win32_midi_output)&lib_audio_midi_win32_test_handles[2];
    return lib_audio_midi_win32_test_open_error;
}

static lib_win32_mmresult lib_audio_midi_win32_test_prepare_header(lib_win32_midi_output handle,
    lib_win32_midi_header *header, lib_win32_uint size)
{
    lib_test_assert(handle == (lib_win32_midi_output)&lib_audio_midi_win32_test_handles[2] && size == sizeof(*header));
    if (lib_audio_midi_win32_test_prepare_error) return lib_audio_midi_win32_test_prepare_error;
    lib_test_assert(header->lpData && header->dwBufferLength && !header->dwFlags);
    header->dwFlags = LIB_WIN32_MIDI_PREPARED;
    ++lib_audio_midi_win32_test_prepared;
    return 0;
}

static lib_win32_mmresult lib_audio_midi_win32_test_unprepare_header(lib_win32_midi_output handle,
    lib_win32_midi_header *header, lib_win32_uint size)
{
    (void)handle;
    lib_test_assert(size == sizeof(*header) && !(header->dwFlags & LIB_WIN32_MIDI_IN_QUEUE));
    if (lib_audio_midi_win32_test_unprepare_error) return lib_audio_midi_win32_test_unprepare_error;
    header->dwFlags &= ~LIB_WIN32_MIDI_PREPARED;
    ++lib_audio_midi_win32_test_unprepared;
    return 0;
}

static lib_win32_mmresult lib_audio_midi_win32_test_send_long(lib_win32_midi_output handle,
    lib_win32_midi_header *header, lib_win32_uint size)
{
    (void)handle;
    lib_test_assert(size == sizeof(*header) && header->dwFlags == LIB_WIN32_MIDI_PREPARED);
    if (lib_audio_midi_win32_test_long_error) return lib_audio_midi_win32_test_long_error;
    ++lib_audio_midi_win32_test_long_count;
    if (header->dwBufferLength == 1) {
        lib_test_assert((lib_u8)header->lpData[0] == 0xf7);
        ++lib_audio_midi_win32_test_eox_count;
    }
    header->dwFlags |= LIB_WIN32_MIDI_IN_QUEUE;
    lib_test_assert(lib_audio_midi_win32_test_pending_count < LIB_AUDIO_MIDI_SYSEX_CAPACITY);
    lib_audio_midi_win32_test_pending[lib_audio_midi_win32_test_pending_count++] = header;
    if (lib_audio_midi_win32_test_synchronous) lib_audio_midi_win32_test_complete();
    return 0;
}

static lib_win32_mmresult lib_audio_midi_win32_test_send_short(lib_win32_midi_output handle, lib_win32_dword message)
{
    (void)handle;
    if ((message & 0xff) < 0xf8) lib_test_assert(lib_audio_midi_win32_test_pending_count == 0);
    lib_audio_midi_win32_test_last_short = message;
    ++lib_audio_midi_win32_test_short_count;
    return lib_audio_midi_win32_test_short_error;
}

static lib_win32_mmresult lib_audio_midi_win32_test_reset_output(lib_win32_midi_output handle)
{
    (void)handle;
    ++lib_audio_midi_win32_test_resets;
    if (!lib_audio_midi_win32_test_reset_error) lib_audio_midi_win32_test_complete();
    return lib_audio_midi_win32_test_reset_error;
}

static lib_win32_mmresult lib_audio_midi_win32_test_close_output(lib_win32_midi_output handle)
{
    (void)handle;
    lib_test_assert(!lib_audio_midi_win32_test_pending_count && lib_audio_midi_win32_test_prepared == lib_audio_midi_win32_test_unprepared);
    if (!lib_audio_midi_win32_test_close_error) ++lib_audio_midi_win32_test_closes;
    return lib_audio_midi_win32_test_close_error;
}

static lib_win32_mmresult lib_audio_midi_win32_test_get_volume(lib_win32_midi_output handle, lib_win32_dword *out_volume)
{ (void)handle; if (!lib_audio_midi_win32_test_volume_error) *out_volume = lib_audio_midi_win32_test_volume; return lib_audio_midi_win32_test_volume_error; }
static lib_win32_mmresult lib_audio_midi_win32_test_set_volume(lib_win32_midi_output handle, lib_win32_dword value)
{ (void)handle; if (!lib_audio_midi_win32_test_volume_error) lib_audio_midi_win32_test_volume = value; return lib_audio_midi_win32_test_volume_error; }

#undef lib_win32_create_event_a
#undef lib_win32_close_handle
#undef lib_win32_set_event
#undef lib_win32_wait_for_multiple_objects
#undef lib_win32_midi_out_open
#undef lib_win32_midi_out_prepare
#undef lib_win32_midi_out_unprepare
#undef lib_win32_midi_out_long
#undef lib_win32_midi_out_short
#undef lib_win32_midi_out_reset
#undef lib_win32_midi_out_close
#undef lib_win32_midi_out_get_volume
#undef lib_win32_midi_out_set_volume
#define lib_win32_create_event_a(a,b,c,d) lib_audio_midi_win32_test_event_create()
#define lib_win32_close_handle lib_audio_midi_win32_test_event_close
#define lib_win32_set_event lib_audio_midi_win32_test_event_signal
#define lib_win32_wait_for_multiple_objects lib_audio_midi_win32_test_wait_events
#define lib_win32_midi_out_open lib_audio_midi_win32_test_open_output
#define lib_win32_midi_out_prepare lib_audio_midi_win32_test_prepare_header
#define lib_win32_midi_out_unprepare lib_audio_midi_win32_test_unprepare_header
#define lib_win32_midi_out_long lib_audio_midi_win32_test_send_long
#define lib_win32_midi_out_short lib_audio_midi_win32_test_send_short
#define lib_win32_midi_out_reset lib_audio_midi_win32_test_reset_output
#define lib_win32_midi_out_close lib_audio_midi_win32_test_close_output
#define lib_win32_midi_out_get_volume lib_audio_midi_win32_test_get_volume
#define lib_win32_midi_out_set_volume lib_audio_midi_win32_test_set_volume
#include "lib/audio/midi/win32/output.c"

static lib_audio_midi_output *lib_audio_midi_win32_test_create(void)
{
    lib_audio_midi_win32_test_event_count = lib_audio_midi_win32_test_closed_events = lib_audio_midi_win32_test_prepared = lib_audio_midi_win32_test_unprepared = 0;
    lib_audio_midi_win32_test_signals[0] = lib_audio_midi_win32_test_signals[1] = LIB_FALSE;
    lib_audio_midi_output *output = LIB_NULL;
    lib_test_assert(lib_audio_midi_output_create(&output) == LIB_STATUS_OK);
    lib_test_assert(output);
    return output;
}

static void lib_audio_midi_win32_test_destroy(lib_audio_midi_output **output)
{
    lib_test_assert(lib_audio_midi_output_destroy(output) == LIB_STATUS_OK);
    lib_test_assert(!*output);
    lib_test_assert(lib_audio_midi_win32_test_closed_events == 2 && lib_audio_midi_win32_test_prepared == lib_audio_midi_win32_test_unprepared);
}

static void lib_audio_midi_win32_test_terminal_reset(void)
{
    lib_audio_midi_output *output = lib_audio_midi_win32_test_create();
    const lib_u8 sysex[] = {0xf0, 0xf7}, clock[] = {0xf8};
    lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_OK);
    lib_audio_midi_win32_test_short_error = 1;
    lib_test_assert(lib_audio_midi_output_send_short(output, clock, 1) == LIB_STATUS_IO_ERROR);
    lib_audio_midi_win32_test_short_error = 0;
    lib_test_assert(lib_audio_midi_output_cancel_wait(output) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_output_prepare_destroy(output) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_audio_midi_win32_test_pending_count == 1 && !lib_audio_midi_win32_test_closed_events);
    /* Repeat cancellation from another thread only after entering the EOX wait. */
    lib_audio_midi_win32_test_cancel_on_wait = output;
    lib_test_assert(lib_audio_midi_output_prepare_destroy(output) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!lib_audio_midi_win32_test_cancel_on_wait && lib_audio_midi_win32_test_pending_count == 1);
    lib_audio_midi_win32_test_reset_error = LIB_WIN32_MM_NO_MEMORY;
    lib_test_assert(lib_audio_midi_output_prepare_destroy(output) == LIB_STATUS_NO_MEMORY);
    lib_audio_midi_win32_test_reset_error = 0;
    lib_test_assert(lib_audio_midi_output_prepare_destroy(output) == LIB_STATUS_OK);
    lib_u32 resets = lib_audio_midi_win32_test_resets;
    lib_test_assert(lib_audio_midi_output_reset(output) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_audio_midi_output_destroy_prepared(&output) == LIB_STATUS_OK && !output);
    lib_test_assert(lib_audio_midi_win32_test_resets == resets && lib_audio_midi_win32_test_closed_events == 2);
}

int main(void)
{
    lib_audio_midi_output *output = (lib_audio_midi_output *)lib_audio_midi_win32_test_handles;
    lib_audio_midi_win32_test_open_error = LIB_WIN32_MIDI_NO_DEVICE;
    lib_test_assert(lib_audio_midi_output_create(&output) == LIB_STATUS_UNSUPPORTED && !output);
    lib_test_assert(lib_audio_midi_win32_test_closed_events == 2);
    lib_audio_midi_win32_test_open_error = 0;
    for (lib_audio_midi_win32_test_fail_event = 1; lib_audio_midi_win32_test_fail_event <= 2; ++lib_audio_midi_win32_test_fail_event) {
        lib_audio_midi_win32_test_event_count = lib_audio_midi_win32_test_closed_events = 0;
        lib_test_assert(lib_audio_midi_output_create(&output) == LIB_STATUS_IO_ERROR && !output);
        lib_test_assert(lib_audio_midi_win32_test_closed_events == 1);
    }
    lib_audio_midi_win32_test_fail_event = 0;
    output = lib_audio_midi_win32_test_create();
    lib_u8 sysex[] = {0xf0, 0x7d, 1, 0xf7};
    const lib_u8 note[] = {0x90, 60, 127}, clock[] = {0xf8};
    lib_u32 capacity;
    lib_audio_midi_win32_test_fail_signal = LIB_TRUE;
    lib_test_assert(lib_audio_midi_output_cancel_wait(output) == LIB_STATUS_IO_ERROR);
    lib_audio_midi_win32_test_fail_signal = LIB_FALSE;
    lib_test_assert(lib_audio_midi_output_send_short(output, note, 2) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, 3) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(!lib_audio_midi_win32_test_short_count && !lib_audio_midi_win32_test_long_count);
    for (lib_u32 i = 0; i < 4; ++i)
        lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_OK);
    sysex[2] = 9;
    for (lib_u32 i = 0; i < lib_audio_midi_win32_test_pending_count; ++i) lib_test_assert(lib_audio_midi_win32_test_pending[i]->lpData[2] == 1);
    lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_LIMIT_EXCEEDED);
    lib_test_assert(lib_audio_midi_output_query_capacity(output, &capacity) == LIB_STATUS_OK);
    lib_test_assert(!capacity);
    lib_test_assert(lib_audio_midi_output_send_short(output, clock, 1) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_win32_test_pending_count == 4);
    lib_test_assert(lib_audio_midi_win32_test_last_short == 0xf8 && !lib_audio_midi_win32_test_waits);
    lib_test_assert(lib_audio_midi_output_cancel_wait(output) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_output_wait_writable(output) == LIB_STATUS_INVALID_STATE && lib_audio_midi_win32_test_pending_count == 4);
    lib_test_assert(lib_audio_midi_output_send_short(output, note, 3) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_win32_test_last_short == 0x7f3c90 && lib_audio_midi_win32_test_pending_count == 0 && lib_audio_midi_win32_test_waits == 2);
    lib_test_assert(lib_audio_midi_output_query_capacity(output, &capacity) == LIB_STATUS_OK);
    lib_test_assert(capacity == 4);
    lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_output_reset(output) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_win32_test_eox_count == 1);
    lib_test_assert(!lib_audio_midi_win32_test_pending_count && lib_audio_midi_win32_test_prepared == lib_audio_midi_win32_test_unprepared);
    lib_test_assert(lib_audio_midi_output_set_volume(output, 123, 456) == LIB_STATUS_OK);
    lib_u16 left = 0, right = 0;
    lib_test_assert(lib_audio_midi_output_get_volume(output, &left, &right) == LIB_STATUS_OK && left == 123 && right == 456);
    lib_audio_midi_win32_test_volume_error = LIB_WIN32_MM_NOT_SUPPORTED;
    lib_test_assert(lib_audio_midi_output_set_volume(output, 0, 0) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(lib_audio_midi_output_get_volume(output, &left, &right) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(lib_audio_midi_output_send_short(output, clock, 1) == LIB_STATUS_OK);
    lib_audio_midi_win32_test_volume_error = 0;
    lib_audio_midi_win32_test_synchronous = LIB_TRUE;
    for (lib_u32 i = 0; i < 10; ++i)
        lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_OK);
    lib_audio_midi_win32_test_destroy(&output);
    lib_audio_midi_win32_test_synchronous = LIB_FALSE;

    /* A free first slot must not hide failed cleanup of a later header. */
    output = lib_audio_midi_win32_test_create();
    lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_OK);
    lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_OK);
    lib_audio_midi_win32_test_pending[0]->dwFlags &= ~LIB_WIN32_MIDI_IN_QUEUE;
    lib_audio_midi_win32_test_pending[0] = lib_audio_midi_win32_test_pending[1];
    --lib_audio_midi_win32_test_pending_count;
    lib_test_assert(lib_audio_midi_output_query_capacity(output, &capacity) == LIB_STATUS_OK && capacity == 3);
    lib_audio_midi_win32_test_complete();
    lib_audio_midi_win32_test_unprepare_error = 1;
    lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!lib_audio_midi_win32_test_pending_count && lib_audio_midi_win32_test_prepared == 2 && lib_audio_midi_win32_test_unprepared == 1);
    lib_audio_midi_win32_test_unprepare_error = 0;
    lib_audio_midi_win32_test_destroy(&output);

    /* Every native failure leaves still-owned headers alive for cleanup. */
    lib_win32_mmresult *failures[] = {&lib_audio_midi_win32_test_prepare_error, &lib_audio_midi_win32_test_long_error, &lib_audio_midi_win32_test_short_error,
        &lib_audio_midi_win32_test_reset_error, &lib_audio_midi_win32_test_unprepare_error, &lib_audio_midi_win32_test_close_error, &lib_audio_midi_win32_test_volume_error};
    for (lib_u32 i = 0; i < sizeof(failures) / sizeof(failures[0]); ++i) {
        output = lib_audio_midi_win32_test_create();
        lib_status status;
        lib_win32_mmresult *failure = failures[i];
        if (failure == &lib_audio_midi_win32_test_unprepare_error) {
            lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_OK);
            lib_audio_midi_win32_test_complete();
        }
        *failure = 1;
        if (failure == &lib_audio_midi_win32_test_short_error) status = lib_audio_midi_output_send_short(output, note, 3);
        else if (failure == &lib_audio_midi_win32_test_reset_error) status = lib_audio_midi_output_reset(output);
        else if (failure == &lib_audio_midi_win32_test_unprepare_error) status = lib_audio_midi_output_query_capacity(output, &capacity);
        else if (failure == &lib_audio_midi_win32_test_close_error) status = lib_audio_midi_output_destroy(&output);
        else if (failure == &lib_audio_midi_win32_test_volume_error) status = lib_audio_midi_output_set_volume(output, 0, 0);
        else status = lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex));
        lib_test_assert(status == LIB_STATUS_IO_ERROR && output);
        lib_test_assert(lib_audio_midi_output_send_short(output, note, 3) == LIB_STATUS_IO_ERROR);
        *failure = 0;
        lib_audio_midi_win32_test_destroy(&output);
    }
    output = lib_audio_midi_win32_test_create();
    for (lib_u32 i = 0; i < 4; ++i)
        lib_test_assert(lib_audio_midi_output_send_sysex(output, sysex, sizeof(sysex)) == LIB_STATUS_OK);
    lib_audio_midi_win32_test_fail_wait = LIB_TRUE;
    lib_test_assert(lib_audio_midi_output_wait_writable(output) == LIB_STATUS_IO_ERROR);
    lib_audio_midi_win32_test_fail_wait = LIB_FALSE;
    lib_audio_midi_win32_test_destroy(&output);
    lib_test_assert(lib_audio_midi_output_destroy(&output) == LIB_STATUS_OK);
    lib_audio_midi_win32_test_terminal_reset();
    return 0;
}
