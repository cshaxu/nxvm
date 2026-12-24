#include "lib/audio/pcm/stream.h"

struct lib_audio_pcm_stream_platform { lib_u32 unused; };

lib_status lib_audio_pcm_platform_stream_create(const lib_audio_pcm_stream_options *options,
    lib_audio_pcm_stream_platform **out_platform)
{
    (void)options;
    *out_platform = LIB_NULL;
    return LIB_STATUS_UNSUPPORTED;
}

lib_status lib_audio_pcm_platform_stream_worker_attach(lib_audio_pcm_stream_platform *platform)
{ (void)platform; return LIB_STATUS_UNSUPPORTED; }

void lib_audio_pcm_platform_stream_worker_detach(lib_audio_pcm_stream_platform *platform)
{ (void)platform; }

lib_status lib_audio_pcm_platform_stream_enqueue(lib_audio_pcm_stream_platform *platform,
    const lib_i16 *samples, lib_audio_pcm_gain gain, lib_u32 frame_count,
    lib_u32 writable, lib_u32 *out_accepted_frames)
{
    (void)platform;
    (void)samples;
    (void)gain;
    (void)frame_count;
    (void)writable;
    *out_accepted_frames = 0u;
    return LIB_STATUS_UNSUPPORTED;
}

lib_status lib_audio_pcm_platform_stream_wait_writable(lib_audio_pcm_stream_platform *platform,
    lib_u32 *out_writable)
{
    (void)platform;
    (void)out_writable;
    return LIB_STATUS_UNSUPPORTED;
}

lib_status lib_audio_pcm_platform_stream_cancel_wait(lib_audio_pcm_stream_platform *platform)
{ return platform == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_pcm_platform_stream_wait_progress(lib_audio_pcm_stream_platform *platform)
{ (void)platform; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_pcm_platform_stream_progress(lib_audio_pcm_stream_platform *platform,
    lib_u64 *out_submitted, lib_u64 *out_consumed)
{
    (void)platform;
    *out_submitted = *out_consumed = 0u;
    return LIB_STATUS_UNSUPPORTED;
}

lib_status lib_audio_pcm_platform_stream_clear(lib_audio_pcm_stream_platform *platform, lib_u64 *out_consumed)
{ (void)platform; (void)out_consumed; return LIB_STATUS_UNSUPPORTED; }

lib_status lib_audio_pcm_platform_stream_destroy(lib_audio_pcm_stream_platform **platform)
{
    *platform = LIB_NULL;
    return LIB_STATUS_OK;
}
