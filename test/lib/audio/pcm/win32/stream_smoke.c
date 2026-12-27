#include "lib/types/test_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/os_audio_interface.h"
#include "lib/types/os_sync_interface.h"

/* Exercise the real adapter, replacing only its OS calls. No device, mixer,
 * wall-clock deadline or audible signal participates in this unit test. */
static lib_u8 lib_audio_pcm_win32_test_objects[6];
static lib_i16 lib_audio_pcm_win32_test_native_buffer[8], lib_audio_pcm_win32_test_delivered[32];
static lib_u32 lib_audio_pcm_win32_test_channels, lib_audio_pcm_win32_test_expected_rate, lib_audio_pcm_win32_test_delivered_samples, lib_audio_pcm_win32_test_pending_frames;
static lib_u32 lib_audio_pcm_win32_test_acquired, lib_audio_pcm_win32_test_released, lib_audio_pcm_win32_test_initialized, lib_audio_pcm_win32_test_uninitialized, lib_audio_pcm_win32_test_closed;
static lib_bool lib_audio_pcm_win32_test_fail_close;
static lib_u32 lib_audio_pcm_win32_test_started, lib_audio_pcm_win32_test_stopped, lib_audio_pcm_win32_test_reset, lib_audio_pcm_win32_test_waits, lib_audio_pcm_win32_test_padding;
static lib_u32 lib_audio_pcm_win32_test_events_created, lib_audio_pcm_win32_test_padding_queries;
static lib_u32 lib_audio_pcm_win32_test_fail_at, lib_audio_pcm_win32_test_calls;
static lib_win32_dword lib_audio_pcm_win32_test_wait_result;
static lib_bool lib_audio_pcm_win32_test_interrupted;
static lib_win32_hresult lib_audio_pcm_win32_test_format_status;

static lib_win32_hresult lib_audio_pcm_win32_test_result(void)
{ return ++lib_audio_pcm_win32_test_calls == lib_audio_pcm_win32_test_fail_at ? (lib_win32_hresult)-1 : 0; }

static lib_win32_hresult lib_audio_pcm_win32_test_initialize(void *reserved, lib_win32_dword flags)
{
    lib_test_assert(reserved == LIB_NULL && flags == LIB_WIN32_COINIT_MULTITHREADED);
    lib_win32_hresult status = lib_audio_pcm_win32_test_result();
    if (status >= 0) ++lib_audio_pcm_win32_test_initialized;
    return status;
}

static lib_win32_hresult lib_audio_pcm_win32_test_obtain(lib_size slot, void **out_object)
{
    lib_win32_hresult status = lib_audio_pcm_win32_test_result();
    if (status >= 0) { *out_object = &lib_audio_pcm_win32_test_objects[slot]; ++lib_audio_pcm_win32_test_acquired; }
    return status;
}

static lib_win32_hresult lib_audio_pcm_win32_test_format_check(const lib_win32_wave_format *format,
    lib_win32_dword flags)
{
    lib_test_assert(format->wFormatTag == LIB_WIN32_WAVE_FORMAT_PCM);
    lib_test_assert(format->nChannels == lib_audio_pcm_win32_test_channels && format->nSamplesPerSec == lib_audio_pcm_win32_test_expected_rate);
    lib_test_assert(format->wBitsPerSample == 16 && format->nBlockAlign == lib_audio_pcm_win32_test_channels * 2);
    lib_test_assert(format->nAvgBytesPerSec == lib_audio_pcm_win32_test_expected_rate * lib_audio_pcm_win32_test_channels * 2 && format->cbSize == 0);
    lib_test_assert(flags == (LIB_WIN32_AUDIO_STREAM_FLAGS_EVENT_CALLBACK |
        LIB_WIN32_AUDIO_STREAM_FLAGS_AUTOCONVERTPCM | LIB_WIN32_AUDIO_STREAM_FLAGS_SRC_DEFAULT_QUALITY));
    lib_win32_hresult status = lib_audio_pcm_win32_test_result();
    return status < 0 ? status : lib_audio_pcm_win32_test_format_status;
}

static lib_win32_handle lib_audio_pcm_win32_test_event_create(void)
{ return lib_audio_pcm_win32_test_result() < 0 ? LIB_NULL : &lib_audio_pcm_win32_test_objects[4 + lib_audio_pcm_win32_test_events_created++]; }

static lib_win32_hresult lib_audio_pcm_win32_test_buffer_size(lib_win32_uint32 *out_frames)
{ *out_frames = 4; return lib_audio_pcm_win32_test_result(); }

static lib_win32_hresult lib_audio_pcm_win32_test_get_padding(lib_win32_uint32 *out_frames)
{ ++lib_audio_pcm_win32_test_padding_queries; *out_frames = lib_audio_pcm_win32_test_padding; return lib_audio_pcm_win32_test_result(); }

static lib_win32_hresult lib_audio_pcm_win32_test_get_buffer(lib_win32_uint32 frames, lib_win32_byte **out_buffer)
{
    lib_test_assert(frames > 0 && frames <= 4);
    lib_win32_hresult status = lib_audio_pcm_win32_test_result();
    if (status >= 0) {
        lib_audio_pcm_win32_test_pending_frames = frames;
        lib_memory_set(lib_audio_pcm_win32_test_native_buffer, 0x5a, sizeof(lib_audio_pcm_win32_test_native_buffer));
        *out_buffer = (lib_win32_byte *)lib_audio_pcm_win32_test_native_buffer;
    }
    return status;
}

static lib_win32_hresult lib_audio_pcm_win32_test_release_buffer(lib_win32_uint32 frames, lib_win32_dword flags)
{
    lib_test_assert(frames == lib_audio_pcm_win32_test_pending_frames);
    lib_win32_hresult status = lib_audio_pcm_win32_test_result();
    if (status >= 0 && flags == 0) {
        lib_test_assert(lib_audio_pcm_win32_test_delivered_samples + frames * lib_audio_pcm_win32_test_channels <= 32);
        lib_memory_copy(lib_audio_pcm_win32_test_delivered + lib_audio_pcm_win32_test_delivered_samples, lib_audio_pcm_win32_test_native_buffer,
            frames * lib_audio_pcm_win32_test_channels * sizeof(*lib_audio_pcm_win32_test_delivered));
        lib_audio_pcm_win32_test_delivered_samples += frames * lib_audio_pcm_win32_test_channels;
        lib_audio_pcm_win32_test_padding += frames;
    } else lib_test_assert(flags == 0 || flags == LIB_WIN32_AUDIO_BUFFER_FLAGS_SILENT);
    lib_audio_pcm_win32_test_pending_frames = 0;
    return status;
}

static lib_win32_dword lib_audio_pcm_win32_test_wait_events(lib_win32_dword count,
    const lib_win32_handle *events, lib_win32_bool all, lib_win32_dword timeout)
{
    lib_test_assert(count == 2 && events[0] != LIB_NULL && events[1] != LIB_NULL);
    lib_test_assert(events[0] == &lib_audio_pcm_win32_test_objects[5] && events[1] == &lib_audio_pcm_win32_test_objects[4]);
    lib_test_assert(all == LIB_WIN32_FALSE && timeout == LIB_WIN32_INFINITE);
    ++lib_audio_pcm_win32_test_waits;
    if (lib_audio_pcm_win32_test_interrupted) {
        lib_audio_pcm_win32_test_interrupted = LIB_FALSE;
        return LIB_WIN32_WAIT_OBJECT_0 + 1;
    }
    lib_audio_pcm_win32_test_padding = 0;
    return lib_audio_pcm_win32_test_wait_result;
}

#undef lib_win32_co_initialize_ex
#define lib_win32_co_initialize_ex lib_audio_pcm_win32_test_initialize
#undef lib_win32_co_uninitialize
#define lib_win32_co_uninitialize() ((void)++lib_audio_pcm_win32_test_uninitialized)
#undef lib_win32_co_create_instance
#define lib_win32_co_create_instance(c,o,f,i,p) ((void)(c),(void)(o),(void)(f),(void)(i),lib_audio_pcm_win32_test_obtain(0,p))
#undef lib_win32_audio_device_enumerator_get_default_endpoint
#define lib_win32_audio_device_enumerator_get_default_endpoint(e,d,r,p) ((void)(e),(void)(d),(void)(r),lib_audio_pcm_win32_test_obtain(1,(void **)(p)))
#undef lib_win32_audio_device_activate
#define lib_win32_audio_device_activate(d,i,f,p,o) ((void)(d),(void)(i),(void)(f),(void)(p),lib_audio_pcm_win32_test_obtain(2,o))
#undef lib_win32_audio_client_initialize
#define lib_win32_audio_client_initialize(c,m,f,b,p,w,g) ((void)(c),(void)(m),(void)(b),(void)(p),(void)(g),lib_audio_pcm_win32_test_format_check(w,f))
#undef lib_win32_audio_client_get_service
#define lib_win32_audio_client_get_service(c,i,p) ((void)(c),(void)(i),lib_audio_pcm_win32_test_obtain(3,p))
#undef lib_win32_audio_client_get_buffer_size
#define lib_win32_audio_client_get_buffer_size(c,p) ((void)(c),lib_audio_pcm_win32_test_buffer_size(p))
#undef lib_win32_audio_client_get_current_padding
#define lib_win32_audio_client_get_current_padding(c,p) ((void)(c),lib_audio_pcm_win32_test_get_padding(p))
#undef lib_win32_audio_client_set_event_handle
#define lib_win32_audio_client_set_event_handle(c,e) ((void)(c),(void)(e),lib_audio_pcm_win32_test_result())
#undef lib_win32_audio_render_client_get_buffer
#define lib_win32_audio_render_client_get_buffer(c,n,p) ((void)(c),lib_audio_pcm_win32_test_get_buffer(n,p))
#undef lib_win32_audio_render_client_release_buffer
#define lib_win32_audio_render_client_release_buffer(c,n,f) ((void)(c),lib_audio_pcm_win32_test_release_buffer(n,f))
#undef lib_win32_audio_client_start
#define lib_win32_audio_client_start(c) ((void)(c),++lib_audio_pcm_win32_test_started,lib_audio_pcm_win32_test_result())
#undef lib_win32_audio_client_stop
#define lib_win32_audio_client_stop(c) ((void)(c),++lib_audio_pcm_win32_test_stopped,lib_audio_pcm_win32_test_result())
#undef lib_win32_audio_client_reset
#define lib_win32_audio_client_reset(c) ((void)(c),++lib_audio_pcm_win32_test_reset,lib_audio_pcm_win32_test_result())
#undef lib_win32_audio_render_client_release
#define lib_win32_audio_render_client_release(c) ((void)(c),++lib_audio_pcm_win32_test_released)
#undef lib_win32_audio_client_release
#define lib_win32_audio_client_release(c) ((void)(c),++lib_audio_pcm_win32_test_released)
#undef lib_win32_audio_device_release
#define lib_win32_audio_device_release(c) ((void)(c),++lib_audio_pcm_win32_test_released)
#undef lib_win32_audio_device_enumerator_release
#define lib_win32_audio_device_enumerator_release(c) ((void)(c),++lib_audio_pcm_win32_test_released)
#undef lib_win32_create_event_a
#define lib_win32_create_event_a(a,m,s,n) ((void)(a),(void)(m),(void)(s),(void)(n),lib_audio_pcm_win32_test_event_create())
#undef lib_win32_close_handle
#define lib_win32_close_handle(h) ((void)(h),++lib_audio_pcm_win32_test_closed,!lib_audio_pcm_win32_test_fail_close)
#undef lib_win32_set_event
#define lib_win32_set_event(h) ((void)(h),lib_audio_pcm_win32_test_interrupted = LIB_TRUE,LIB_WIN32_TRUE)
#undef lib_win32_reset_event
#define lib_win32_reset_event(h) ((h) == &lib_audio_pcm_win32_test_objects[4] ? (lib_audio_pcm_win32_test_interrupted = LIB_FALSE) : LIB_FALSE,LIB_WIN32_TRUE)
#undef lib_win32_wait_for_multiple_objects
#define lib_win32_wait_for_multiple_objects lib_audio_pcm_win32_test_wait_events
#include "lib/audio/pcm/win32/stream.c"

static lib_audio_pcm_gain lib_audio_pcm_win32_test_gain;

static lib_status lib_audio_pcm_win32_test_submit(lib_audio_pcm_stream_platform *platform, const lib_i16 *samples,
    lib_u32 count, lib_u32 *out_accepted)
{
    lib_u32 writable;
    *out_accepted = 0;
    lib_status status = lib_audio_pcm_platform_stream_wait_writable(platform, &writable);
    return status == LIB_STATUS_OK ? lib_audio_pcm_platform_stream_enqueue(platform,
        samples, lib_audio_pcm_win32_test_gain, count, writable, out_accepted) : status;
}

static void lib_audio_pcm_win32_test_clear_probe(void)
{
    lib_audio_pcm_win32_test_gain = (lib_audio_pcm_gain){{65535u, 65535u}};
    lib_audio_pcm_win32_test_calls = lib_audio_pcm_win32_test_fail_at = lib_audio_pcm_win32_test_acquired = lib_audio_pcm_win32_test_released = lib_audio_pcm_win32_test_initialized = lib_audio_pcm_win32_test_uninitialized = lib_audio_pcm_win32_test_closed = 0;
    lib_audio_pcm_win32_test_started = lib_audio_pcm_win32_test_stopped = lib_audio_pcm_win32_test_reset = lib_audio_pcm_win32_test_waits = lib_audio_pcm_win32_test_padding = lib_audio_pcm_win32_test_pending_frames = lib_audio_pcm_win32_test_delivered_samples = 0;
    lib_audio_pcm_win32_test_events_created = 0;
    lib_audio_pcm_win32_test_interrupted = LIB_FALSE;
    lib_audio_pcm_win32_test_format_status = 0;
    lib_audio_pcm_win32_test_wait_result = LIB_WIN32_WAIT_OBJECT_0;
}

static void lib_audio_pcm_win32_test_check_endpoint_balance(void)
{
    lib_test_assert(lib_audio_pcm_win32_test_acquired == lib_audio_pcm_win32_test_released);
    lib_test_assert(lib_audio_pcm_win32_test_initialized == lib_audio_pcm_win32_test_uninitialized);
}

static void lib_audio_pcm_win32_test_check_playback(const lib_i16 *samples)
{
    const lib_u32 rates[] = {3921, 8000, 11025, 12345, 22050, 44100, 48000};
    for (lib_size rate = 0; rate < sizeof(rates) / sizeof(*rates); ++rate) for (lib_audio_pcm_win32_test_channels = 1; lib_audio_pcm_win32_test_channels <= 2; ++lib_audio_pcm_win32_test_channels) {
        lib_audio_pcm_stream_platform *platform = LIB_NULL;
        lib_u32 accepted, writable;
        lib_u64 submitted, consumed;
        lib_audio_pcm_win32_test_expected_rate = rates[rate];
        lib_audio_pcm_stream_options options = {lib_audio_pcm_win32_test_expected_rate, lib_audio_pcm_win32_test_channels};
        lib_audio_pcm_win32_test_clear_probe();
        lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_platform_stream_worker_attach(platform) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_INVALID_STATE && platform);
        lib_test_assert(lib_audio_pcm_win32_test_delivered_samples == 0 && lib_audio_pcm_win32_test_started == 1);
        lib_audio_pcm_win32_test_padding = 4;
        lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 0 && consumed == 0);
        lib_audio_pcm_win32_test_padding = 4;
        lib_test_assert(lib_audio_pcm_platform_stream_wait_writable(platform, &writable) == LIB_STATUS_OK && lib_audio_pcm_win32_test_waits == 1);
        for (lib_u32 run = 0; run < 2; ++run) {
            lib_audio_pcm_win32_test_delivered_samples = 0;
            lib_audio_pcm_win32_test_padding = run ? 4 : 0;
            lib_audio_pcm_win32_test_padding_queries = 0;
            lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples, 9, &accepted) == LIB_STATUS_OK);
            lib_test_assert(lib_audio_pcm_win32_test_padding_queries == 5u + run);
            lib_test_assert(accepted == 9 && lib_audio_pcm_win32_test_delivered_samples == 9 * lib_audio_pcm_win32_test_channels);
            lib_test_assert(lib_memory_compare(samples, lib_audio_pcm_win32_test_delivered, lib_audio_pcm_win32_test_delivered_samples * sizeof(*samples)) == 0);
            lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
            lib_test_assert(submitted == 9 && consumed == 8);
            lib_test_assert(lib_audio_pcm_platform_stream_wait_progress(platform) == LIB_STATUS_OK);
            lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
            lib_test_assert(submitted == 9 && consumed == 9);
            /* An additional native wake with no input cannot invent consumption. */
            lib_test_assert(lib_audio_pcm_platform_stream_wait_progress(platform) == LIB_STATUS_OK);
            lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
            lib_test_assert(submitted == 9 && consumed == 9);
            lib_test_assert(lib_audio_pcm_platform_stream_clear(platform, &consumed) == LIB_STATUS_OK);
            lib_test_assert(consumed == 9u);
            lib_audio_pcm_win32_test_padding = 0;
            lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
            lib_test_assert(submitted == 0 && consumed == 0);
        }
        lib_audio_pcm_win32_test_padding = 4; lib_audio_pcm_win32_test_wait_result = LIB_WIN32_WAIT_OBJECT_0 + 1;
        lib_test_assert(lib_audio_pcm_platform_stream_wait_writable(platform, &writable) == LIB_STATUS_LIMIT_EXCEEDED);
        lib_audio_pcm_win32_test_padding = 4;
        lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples, 1, &accepted) == LIB_STATUS_LIMIT_EXCEEDED);
        lib_test_assert(accepted == 0);
        lib_audio_pcm_win32_test_padding = 4; lib_audio_pcm_win32_test_wait_result = LIB_WIN32_WAIT_FAILED;
        lib_test_assert(lib_audio_pcm_platform_stream_wait_writable(platform, &writable) == LIB_STATUS_IO_ERROR);
        lib_audio_pcm_win32_test_padding = 5;
        lib_test_assert(lib_audio_pcm_platform_stream_wait_writable(platform, &writable) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples, 1, &accepted) == LIB_STATUS_IO_ERROR);
        lib_test_assert(accepted == 0);
        lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_IO_ERROR);
        lib_test_assert(submitted == 0 && consumed == 0);
        lib_audio_pcm_win32_test_padding = 0; lib_audio_pcm_win32_test_fail_at = lib_audio_pcm_win32_test_calls + 1;
        lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_IO_ERROR);
        lib_test_assert(submitted == 0 && consumed == 0);
        lib_audio_pcm_win32_test_fail_at = 0;
        /* Padding, GetBuffer and ReleaseBuffer failures must not claim any
         * accepted PCM. Successful retries use the same production path. */
        for (lib_u32 failure = 1; failure <= 3; ++failure) {
            lib_audio_pcm_win32_test_delivered_samples = 0; lib_audio_pcm_win32_test_padding = 0; lib_audio_pcm_win32_test_fail_at = lib_audio_pcm_win32_test_calls + failure;
            lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples, 1, &accepted) == LIB_STATUS_IO_ERROR);
            lib_test_assert(accepted == 0 && lib_audio_pcm_win32_test_delivered_samples == 0);
            lib_audio_pcm_win32_test_fail_at = 0;
            lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples, 1, &accepted) == LIB_STATUS_OK);
            lib_test_assert(accepted == 1 && lib_audio_pcm_win32_test_delivered_samples == lib_audio_pcm_win32_test_channels);
            lib_test_assert(lib_memory_compare(samples, lib_audio_pcm_win32_test_delivered, lib_audio_pcm_win32_test_channels * sizeof(*samples)) == 0);
        }
        /* A pending interruption may arrive after a prefix was committed. */
        lib_audio_pcm_win32_test_padding = 0; lib_audio_pcm_win32_test_delivered_samples = 0; lib_audio_pcm_win32_test_wait_result = LIB_WIN32_WAIT_OBJECT_0;
        lib_test_assert(lib_audio_pcm_platform_stream_cancel_wait(platform) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples, 9, &accepted) == LIB_STATUS_LIMIT_EXCEEDED);
        lib_test_assert(accepted == 4 && lib_audio_pcm_win32_test_delivered_samples == 4 * lib_audio_pcm_win32_test_channels);
        lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 7 && consumed == 3);
        lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples + accepted * lib_audio_pcm_win32_test_channels,
            9 - accepted, &accepted) == LIB_STATUS_OK);
        lib_test_assert(accepted == 5 && lib_audio_pcm_win32_test_delivered_samples == 9 * lib_audio_pcm_win32_test_channels);
        lib_test_assert(lib_memory_compare(samples, lib_audio_pcm_win32_test_delivered, lib_audio_pcm_win32_test_delivered_samples * sizeof(*samples)) == 0);
        /* Clear also consumes cancellation when no native wait observed it. */
        lib_test_assert(lib_audio_pcm_platform_stream_cancel_wait(platform) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_platform_stream_clear(platform, &consumed) == LIB_STATUS_OK && !lib_audio_pcm_win32_test_interrupted);
        lib_audio_pcm_platform_stream_worker_detach(platform);
        lib_audio_pcm_win32_test_check_endpoint_balance();
        lib_test_assert(lib_audio_pcm_win32_test_started == 4 && lib_audio_pcm_win32_test_stopped == 4 && lib_audio_pcm_win32_test_reset == 4);
        lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_OK && platform == LIB_NULL);
        lib_test_assert(lib_audio_pcm_win32_test_closed == lib_audio_pcm_win32_test_events_created && lib_audio_pcm_win32_test_closed == 2);
    }
}

static void lib_audio_pcm_win32_test_check_failures(const lib_i16 *samples)
{
    /* Every initialization OS call may fail; all already acquired resources
     * must be released, and the platform remains safe to destroy. */
    lib_audio_pcm_win32_test_channels = 1; lib_audio_pcm_win32_test_expected_rate = 48000;
    for (lib_u32 failure = 1; failure <= 13; ++failure) {
        lib_audio_pcm_stream_platform *platform = LIB_NULL;
        lib_audio_pcm_stream_options options = {lib_audio_pcm_win32_test_expected_rate, lib_audio_pcm_win32_test_channels};
        lib_audio_pcm_win32_test_clear_probe(); lib_audio_pcm_win32_test_fail_at = failure;
        lib_status status = lib_audio_pcm_platform_stream_create(&options, &platform);
        if (status == LIB_STATUS_OK) {
            lib_test_assert(lib_audio_pcm_platform_stream_worker_attach(platform) == LIB_STATUS_IO_ERROR);
            lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_OK);
        } else lib_test_assert(status == LIB_STATUS_IO_ERROR && platform == LIB_NULL);
        lib_audio_pcm_win32_test_check_endpoint_balance();
        lib_test_assert(lib_audio_pcm_win32_test_closed == lib_audio_pcm_win32_test_events_created);
    }
    {
        lib_audio_pcm_stream_platform *platform = LIB_NULL;
        lib_audio_pcm_stream_options options = {48000, 1};
        lib_u32 accepted;
        lib_u64 submitted, consumed;
        const lib_u16 half_gain[1] = {32768u};
        lib_audio_pcm_win32_test_clear_probe();
        options.sample_rate = LIB_UINT32_MAX;
        lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(lib_audio_pcm_win32_test_calls == 0 && platform == LIB_NULL);
        for (options.channel_count = 1u; options.channel_count <= 2u; ++options.channel_count) {
            options.sample_rate = LIB_UINT32_MAX / (options.channel_count * sizeof(lib_i16));
            lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_OK);
            lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_OK);
            ++options.sample_rate;
            lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_UNSUPPORTED);
            lib_test_assert(platform == LIB_NULL);
        }
        options.channel_count = 1u;
        options.sample_rate = 48000;
        lib_audio_pcm_win32_test_format_status = LIB_WIN32_AUDIO_UNSUPPORTED_FORMAT;
        lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_OK);
        options = (lib_audio_pcm_stream_options){ 44100u, 2u };
        lib_test_assert(lib_audio_pcm_platform_stream_worker_attach(platform) == LIB_STATUS_UNSUPPORTED);
        options = (lib_audio_pcm_stream_options){ 48000u, 1u };
        lib_audio_pcm_win32_test_check_endpoint_balance();
        lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_OK);
        lib_audio_pcm_win32_test_clear_probe();
        lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_platform_stream_worker_attach(platform) == LIB_STATUS_OK);
        lib_audio_pcm_win32_test_gain.channels[0] = half_gain[0];
        /* Two priming frames remain ahead of one newly submitted input frame. */
        lib_audio_pcm_win32_test_padding = 2;
        lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples, 1, &accepted) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_win32_test_delivered[0] == -4000);
        lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 1 && consumed == 0);
        lib_audio_pcm_win32_test_padding = 1;
        lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 1 && consumed == 0);
        lib_audio_pcm_win32_test_padding = 0;
        lib_test_assert(lib_audio_pcm_platform_stream_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 1 && consumed == 1);
        platform->submitted_frames = LIB_UINT64_MAX;
        lib_test_assert(lib_audio_pcm_win32_test_submit(platform, samples, 1, &accepted) == LIB_STATUS_LIMIT_EXCEEDED);
        lib_test_assert(accepted == 0 && platform->submitted_frames == LIB_UINT64_MAX);
        lib_audio_pcm_platform_stream_worker_detach(platform);
        lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_OK);
    }
}

static void lib_audio_pcm_win32_test_check_gain_and_close(void)
{
    /* Gain belongs to input channels, regardless of the native mix layout.
     * The adapter must not acquire a native channel-volume service. */
    for (lib_audio_pcm_win32_test_channels = 1; lib_audio_pcm_win32_test_channels <= 2; ++lib_audio_pcm_win32_test_channels) {
        lib_audio_pcm_stream_platform *platform = LIB_NULL;
        lib_audio_pcm_stream_options options = {22050, lib_audio_pcm_win32_test_channels};
        const lib_i16 input[8] = {-32768, 32767, -12345, 12345, -1, 1, 0, 6553};
        const lib_i16 half[8] = {-16384, 16383, -6172, 6172, 0, 0, 0, 3276};
        const lib_u16 settings[3][2] = {{0,65535},{65535,0},{32768,32768}};
        lib_u32 accepted;
        lib_audio_pcm_win32_test_clear_probe(); lib_audio_pcm_win32_test_expected_rate = 22050;
        lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_platform_stream_worker_attach(platform) == LIB_STATUS_OK);
        lib_test_assert(lib_audio_pcm_win32_test_acquired == 4);
        for (lib_u32 mode = 0; mode < 3; ++mode) {
            lib_audio_pcm_win32_test_padding = lib_audio_pcm_win32_test_delivered_samples = 0;
            lib_memory_copy(lib_audio_pcm_win32_test_gain.channels, settings[mode], sizeof(lib_audio_pcm_win32_test_gain.channels));
            lib_test_assert(lib_audio_pcm_win32_test_submit(platform, input, 8 / lib_audio_pcm_win32_test_channels, &accepted) == LIB_STATUS_OK);
            lib_test_assert(accepted == 8 / lib_audio_pcm_win32_test_channels && lib_audio_pcm_win32_test_delivered_samples == 8);
            for (lib_u32 i = 0; i < 8; ++i) {
                lib_i16 expected = mode == 2 ? half[i] :
                    (settings[mode][i % lib_audio_pcm_win32_test_channels] == 0 ? 0 : input[i]);
                lib_test_assert(lib_audio_pcm_win32_test_delivered[i] == expected);
            }
            lib_u64 consumed;
            lib_test_assert(lib_audio_pcm_platform_stream_clear(platform, &consumed) == LIB_STATUS_OK);
            lib_test_assert(consumed == accepted - lib_audio_pcm_win32_test_padding);
        }
        lib_audio_pcm_platform_stream_worker_detach(platform);
        lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_OK);
        lib_audio_pcm_win32_test_check_endpoint_balance();
    }
    {
        lib_audio_pcm_stream_platform *platform = LIB_NULL;
        lib_audio_pcm_stream_options options = {22050, 2};
        lib_audio_pcm_win32_test_clear_probe();
        lib_test_assert(lib_audio_pcm_platform_stream_create(&options, &platform) == LIB_STATUS_OK);
        lib_audio_pcm_win32_test_fail_close = LIB_TRUE;
        lib_test_assert(lib_audio_pcm_platform_stream_destroy(&platform) == LIB_STATUS_IO_ERROR && !platform);
        lib_test_assert(lib_audio_pcm_win32_test_closed == 1u);
    }
}

int main(void)
{
    lib_i16 samples[18];
    for (lib_i32 i = 0; i < 18; ++i) samples[i] = (lib_i16)(i * 997 - 8000);
    lib_audio_pcm_win32_test_check_playback(samples);
    lib_audio_pcm_win32_test_check_failures(samples);
    lib_audio_pcm_win32_test_check_gain_and_close();
    return 0;
}
