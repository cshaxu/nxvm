#include "lib/types/test_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/os_audio_interface.h"
#include "lib/types/os_sync_interface.h"

/* Exercise the real adapter, replacing only its OS calls. No device, mixer,
 * wall-clock deadline or audible signal participates in this unit test. */
static lib_u8 objects[6];
static lib_i16 native_buffer[8], delivered[32];
static lib_u32 channels, expected_rate, delivered_samples, pending_frames;
static lib_u32 acquired, released, initialized, uninitialized, closed;
static lib_bool fail_close;
static lib_u32 started, stopped, reset, waits, padding;
static lib_u32 events_created, padding_queries;
static lib_u32 fail_at, calls;
static lib_win32_dword wait_result;
static lib_bool interrupted;
static lib_win32_hresult format_status;

static lib_win32_hresult result(void)
{ return ++calls == fail_at ? (lib_win32_hresult)-1 : 0; }

static lib_win32_hresult initialize(void *reserved, lib_win32_dword flags)
{
    lib_test_assert(reserved == LIB_NULL && flags == LIB_WIN32_COINIT_MULTITHREADED);
    lib_win32_hresult status = result();
    if (status >= 0) ++initialized;
    return status;
}

static lib_win32_hresult obtain(void **out, lib_size slot)
{
    lib_win32_hresult status = result();
    if (status >= 0) { *out = &objects[slot]; ++acquired; }
    return status;
}

static lib_win32_hresult format_check(const lib_win32_wave_format *format,
    lib_win32_dword flags)
{
    lib_test_assert(format->wFormatTag == LIB_WIN32_WAVE_FORMAT_PCM);
    lib_test_assert(format->nChannels == channels && format->nSamplesPerSec == expected_rate);
    lib_test_assert(format->wBitsPerSample == 16 && format->nBlockAlign == channels * 2);
    lib_test_assert(format->nAvgBytesPerSec == expected_rate * channels * 2 && format->cbSize == 0);
    lib_test_assert(flags == (LIB_WIN32_AUDIO_STREAM_FLAGS_EVENT_CALLBACK |
        LIB_WIN32_AUDIO_STREAM_FLAGS_AUTOCONVERTPCM | LIB_WIN32_AUDIO_STREAM_FLAGS_SRC_DEFAULT_QUALITY));
    lib_win32_hresult status = result();
    return status < 0 ? status : format_status;
}

static lib_win32_handle event_create(void)
{ return result() < 0 ? LIB_NULL : &objects[4 + events_created++]; }

static lib_win32_hresult buffer_size(lib_win32_uint32 *frames)
{ *frames = 4; return result(); }

static lib_win32_hresult get_padding(lib_win32_uint32 *frames)
{ ++padding_queries; *frames = padding; return result(); }

static lib_win32_hresult get_buffer(lib_win32_uint32 frames, lib_win32_byte **out)
{
    lib_test_assert(frames > 0 && frames <= 4);
    lib_win32_hresult status = result();
    if (status >= 0) {
        pending_frames = frames;
        lib_memory_set(native_buffer, 0x5a, sizeof(native_buffer));
        *out = (lib_win32_byte *)native_buffer;
    }
    return status;
}

static lib_win32_hresult release_buffer(lib_win32_uint32 frames, lib_win32_dword flags)
{
    lib_test_assert(frames == pending_frames);
    lib_win32_hresult status = result();
    if (status >= 0 && flags == 0) {
        lib_test_assert(delivered_samples + frames * channels <= 32);
        lib_memory_copy(delivered + delivered_samples, native_buffer,
            frames * channels * sizeof(*delivered));
        delivered_samples += frames * channels;
        padding += frames;
    } else lib_test_assert(flags == 0 || flags == LIB_WIN32_AUDIO_BUFFER_FLAGS_SILENT);
    pending_frames = 0;
    return status;
}

static lib_win32_dword wait_events(lib_win32_dword count,
    const lib_win32_handle *events, lib_win32_bool all, lib_win32_dword timeout)
{
    lib_test_assert(count == 2 && events[0] != LIB_NULL && events[1] != LIB_NULL);
    lib_test_assert(events[0] == &objects[5] && events[1] == &objects[4]);
    lib_test_assert(all == LIB_WIN32_FALSE && timeout == LIB_WIN32_INFINITE);
    ++waits;
    if (interrupted) {
        interrupted = LIB_FALSE;
        return LIB_WIN32_WAIT_OBJECT_0 + 1;
    }
    padding = 0;
    return wait_result;
}

#undef lib_win32_co_initialize_ex
#define lib_win32_co_initialize_ex initialize
#undef lib_win32_co_uninitialize
#define lib_win32_co_uninitialize() ((void)++uninitialized)
#undef lib_win32_co_create_instance
#define lib_win32_co_create_instance(c,o,f,i,p) ((void)(c),(void)(o),(void)(f),(void)(i),obtain(p,0))
#undef lib_win32_audio_device_enumerator_get_default_endpoint
#define lib_win32_audio_device_enumerator_get_default_endpoint(e,d,r,p) ((void)(e),(void)(d),(void)(r),obtain((void **)(p),1))
#undef lib_win32_audio_device_activate
#define lib_win32_audio_device_activate(d,i,f,p,o) ((void)(d),(void)(i),(void)(f),(void)(p),obtain(o,2))
#undef lib_win32_audio_client_initialize
#define lib_win32_audio_client_initialize(c,m,f,b,p,w,g) ((void)(c),(void)(m),(void)(b),(void)(p),(void)(g),format_check(w,f))
#undef lib_win32_audio_client_get_service
#define lib_win32_audio_client_get_service(c,i,p) ((void)(c),(void)(i),obtain(p,3))
#undef lib_win32_audio_client_get_buffer_size
#define lib_win32_audio_client_get_buffer_size(c,p) ((void)(c),buffer_size(p))
#undef lib_win32_audio_client_get_current_padding
#define lib_win32_audio_client_get_current_padding(c,p) ((void)(c),get_padding(p))
#undef lib_win32_audio_client_set_event_handle
#define lib_win32_audio_client_set_event_handle(c,e) ((void)(c),(void)(e),result())
#undef lib_win32_audio_render_client_get_buffer
#define lib_win32_audio_render_client_get_buffer(c,n,p) ((void)(c),get_buffer(n,p))
#undef lib_win32_audio_render_client_release_buffer
#define lib_win32_audio_render_client_release_buffer(c,n,f) ((void)(c),release_buffer(n,f))
#undef lib_win32_audio_client_start
#define lib_win32_audio_client_start(c) ((void)(c),++started,result())
#undef lib_win32_audio_client_stop
#define lib_win32_audio_client_stop(c) ((void)(c),++stopped,result())
#undef lib_win32_audio_client_reset
#define lib_win32_audio_client_reset(c) ((void)(c),++reset,result())
#undef lib_win32_audio_render_client_release
#define lib_win32_audio_render_client_release(c) ((void)(c),++released)
#undef lib_win32_audio_client_release
#define lib_win32_audio_client_release(c) ((void)(c),++released)
#undef lib_win32_audio_device_release
#define lib_win32_audio_device_release(c) ((void)(c),++released)
#undef lib_win32_audio_device_enumerator_release
#define lib_win32_audio_device_enumerator_release(c) ((void)(c),++released)
#undef lib_win32_create_event_a
#define lib_win32_create_event_a(a,m,s,n) ((void)(a),(void)(m),(void)(s),(void)(n),event_create())
#undef lib_win32_close_handle
#define lib_win32_close_handle(h) ((void)(h),++closed,!fail_close)
#undef lib_win32_set_event
#define lib_win32_set_event(h) ((void)(h),interrupted = LIB_TRUE,LIB_WIN32_TRUE)
#undef lib_win32_reset_event
#define lib_win32_reset_event(h) ((h) == &objects[4] ? (interrupted = LIB_FALSE) : LIB_FALSE,LIB_WIN32_TRUE)
#undef lib_win32_wait_for_multiple_objects
#define lib_win32_wait_for_multiple_objects wait_events
#include "lib/audio/pcm/win32/stream.c"

static lib_status submit(audio_pcm_stream_platform *platform, const lib_i16 *samples,
    lib_u32 count, lib_u32 *out_accepted)
{
    lib_u32 writable;
    *out_accepted = 0;
    lib_status status = audio_pcm_stream_platform_wait_writable(platform, &writable);
    return status == LIB_STATUS_OK ? audio_pcm_stream_platform_enqueue(platform,
        samples, count, writable, out_accepted) : status;
}

static void clear_probe(void)
{
    calls = fail_at = acquired = released = initialized = uninitialized = closed = 0;
    started = stopped = reset = waits = padding = pending_frames = delivered_samples = 0;
    events_created = 0;
    interrupted = LIB_FALSE;
    format_status = 0;
    wait_result = LIB_WIN32_WAIT_OBJECT_0;
}

static void check_endpoint_balance(void)
{
    lib_test_assert(acquired == released);
    lib_test_assert(initialized == uninitialized);
}

static void check_playback(const lib_i16 *samples)
{
    const lib_u32 rates[] = {3921, 8000, 11025, 12345, 22050, 44100, 48000};
    for (lib_size rate = 0; rate < sizeof(rates) / sizeof(*rates); ++rate) for (channels = 1; channels <= 2; ++channels) {
        audio_pcm_stream_platform *platform = LIB_NULL;
        lib_u32 accepted, writable;
        lib_u64 submitted, consumed;
        expected_rate = rates[rate];
        lib_audio_pcm_stream_options options = {expected_rate, channels};
        clear_probe();
        lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_OK);
        lib_test_assert(audio_pcm_stream_platform_worker_attach(platform) == LIB_STATUS_OK);
        lib_test_assert(delivered_samples == 0 && started == 1);
        padding = 4;
        lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 0 && consumed == 0);
        padding = 4;
        lib_test_assert(audio_pcm_stream_platform_wait_writable(platform, &writable) == LIB_STATUS_OK && waits == 1);
        for (lib_u32 run = 0; run < 2; ++run) {
            delivered_samples = 0;
            padding = run ? 4 : 0;
            padding_queries = 0;
            lib_test_assert(submit(platform, samples, 9, &accepted) == LIB_STATUS_OK);
            lib_test_assert(padding_queries == 5u + run);
            lib_test_assert(accepted == 9 && delivered_samples == 9 * channels);
            lib_test_assert(lib_memory_compare(samples, delivered, delivered_samples * sizeof(*samples)) == 0);
            lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
            lib_test_assert(submitted == 9 && consumed == 8);
            lib_test_assert(audio_pcm_stream_platform_wait_progress(platform) == LIB_STATUS_OK);
            lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
            lib_test_assert(submitted == 9 && consumed == 9);
            /* An additional native wake with no input cannot invent consumption. */
            lib_test_assert(audio_pcm_stream_platform_wait_progress(platform) == LIB_STATUS_OK);
            lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
            lib_test_assert(submitted == 9 && consumed == 9);
            lib_test_assert(audio_pcm_stream_platform_clear(platform, &consumed) == LIB_STATUS_OK);
            lib_test_assert(consumed == 9u);
            padding = 0;
            lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
            lib_test_assert(submitted == 0 && consumed == 0);
        }
        padding = 4; wait_result = LIB_WIN32_WAIT_OBJECT_0 + 1;
        lib_test_assert(audio_pcm_stream_platform_wait_writable(platform, &writable) == LIB_STATUS_LIMIT_EXCEEDED);
        padding = 4;
        lib_test_assert(submit(platform, samples, 1, &accepted) == LIB_STATUS_LIMIT_EXCEEDED);
        lib_test_assert(accepted == 0);
        padding = 4; wait_result = LIB_WIN32_WAIT_FAILED;
        lib_test_assert(audio_pcm_stream_platform_wait_writable(platform, &writable) == LIB_STATUS_IO_ERROR);
        padding = 5;
        lib_test_assert(audio_pcm_stream_platform_wait_writable(platform, &writable) == LIB_STATUS_IO_ERROR);
        lib_test_assert(submit(platform, samples, 1, &accepted) == LIB_STATUS_IO_ERROR);
        lib_test_assert(accepted == 0);
        lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_IO_ERROR);
        lib_test_assert(submitted == 0 && consumed == 0);
        padding = 0; fail_at = calls + 1;
        lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_IO_ERROR);
        lib_test_assert(submitted == 0 && consumed == 0);
        fail_at = 0;
        /* Padding, GetBuffer and ReleaseBuffer failures must not claim any
         * accepted PCM. Successful retries use the same production path. */
        for (lib_u32 failure = 1; failure <= 3; ++failure) {
            delivered_samples = 0; padding = 0; fail_at = calls + failure;
            lib_test_assert(submit(platform, samples, 1, &accepted) == LIB_STATUS_IO_ERROR);
            lib_test_assert(accepted == 0 && delivered_samples == 0);
            fail_at = 0;
            lib_test_assert(submit(platform, samples, 1, &accepted) == LIB_STATUS_OK);
            lib_test_assert(accepted == 1 && delivered_samples == channels);
            lib_test_assert(lib_memory_compare(samples, delivered, channels * sizeof(*samples)) == 0);
        }
        /* A pending interruption may arrive after a prefix was committed. */
        padding = 0; delivered_samples = 0; wait_result = LIB_WIN32_WAIT_OBJECT_0;
        lib_test_assert(audio_pcm_stream_platform_cancel_wait(platform) == LIB_STATUS_OK);
        lib_test_assert(submit(platform, samples, 9, &accepted) == LIB_STATUS_LIMIT_EXCEEDED);
        lib_test_assert(accepted == 4 && delivered_samples == 4 * channels);
        lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 7 && consumed == 3);
        lib_test_assert(submit(platform, samples + accepted * channels,
            9 - accepted, &accepted) == LIB_STATUS_OK);
        lib_test_assert(accepted == 5 && delivered_samples == 9 * channels);
        lib_test_assert(lib_memory_compare(samples, delivered, delivered_samples * sizeof(*samples)) == 0);
        /* Clear also consumes cancellation when no native wait observed it. */
        lib_test_assert(audio_pcm_stream_platform_cancel_wait(platform) == LIB_STATUS_OK);
        lib_test_assert(audio_pcm_stream_platform_clear(platform, &consumed) == LIB_STATUS_OK && !interrupted);
        audio_pcm_stream_platform_worker_detach(platform);
        check_endpoint_balance();
        lib_test_assert(started == 4 && stopped == 4 && reset == 4);
        lib_test_assert(audio_pcm_stream_platform_destroy(&platform) == LIB_STATUS_OK && platform == LIB_NULL);
        lib_test_assert(closed == events_created && closed == 2);
    }
}

static void check_failures(const lib_i16 *samples)
{
    /* Every initialization OS call may fail; all already acquired resources
     * must be released, and the platform remains safe to destroy. */
    channels = 1; expected_rate = 48000;
    for (lib_u32 failure = 1; failure <= 13; ++failure) {
        audio_pcm_stream_platform *platform = LIB_NULL;
        lib_audio_pcm_stream_options options = {expected_rate, channels};
        clear_probe(); fail_at = failure;
        lib_status status = audio_pcm_stream_platform_create(&options, &platform);
        if (status == LIB_STATUS_OK) {
            lib_test_assert(audio_pcm_stream_platform_worker_attach(platform) == LIB_STATUS_IO_ERROR);
            lib_test_assert(audio_pcm_stream_platform_destroy(&platform) == LIB_STATUS_OK);
        } else lib_test_assert(status == LIB_STATUS_IO_ERROR && platform == LIB_NULL);
        check_endpoint_balance();
        lib_test_assert(closed == events_created);
    }
    {
        audio_pcm_stream_platform *platform = LIB_NULL;
        lib_audio_pcm_stream_options options = {48000, 1};
        lib_u32 accepted;
        lib_u64 submitted, consumed;
        const lib_u16 half_gain[1] = {32768u};
        clear_probe();
        options.sample_rate = 0;
        lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_INVALID_ARGUMENT);
        options.sample_rate = LIB_UINT32_MAX;
        lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(calls == 0 && platform == LIB_NULL);
        for (options.channel_count = 1u; options.channel_count <= 2u; ++options.channel_count) {
            options.sample_rate = LIB_UINT32_MAX / (options.channel_count * sizeof(lib_i16));
            lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_OK);
            lib_test_assert(audio_pcm_stream_platform_destroy(&platform) == LIB_STATUS_OK);
            ++options.sample_rate;
            lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_UNSUPPORTED);
            lib_test_assert(platform == LIB_NULL);
        }
        options.channel_count = 1u;
        options.sample_rate = 48000;
        format_status = LIB_WIN32_AUDIO_UNSUPPORTED_FORMAT;
        lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_OK);
        lib_test_assert(audio_pcm_stream_platform_worker_attach(platform) == LIB_STATUS_UNSUPPORTED);
        check_endpoint_balance();
        lib_test_assert(audio_pcm_stream_platform_destroy(&platform) == LIB_STATUS_OK);
        clear_probe();
        lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_OK);
        lib_test_assert(audio_pcm_stream_platform_worker_attach(platform) == LIB_STATUS_OK);
        lib_test_assert(audio_pcm_stream_platform_set_gain(platform, half_gain, 1) == LIB_STATUS_OK);
        /* Two priming frames remain ahead of one newly submitted input frame. */
        padding = 2;
        lib_test_assert(submit(platform, samples, 1, &accepted) == LIB_STATUS_OK);
        lib_test_assert(delivered[0] == -4000);
        lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 1 && consumed == 0);
        padding = 1;
        lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 1 && consumed == 0);
        padding = 0;
        lib_test_assert(audio_pcm_stream_platform_progress(platform, &submitted, &consumed) == LIB_STATUS_OK);
        lib_test_assert(submitted == 1 && consumed == 1);
        platform->submitted_frames = LIB_UINT64_MAX;
        lib_test_assert(submit(platform, samples, 1, &accepted) == LIB_STATUS_LIMIT_EXCEEDED);
        lib_test_assert(accepted == 0 && platform->submitted_frames == LIB_UINT64_MAX);
        audio_pcm_stream_platform_worker_detach(platform);
        lib_test_assert(audio_pcm_stream_platform_destroy(&platform) == LIB_STATUS_OK);
    }
}

static void check_gain_and_close(void)
{
    /* Gain belongs to input channels, regardless of the native mix layout.
     * The adapter must not acquire a native channel-volume service. */
    for (channels = 1; channels <= 2; ++channels) {
        audio_pcm_stream_platform *platform = LIB_NULL;
        lib_audio_pcm_stream_options options = {22050, channels};
        const lib_i16 input[8] = {-32768, 32767, -12345, 12345, -1, 1, 0, 6553};
        const lib_i16 half[8] = {-16384, 16383, -6172, 6172, 0, 0, 0, 3276};
        const lib_u16 settings[3][2] = {{0,65535},{65535,0},{32768,32768}};
        lib_u32 accepted;
        clear_probe(); expected_rate = 22050;
        lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_OK);
        lib_test_assert(audio_pcm_stream_platform_worker_attach(platform) == LIB_STATUS_OK);
        lib_test_assert(acquired == 4);
        for (lib_u32 mode = 0; mode < 3; ++mode) {
            padding = delivered_samples = 0;
            lib_test_assert(audio_pcm_stream_platform_set_gain(platform, settings[mode], channels) == LIB_STATUS_OK);
            lib_test_assert(audio_pcm_stream_platform_set_gain(platform, settings[mode], 3) == LIB_STATUS_INVALID_ARGUMENT);
            lib_test_assert(submit(platform, input, 8 / channels, &accepted) == LIB_STATUS_OK);
            lib_test_assert(accepted == 8 / channels && delivered_samples == 8);
            for (lib_u32 i = 0; i < 8; ++i) {
                lib_i16 expected = mode == 2 ? half[i] :
                    (settings[mode][i % channels] == 0 ? 0 : input[i]);
                lib_test_assert(delivered[i] == expected);
            }
            lib_u64 consumed;
            lib_test_assert(audio_pcm_stream_platform_clear(platform, &consumed) == LIB_STATUS_OK);
            lib_test_assert(consumed == accepted - padding);
        }
        audio_pcm_stream_platform_worker_detach(platform);
        lib_test_assert(audio_pcm_stream_platform_destroy(&platform) == LIB_STATUS_OK);
        check_endpoint_balance();
    }
    {
        audio_pcm_stream_platform *platform = LIB_NULL;
        lib_audio_pcm_stream_options options = {22050, 2};
        clear_probe();
        lib_test_assert(audio_pcm_stream_platform_create(&options, &platform) == LIB_STATUS_OK);
        fail_close = LIB_TRUE;
        lib_test_assert(audio_pcm_stream_platform_destroy(&platform) == LIB_STATUS_IO_ERROR && !platform);
        lib_test_assert(closed == 1u);
    }
}

int main(void)
{
    lib_i16 samples[18];
    for (lib_i32 i = 0; i < 18; ++i) samples[i] = (lib_i16)(i * 997 - 8000);
    check_playback(samples);
    check_failures(samples);
    check_gain_and_close();
    return 0;
}
