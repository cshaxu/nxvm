#include "lib/audio/pcm/stream.h"
#include "lib/base/sync_interface.h"
#include "lib/types/test_interface.h"
#include "probe_interface.h"

struct lib_audio_pcm_stream_platform { lib_bool live; lib_u64 submitted; };
static lib_audio_pcm_stream_platform lib_audio_pcm_test_probe_platform;
static lib_u32 lib_audio_pcm_test_active_rate;

lib_status lib_audio_pcm_platform_stream_create(const lib_audio_pcm_stream_options *options,
    lib_audio_pcm_stream_platform **out_platform)
{
    lib_test_assert(options != LIB_NULL && out_platform != LIB_NULL);
    lib_test_assert((options->sample_rate == lib_audio_pcm_test_probe_rate || (lib_audio_pcm_test_probe_gain_rate && options->sample_rate == lib_audio_pcm_test_probe_gain_rate)) &&
        options->channel_count == 1u);
    lib_test_assert(!lib_audio_pcm_test_probe_platform.live);
    lib_audio_pcm_test_active_rate = options->sample_rate;
    lib_audio_pcm_test_probe_platform.live = LIB_TRUE;
    lib_audio_pcm_test_probe_platform.submitted = 0u;
    *out_platform = &lib_audio_pcm_test_probe_platform;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_worker_attach(lib_audio_pcm_stream_platform *platform)
{
    lib_test_assert(platform == &lib_audio_pcm_test_probe_platform);
    return LIB_STATUS_OK;
}

void lib_audio_pcm_platform_stream_worker_detach(lib_audio_pcm_stream_platform *platform)
{ lib_test_assert(platform == &lib_audio_pcm_test_probe_platform); }

lib_status lib_audio_pcm_platform_stream_enqueue(lib_audio_pcm_stream_platform *platform,
    const lib_i16 *samples, lib_audio_pcm_gain gain, lib_u32 frame_count,
    lib_u32 writable, lib_u32 *out_accepted_frames)
{
    lib_test_assert(writable == LIB_AUDIO_PCM_STREAM_PLAY_BATCH);
    lib_test_assert(platform == &lib_audio_pcm_test_probe_platform && platform->live);
    lib_test_assert(samples && out_accepted_frames && frame_count && frame_count <= LIB_AUDIO_PCM_STREAM_PLAY_BATCH);
    lib_test_assert(lib_audio_pcm_test_active_rate == lib_audio_pcm_test_probe_gain_rate || gain.channels[0] == 65535u);
    lib_audio_pcm_test_probe_samples(lib_audio_pcm_test_active_rate, samples, frame_count);
    *out_accepted_frames = frame_count;
    platform->submitted += frame_count;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_wait_writable(lib_audio_pcm_stream_platform *platform,
    lib_u32 *out_writable)
{
    *out_writable = LIB_AUDIO_PCM_STREAM_PLAY_BATCH;
    lib_test_assert(platform == &lib_audio_pcm_test_probe_platform);
    if (lib_audio_pcm_test_probe_wait_ms) lib_base_sync_sleep_milliseconds(lib_audio_pcm_test_probe_wait_ms);
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_cancel_wait(lib_audio_pcm_stream_platform *platform)
{ lib_test_assert(platform == &lib_audio_pcm_test_probe_platform); return LIB_STATUS_OK; }

lib_status lib_audio_pcm_platform_stream_clear(lib_audio_pcm_stream_platform *platform, lib_u64 *out_consumed)
{
    lib_test_assert(platform == &lib_audio_pcm_test_probe_platform);
    *out_consumed = platform->submitted;
    platform->submitted = 0u;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_progress(lib_audio_pcm_stream_platform *platform,
    lib_u64 *out_submitted, lib_u64 *out_consumed)
{
    lib_test_assert(platform == &lib_audio_pcm_test_probe_platform);
    *out_submitted = *out_consumed = platform->submitted;
    return LIB_STATUS_OK;
}

lib_status lib_audio_pcm_platform_stream_wait_progress(lib_audio_pcm_stream_platform *platform)
{
    (void)platform;
    lib_test_assert(0); /* This fixture consumes each accepted block immediately. */
    return LIB_STATUS_INVALID_STATE;
}

lib_status lib_audio_pcm_platform_stream_destroy(lib_audio_pcm_stream_platform **platform)
{
    lib_test_assert(platform != LIB_NULL && *platform == &lib_audio_pcm_test_probe_platform);
    lib_audio_pcm_test_probe_platform.live = LIB_FALSE;
    *platform = LIB_NULL;
    return LIB_STATUS_OK;
}
