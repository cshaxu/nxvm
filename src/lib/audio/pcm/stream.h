#ifndef LIB_AUDIO_PCM_STREAM_H
#define LIB_AUDIO_PCM_STREAM_H

#include "lib/audio/pcm/stream_interface.h"

typedef struct lib_audio_pcm_stream_platform lib_audio_pcm_stream_platform;

enum { LIB_AUDIO_PCM_STREAM_PLAY_BATCH = 1024u };

typedef struct lib_audio_pcm_gain {
    lib_u16 channels[2];
} lib_audio_pcm_gain;

/* Render directly into the endpoint before native channel conversion. */
static inline void lib_audio_pcm_render(lib_i16 *destination, const lib_i16 *source,
    lib_u32 frames, lib_u32 channels, lib_audio_pcm_gain gain)
{
    lib_size i;
    for (i = 0; i < (lib_size)frames * channels; ++i)
        destination[i] = (lib_i16)((lib_i32)source[i] * gain.channels[i % channels] / 65535);
}

/* The stream supplies validated arguments. Only the worker accesses the
 * endpoint, between successful attach and its matching detach. Cancel uses
 * the independent interruption handle until worker shutdown. */
lib_status lib_audio_pcm_platform_stream_create(const lib_audio_pcm_stream_options *options,
    lib_audio_pcm_stream_platform **out_platform);
lib_status lib_audio_pcm_platform_stream_worker_attach(lib_audio_pcm_stream_platform *platform);
void lib_audio_pcm_platform_stream_worker_detach(lib_audio_pcm_stream_platform *platform);
lib_status lib_audio_pcm_platform_stream_enqueue(lib_audio_pcm_stream_platform *platform,
    const lib_i16 *samples, lib_audio_pcm_gain gain, lib_u32 frame_count,
    lib_u32 writable, lib_u32 *out_accepted_frames);
lib_status lib_audio_pcm_platform_stream_wait_writable(lib_audio_pcm_stream_platform *platform,
    lib_u32 *out_writable);
lib_status lib_audio_pcm_platform_stream_wait_progress(lib_audio_pcm_stream_platform *platform);
lib_status lib_audio_pcm_platform_stream_progress(lib_audio_pcm_stream_platform *platform,
    lib_u64 *out_submitted, lib_u64 *out_consumed);
lib_status lib_audio_pcm_platform_stream_cancel_wait(lib_audio_pcm_stream_platform *platform);
lib_status lib_audio_pcm_platform_stream_clear(lib_audio_pcm_stream_platform *platform, lib_u64 *out_consumed);
/* Detached platform storage is consumed even when native handle cleanup fails.
 * An attached platform is rejected without consumption. */
lib_status lib_audio_pcm_platform_stream_destroy(lib_audio_pcm_stream_platform **platform);

#endif
