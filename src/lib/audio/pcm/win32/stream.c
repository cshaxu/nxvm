#include "lib/types/memory_interface.h"
#include "lib/audio/pcm/stream.h"
#include "lib/types/os_audio_interface.h"
#include "lib/types/os_sync_interface.h"

struct lib_audio_pcm_stream_platform {
    lib_win32_audio_client *client;
    lib_win32_audio_render_client *renderer;
    lib_win32_handle render_ready;
    lib_win32_handle interruption;
    lib_audio_pcm_stream_options options;
    lib_win32_uint32 buffer_frames;
    lib_u64 submitted_frames;
};

static const lib_win32_guid lib_audio_pcm_win32_device_enumerator_class = {
    0xbcde0395u, 0xe52fu, 0x467cu, { 0x8eu, 0x3du, 0xc4u, 0x57u,
    0x92u, 0x91u, 0x69u, 0x2eu } };
static const lib_win32_guid lib_audio_pcm_win32_device_enumerator_interface = {
    0xa95664d2u, 0x9614u, 0x4f35u, { 0xa7u, 0x46u, 0xdeu, 0x8du,
    0xb6u, 0x36u, 0x17u, 0xe6u } };
static const lib_win32_guid lib_audio_pcm_win32_client_interface = {
    0x1cb9ad4cu, 0xdbfau, 0x4c32u, { 0xb1u, 0x78u, 0xc2u, 0xf5u,
    0x68u, 0xa7u, 0x03u, 0xb2u } };
static const lib_win32_guid lib_audio_pcm_win32_render_client_interface = {
    0xf294acfcu, 0x3146u, 0x4483u, { 0xa7u, 0xbfu, 0xadu, 0xdcu,
    0xa7u, 0xc2u, 0x60u, 0xe2u } };

static lib_status lib_audio_pcm_win32_status(lib_win32_hresult result)
{
    if (result == LIB_WIN32_AUDIO_UNSUPPORTED_FORMAT) return LIB_STATUS_UNSUPPORTED;
    return result >= 0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

static void lib_audio_pcm_win32_release_endpoint(lib_audio_pcm_stream_platform *platform)
{
    if (platform->renderer != LIB_NULL) {
        (void)lib_win32_audio_render_client_release(platform->renderer);
        platform->renderer = LIB_NULL;
    }
    if (platform->client != LIB_NULL) {
        (void)lib_win32_audio_client_release(platform->client);
        platform->client = LIB_NULL;
    }
    if (platform->render_ready != LIB_NULL) {
        (void)lib_win32_close_handle(platform->render_ready);
        platform->render_ready = LIB_NULL;
    }
    platform->buffer_frames = 0u;
    platform->submitted_frames = 0u;
}

static lib_status lib_audio_pcm_win32_wait_event(lib_audio_pcm_stream_platform *platform)
{
    lib_win32_handle events[2];
    lib_win32_dword result;

    events[0] = platform->render_ready;
    events[1] = platform->interruption;
    result = lib_win32_wait_for_multiple_objects(2u, events, LIB_WIN32_FALSE,
        LIB_WIN32_INFINITE);
    if (result == LIB_WIN32_WAIT_OBJECT_0 + 1u) return LIB_STATUS_LIMIT_EXCEEDED;
    return result == LIB_WIN32_WAIT_OBJECT_0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_status lib_audio_pcm_platform_stream_create(const lib_audio_pcm_stream_options *options,
    lib_audio_pcm_stream_platform **out_platform)
{
    lib_audio_pcm_stream_platform *platform;

    *out_platform = LIB_NULL;
    if (options->sample_rate > LIB_UINT32_MAX /
            (options->channel_count * sizeof(lib_i16))) return LIB_STATUS_UNSUPPORTED;
    platform = lib_allocate_zero(1u, sizeof(*platform));
    if (platform == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    platform->options = *options;
    platform->interruption = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_FALSE,
        LIB_WIN32_FALSE, LIB_NULL);
    if (platform->interruption == LIB_NULL) {
        lib_release(platform);
        return LIB_STATUS_IO_ERROR;
    }
    *out_platform = platform;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_worker_attach(lib_audio_pcm_stream_platform *platform)
{
    lib_win32_audio_device_enumerator *enumerator = LIB_NULL;
    lib_win32_audio_device *device = LIB_NULL;
    lib_win32_wave_format format;
    lib_status status;

    status = lib_audio_pcm_win32_status(lib_win32_co_initialize_ex(LIB_NULL,
        LIB_WIN32_COINIT_MULTITHREADED));
    if (status != LIB_STATUS_OK) return status;
    status = lib_audio_pcm_win32_status(lib_win32_co_create_instance(
        &lib_audio_pcm_win32_device_enumerator_class, LIB_NULL, LIB_WIN32_CLSCTX_ALL,
        &lib_audio_pcm_win32_device_enumerator_interface, (void **)&enumerator));
    if (status != LIB_STATUS_OK) goto done;
    status = lib_audio_pcm_win32_status(
        lib_win32_audio_device_enumerator_get_default_endpoint(enumerator,
            LIB_WIN32_E_RENDER, LIB_WIN32_E_CONSOLE, &device));
    if (status != LIB_STATUS_OK) goto done;
    status = lib_audio_pcm_win32_status(lib_win32_audio_device_activate(device,
        &lib_audio_pcm_win32_client_interface, LIB_WIN32_CLSCTX_ALL, LIB_NULL,
        (void **)&platform->client));
    if (status != LIB_STATUS_OK) goto done;
    lib_memory_set(&format, 0, sizeof(format));
    format.wFormatTag = LIB_WIN32_WAVE_FORMAT_PCM;
    format.nChannels = (lib_win32_word)platform->options.channel_count;
    format.nSamplesPerSec = platform->options.sample_rate;
    format.wBitsPerSample = (lib_win32_word)(sizeof(lib_i16) * 8u);
    format.nBlockAlign = (lib_win32_word)(format.nChannels * sizeof(lib_i16));
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
    status = lib_audio_pcm_win32_status(lib_win32_audio_client_initialize(platform->client,
        LIB_WIN32_AUDIO_SHARE_MODE_SHARED,
        LIB_WIN32_AUDIO_STREAM_FLAGS_EVENT_CALLBACK |
        LIB_WIN32_AUDIO_STREAM_FLAGS_AUTOCONVERTPCM |
        LIB_WIN32_AUDIO_STREAM_FLAGS_SRC_DEFAULT_QUALITY,
        0, 0, &format, LIB_NULL));
    if (status != LIB_STATUS_OK) goto done;
    platform->render_ready = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_FALSE,
        LIB_WIN32_FALSE, LIB_NULL);
    if (platform->render_ready == LIB_NULL) { status = LIB_STATUS_IO_ERROR; goto done; }
    status = lib_audio_pcm_win32_status(lib_win32_audio_client_set_event_handle(
        platform->client, platform->render_ready));
    if (status != LIB_STATUS_OK) goto done;
    status = lib_audio_pcm_win32_status(lib_win32_audio_client_get_buffer_size(
        platform->client, &platform->buffer_frames));
    if (status == LIB_STATUS_OK && platform->buffer_frames == 0u)
        status = LIB_STATUS_IO_ERROR;
    if (status != LIB_STATUS_OK) goto done;
    status = lib_audio_pcm_win32_status(lib_win32_audio_client_get_service(platform->client,
        &lib_audio_pcm_win32_render_client_interface, (void **)&platform->renderer));
    if (status != LIB_STATUS_OK) goto done;
    {
        lib_win32_byte *silence = LIB_NULL;

        status = lib_audio_pcm_win32_status(lib_win32_audio_render_client_get_buffer(
            platform->renderer, platform->buffer_frames, &silence));
        if (status != LIB_STATUS_OK) goto done;
        status = lib_audio_pcm_win32_status(
            lib_win32_audio_render_client_release_buffer(platform->renderer,
                platform->buffer_frames, LIB_WIN32_AUDIO_BUFFER_FLAGS_SILENT));
        if (status != LIB_STATUS_OK) goto done;
    }
    status = lib_audio_pcm_win32_status(lib_win32_audio_client_start(platform->client));

done:
    if (device != LIB_NULL) (void)lib_win32_audio_device_release(device);
    if (enumerator != LIB_NULL) (void)lib_win32_audio_device_enumerator_release(enumerator);
    if (status != LIB_STATUS_OK) {
        lib_audio_pcm_win32_release_endpoint(platform);
        lib_win32_co_uninitialize();
    }
    return status;
}

void lib_audio_pcm_platform_stream_worker_detach(lib_audio_pcm_stream_platform *platform)
{
    (void)lib_win32_audio_client_stop(platform->client);
    (void)lib_win32_audio_client_reset(platform->client);
    lib_audio_pcm_win32_release_endpoint(platform);
    lib_win32_co_uninitialize();
}

lib_status lib_audio_pcm_platform_stream_wait_writable(lib_audio_pcm_stream_platform *platform,
    lib_u32 *out_writable)
{
    lib_win32_uint32 padding;
    lib_status status;

    for (;;) {
        status = lib_audio_pcm_win32_status(lib_win32_audio_client_get_current_padding(
            platform->client, &padding));
        if (status != LIB_STATUS_OK) return status;
        if (padding > platform->buffer_frames) return LIB_STATUS_IO_ERROR;
        *out_writable = platform->buffer_frames - padding;
        if (*out_writable) return LIB_STATUS_OK;
        status = lib_audio_pcm_win32_wait_event(platform);
        if (status != LIB_STATUS_OK) return status;
    }
}

lib_status lib_audio_pcm_platform_stream_cancel_wait(lib_audio_pcm_stream_platform *platform)
{
    if (platform == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_win32_set_event(platform->interruption) == LIB_WIN32_FALSE ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_wait_progress(lib_audio_pcm_stream_platform *platform)
{
    return lib_audio_pcm_win32_wait_event(platform);
}

lib_status lib_audio_pcm_platform_stream_progress(lib_audio_pcm_stream_platform *platform,
    lib_u64 *out_submitted, lib_u64 *out_consumed)
{
    lib_win32_uint32 padding;
    lib_status status;

    *out_submitted = *out_consumed = 0u;
    status = lib_audio_pcm_win32_status(lib_win32_audio_client_get_current_padding(
        platform->client, &padding));
    if (status != LIB_STATUS_OK) return status;
    if (padding > platform->buffer_frames) return LIB_STATUS_IO_ERROR;
    *out_submitted = platform->submitted_frames;
    /* Priming silence precedes all input and is never counted as submitted.
     * Any remaining priming frames therefore clamp consumption to zero. */
    *out_consumed = platform->submitted_frames > padding ?
        platform->submitted_frames - padding : 0u;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_enqueue(lib_audio_pcm_stream_platform *platform,
    const lib_i16 *samples, lib_audio_pcm_gain gain, lib_u32 frame_count,
    lib_u32 writable, lib_u32 *out_accepted_frames)
{
    lib_u32 submitted = 0u;

    *out_accepted_frames = 0u;
    if (frame_count > LIB_UINT64_MAX - platform->submitted_frames)
        return LIB_STATUS_LIMIT_EXCEEDED;
    while (submitted < frame_count) {
        lib_win32_byte *destination = LIB_NULL;
        lib_status status;
        if (submitted) {
            status = lib_audio_pcm_platform_stream_wait_writable(platform, &writable);
            if (status != LIB_STATUS_OK) return status;
        }
        if (writable > frame_count - submitted) writable = frame_count - submitted;
        status = lib_audio_pcm_win32_status(lib_win32_audio_render_client_get_buffer(
            platform->renderer, writable, &destination));
        if (status != LIB_STATUS_OK) return status;
        lib_audio_pcm_render((lib_i16 *)destination, samples + (lib_size)submitted * platform->options.channel_count,
            writable, platform->options.channel_count, gain);
        status = lib_audio_pcm_win32_status(lib_win32_audio_render_client_release_buffer(
            platform->renderer, writable, 0u));
        if (status != LIB_STATUS_OK) return status;
        submitted += writable;
        platform->submitted_frames += writable;
        *out_accepted_frames = submitted;
    }
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_clear(lib_audio_pcm_stream_platform *platform, lib_u64 *out_consumed)
{
    lib_status status;

    if (lib_win32_reset_event(platform->interruption) == LIB_WIN32_FALSE)
        return LIB_STATUS_IO_ERROR;
    status = lib_audio_pcm_win32_status(lib_win32_audio_client_stop(platform->client));
    if (status != LIB_STATUS_OK) return status;
    lib_u64 submitted;
    status = lib_audio_pcm_platform_stream_progress(platform, &submitted, out_consumed);
    if (status != LIB_STATUS_OK) return status;
    status = lib_audio_pcm_win32_status(lib_win32_audio_client_reset(platform->client));
    if (status != LIB_STATUS_OK) return status;
    platform->submitted_frames = 0u;
    (void)lib_win32_reset_event(platform->render_ready);
    return lib_audio_pcm_win32_status(lib_win32_audio_client_start(platform->client));
}

lib_status lib_audio_pcm_platform_stream_destroy(lib_audio_pcm_stream_platform **platform)
{
    lib_status status;
    if (*platform == LIB_NULL) return LIB_STATUS_OK;
    if ((*platform)->client != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    status = lib_win32_close_handle((*platform)->interruption) ?
        LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
    lib_release(*platform);
    *platform = LIB_NULL;
    return status;
}
