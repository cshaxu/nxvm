#include "lib/audio/pcm/stream.h"
#include "lib/types/test_interface.h"
#include "probe_interface.h"

struct audio_pcm_stream_platform { lib_bool live; lib_u64 submitted; };
static audio_pcm_stream_platform audio_probe_platform;
static lib_u32 audio_probe_rate;

lib_status audio_pcm_stream_platform_create(const lib_audio_pcm_stream_options *options,
    audio_pcm_stream_platform **out_platform)
{
    lib_test_assert(options != LIB_NULL && out_platform != LIB_NULL);
    lib_test_assert((options->sample_rate == test_pcm_rate || (test_pcm_gain_rate && options->sample_rate == test_pcm_gain_rate)) &&
        options->channel_count == 1u);
    lib_test_assert(!audio_probe_platform.live);
    audio_probe_rate = options->sample_rate;
    audio_probe_platform.live = LIB_TRUE;
    audio_probe_platform.submitted = 0u;
    *out_platform = &audio_probe_platform;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_worker_attach(audio_pcm_stream_platform *platform)
{
    lib_test_assert(platform == &audio_probe_platform);
    return LIB_STATUS_OK;
}

void audio_pcm_stream_platform_worker_detach(audio_pcm_stream_platform *platform)
{ lib_test_assert(platform == &audio_probe_platform); }

lib_status audio_pcm_stream_platform_enqueue(audio_pcm_stream_platform *platform,
    const lib_i16 *samples, lib_u32 frame_count, lib_u32 writable, lib_u32 *accepted)
{
    lib_test_assert(writable == AUDIO_PCM_STREAM_PLAY_BATCH);
    lib_test_assert(platform == &audio_probe_platform && platform->live);
    lib_test_assert(samples && accepted && frame_count && frame_count <= AUDIO_PCM_STREAM_PLAY_BATCH);
    test_pcm_samples(audio_probe_rate, samples, frame_count);
    *accepted = frame_count;
    platform->submitted += frame_count;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_wait_writable(audio_pcm_stream_platform *platform,
    lib_u32 *out_writable)
{
    *out_writable = AUDIO_PCM_STREAM_PLAY_BATCH;
    lib_test_assert(platform == &audio_probe_platform);
    if (test_pcm_wait_ms) base_sync_sleep_milliseconds(test_pcm_wait_ms);
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_cancel_wait(audio_pcm_stream_platform *platform)
{ lib_test_assert(platform == &audio_probe_platform); return LIB_STATUS_OK; }

lib_status audio_pcm_stream_platform_clear(audio_pcm_stream_platform *platform, lib_u64 *consumed)
{
    lib_test_assert(platform == &audio_probe_platform);
    *consumed = platform->submitted;
    platform->submitted = 0u;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_progress(audio_pcm_stream_platform *platform,
    lib_u64 *submitted, lib_u64 *consumed)
{
    lib_test_assert(platform == &audio_probe_platform);
    *submitted = *consumed = platform->submitted;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_wait_progress(audio_pcm_stream_platform *platform)
{
    (void)platform;
    lib_test_assert(0); /* This fixture consumes each accepted block immediately. */
    return LIB_STATUS_INVALID_STATE;
}

lib_status audio_pcm_stream_platform_set_gain(audio_pcm_stream_platform *platform,
    const lib_u16 *gains, lib_u32 channel_count)
{
    lib_test_assert(platform == &audio_probe_platform && audio_probe_rate == test_pcm_gain_rate);
    lib_test_assert(gains != LIB_NULL && channel_count == 1u);
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_destroy(audio_pcm_stream_platform **platform)
{
    lib_test_assert(platform != LIB_NULL && *platform == &audio_probe_platform);
    audio_probe_platform.live = LIB_FALSE;
    *platform = LIB_NULL;
    return LIB_STATUS_OK;
}
